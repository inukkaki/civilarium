#include "field/terrain.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <queue>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

#include "field/cell.h"
#include "field/field.h"
#include "field/plate.h"
#include "graphics/texture.h"
#include "math/arithmetic.h"
#include "math/vector.h"
#include "system/assert.h"

namespace civilarium::field::terrain {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::field;
namespace plate = civilarium::field::plate;
namespace texture = civilarium::graphics::texture;
namespace a = civilarium::math::arithmetic;
namespace vector = civilarium::math::vector;

}  // namespace impl

impl::plate::Plate& PlatePool::GetPlate(int id)
{
    INUK_ASSERT((0 <= id) && (id < plates_.size()));
    return plates_[id];
}

const impl::plate::Plate& PlatePool::GetPlate(int id) const
{
    INUK_ASSERT((0 <= id) && (id < plates_.size()));
    return plates_[id];
}

namespace {

constexpr int kNoSample = -1;
constexpr int kNCandidateSamples = 30;

int SamplePlatesPositions(
    std::vector<impl::plate::Plate>& plates, int n_samples, double d_min,
    double world_width, double world_height, int field_rows, int field_cols,
    std::mt19937& rng)
{
    // Using fast Poisson disk sampling
    // Reference:
    //     Bridson, Robert. (2007). Fast Poisson disk sampling in arbitrary
    //     dimensions. ACM SIGGRAPH. 10.1145/1278780.1278807. 

    plates.clear();

    // Step 0
    std::vector<std::pair<int, int>> samples;  // (row, col)

    double ww = world_width;
    double wh = world_height;
    double grid_size = d_min/std::sqrt(2);
    int g_rows = static_cast<int>(std::ceil(wh/grid_size));
    int g_cols = static_cast<int>(std::ceil(ww/grid_size));
    std::vector<int> grids(g_rows*g_cols, kNoSample);

    std::vector<int> active_samples;

    int count = 0;

    // Step 1: Select the initial sample
    {
        std::uniform_int_distribution<int> row_dist(0, field_rows - 1);
        std::uniform_int_distribution<int> col_dist(0, field_cols - 1);
        int row = row_dist(rng);
        int col = col_dist(rng);
        samples.push_back({ row, col });

        impl::vector::Vector2D r = impl::cell::CalcWorldPosition(row, col);
        int g_row = static_cast<int>(std::floor(r.y/grid_size));
        int g_col = static_cast<int>(std::floor(r.x/grid_size));
        grids[g_cols*g_row + g_col] = count;

        active_samples.push_back(count);

        ++count;
    }

    // Step 2
    {
        std::uniform_real_distribution<double> d_dist(d_min, 2*d_min);
        while (active_samples.size() > 0) {
            // Choose a parent sample from active ones
            std::uniform_int_distribution<int> index_dist(
                0, active_samples.size() - 1);
            int as_index = index_dist(rng);
            int index = active_samples[as_index];
            const auto& [row, col] = samples[index];
            impl::vector::Vector2D r = impl::cell::CalcWorldPosition(row, col);

            bool found = false;

            // Generate candidate samples
            for (int i = 0; i < kNCandidateSamples; ++i) {
                if (n_samples - 1 < count) { break; }

                // Determine the position of the candidate sample
                impl::vector::Vector2D sample_r = (
                    impl::vector::GetRandomUnitVector(rng));
                sample_r = r + d_dist(rng)*sample_r;
                sample_r.x = impl::a::Wrap(sample_r.x, 0.0, ww);
                {
                    int row = impl::cell::CalcCellRow(sample_r.y);
                    if ((row < 0) || (field_rows - 1 < row)) { continue; }
                }

                int g_row = static_cast<int>(std::floor(sample_r.y/grid_size));
                int g_col = static_cast<int>(std::floor(sample_r.x/grid_size));
                if ((g_row < 0) || (g_rows - 1 < g_row)) { continue; }

                // Scan neighbor samples
                bool emits = true;
                for (int j = -1; j <= 1; ++j) {
                    for (int k = -1; k <= 1; ++k) {
                        int n_g_row = g_row + j;
                        int n_g_col = impl::a::Wrap(g_col + k, 0, g_cols);
                        if ((n_g_row < 0) || (g_rows - 1 < n_g_row)) {
                            continue;
                        }

                        int n_grid_index = g_cols*n_g_row + n_g_col;

                        if ((0 <= n_grid_index)
                                && (n_grid_index < grids.size())) {
                            int n_index = grids[n_grid_index];

                            if (n_index != kNoSample) {
                                const auto& [n_row, n_col] = samples[n_index];
                                impl::vector::Vector2D nr = (
                                    impl::cell::CalcWorldPosition(
                                        n_row, n_col));
                                double d = impl::cell::CalcDistance(
                                    sample_r, nr, ww);
                                if (d < d_min) { emits = false; }
                            }
                        }
                        if (!emits) { break; }
                    }
                    if (!emits) { break; }
                }

                if (emits) {
                    // Emit the candidate sample as an active one
                    samples.push_back(
                        impl::cell::CalcCellRowCol(sample_r.x, sample_r.y));
                    grids[g_cols*g_row + g_col] = count;
                    active_samples.push_back(count);
                    ++count;

                    found = true;
                }
            }
            if (n_samples - 1 < count) { break; }

            // If no candidate samples were emitted, deactivate the parent
            if (!found) {
                active_samples.erase(active_samples.begin() + as_index);
            }
        }
    }

    // Create plates
    for (int id = 0; id < samples.size(); ++id) {
        const auto& [row, col] = samples[id];
        impl::vector::Vector2D r = impl::cell::CalcWorldPosition(row, col);
        impl::plate::Plate plate(id, row, col, r);
        plates.push_back(plate);
    }

    return count;
}

void SplitFieldIntoPlates(
    impl::field::Field& field, std::vector<impl::plate::Plate>& plates,
    std::mt19937& rng)
{
    int rows = field.rows();
    int cols = field.cols();

    std::vector<double> costs(rows*cols);
    std::uniform_real_distribution<double> noise_dist(1.0, kPlateComplexity);
    for (double& cost : costs) {
        cost = noise_dist(rng);
    }

    std::vector<double> ds(
        rows*cols, std::numeric_limits<double>::infinity());  // Distance list
    std::vector<int> plate_ids(rows*cols, -1);

    std::priority_queue<
        std::tuple<double, int, int>,
        std::vector<std::tuple<double, int, int>>,
        std::greater<std::tuple<double, int, int>>> queue;
        // (distance: double, plate ID: int, cell index: int)

    // Register the seed cell of each plate
    for (const impl::plate::Plate& plate : plates) {
        int row = plate.row;
        int col = plate.col;
        int index = impl::cell::CalcCellIndex(row, col, cols);

        ds[index] = 0.0;
        plate_ids[index] = plate.id;

        queue.emplace(0.0, plate.id, index);
    }

    // Dijkstra's algorithm
    while (!queue.empty()) {
        const auto [d, plate_id, index] = queue.top();
        queue.pop();
        if ((d != ds[index]) || (plate_id != plate_ids[index])) {
            continue;
        }

        const auto [row, col] = (
            impl::cell::CalcCellRowColFromIndex(index, cols));
        impl::cell::Cell& cell = field.GetCell(row, col);
        for (impl::cell::Cell& neighbor : cell.neighborhood) {
            int index_next = neighbor.CalcIndex(cols);
            double d_next = d + costs[index_next];

            if (d_next < ds[index_next]) {
                ds[index_next] = d_next;
                plate_ids[index_next] = plate_id;

                queue.emplace(d_next, plate_id, index_next);
            }
        }
    }

    // Split the field into plates
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            impl::cell::Cell& cell = field.GetCell(i, j);
            int index = cell.CalcIndex(cols);
            cell.plate_id = plate_ids[index];
        }
    }
}

}  // namespace

void PlatePool::GeneratePlates(
    int n_plates, impl::field::Field& field, uint32_t seed)
{
    std::mt19937 rng(seed);

    // Sample the position of plates
    {
        double d_min = kDefaultPlateRDistMin;
        while (d_min > kMinimumPlateRDistMin) {
            int actual_n_plates = SamplePlatesPositions(
                plates_, n_plates, d_min, field.world_width(),
                field.world_height(), field.rows(), field.cols(), rng);
            if (n_plates == actual_n_plates) { break; }
            d_min -= 0.5;
        };
    }

    // Split the field into plates
    SplitFieldIntoPlates(field, plates_, rng);

    // Apply velocity to the plates (DEBUG)
    {
        std::uniform_real_distribution<double> speed_dist(0.01, 0.05);
        for (auto& plate : plates_) {
            double speed = speed_dist(rng);  // cell s-1
            impl::vector::Vector2D angle = (
                impl::vector::GetRandomUnitVector(rng));
            plate.v = speed*angle;
        }
    }
}

namespace {

uint32_t CalcHashNoise(int x, int y, uint32_t seed)
{
    uint32_t h = seed;
    h ^= static_cast<uint32_t>(x)*0x9e3779b9u;
    h ^= static_cast<uint32_t>(y)*0x85ebca6bu;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

double CalcRandomValue(int x, int y, uint32_t seed)
{
    double a = static_cast<double>(CalcHashNoise(x, y, seed));
    double b = static_cast<double>(std::numeric_limits<uint32_t>::max());
    return a/b;  // [0.0, 1.0]
}

double Smoothstep(double t)
{
    // Cubic Hermit interpolation
    INUK_ASSERT((0.0 <= t) && (t <= 1.0));
    return t*t*(3.0 - 2.0*t);
}

double Lerp(double a, double b, double t)
{
    return a + t*(b - a);
}

double CalcPeriodicValueNoise(
    double x, double y, int grid_x, int grid_y, uint32_t seed)
{
    double gx = grid_x*x;
    double gy = grid_y*y;
    int ix = static_cast<int>(std::floor(gx));
    int iy = static_cast<int>(std::floor(gy));
    double fx = Smoothstep(gx - static_cast<double>(ix));
    double fy = Smoothstep(gy - static_cast<double>(iy));

    int x0 = impl::a::Wrap(ix, 0, grid_x);
    int y0 = iy;
    int x1 = impl::a::Wrap(ix + 1, 0, grid_x);
    int y1 = iy + 1;

    double v00 = CalcRandomValue(x0, y0, seed);
    double v01 = CalcRandomValue(x0, y1, seed);
    double v10 = CalcRandomValue(x1, y0, seed);
    double v11 = CalcRandomValue(x1, y1, seed);

    double a = Lerp(v00, v10, fx);
    double b = Lerp(v01, v11, fx);
    return Lerp(a, b, fy);  // [0.0, 1.0]
}

double CalcFractalNoise(
    double x, double y, int initial_grid_x, int initial_grid_y, int n_octaves,
    uint32_t seed)
{
    // Fractal Brownian motion (FBM)
    double result = 0.0;
    int grid_x = initial_grid_x;
    int grid_y = initial_grid_y;
    double amplitude = 1.0;
    double total_amplitude = 0.0;
    for (int octave = 0; octave < n_octaves; ++octave) {
        double noise = CalcPeriodicValueNoise(
            x, y, grid_x, grid_y, seed + 1000*octave);
        result += amplitude*noise;
        total_amplitude += amplitude;

        grid_x *= 2;
        grid_y *= 2;
        amplitude /= 2;
    }
    return result/total_amplitude;  // [0.0, 1.0]
}

}  // namespace

double PlatePool::GenerateCrusts(
    impl::field::Field& field, uint32_t seed, int grid_x, int grid_y,
    int n_octaves, double continental_fraction)
{
    double continentalness_threshold = std::numeric_limits<double>::max();

    std::vector<std::pair<double, int>> samples;
        // (continentalness: double, index: int)

    int rows = field.rows();
    int cols = field.cols();

    // Calculate the continentalness of cells
    for (int i = 0; i < field.rows(); ++i) {
        for (int j = 0; j < field.cols(); ++j) {
            impl::cell::Cell& cell = field.GetCell(i, j);

            double x = cell.r.x/field.world_width();
            double y = cell.r.y/field.world_height();
            double value = CalcFractalNoise(
                x, y, grid_x, grid_y, n_octaves, seed);

            cell.continentalness = value;

            int index = impl::cell::CalcCellIndex(i, j, cols);
            samples.push_back({ value, index });
        }
    }

    // Assign crust type to
    std::sort(
        samples.begin(),
        samples.end(),
        [](const std::pair<double, int>& a, const std::pair<double, int>& b) {
            return a.first > b.first;
        });
    int n_continental_cells = static_cast<int>(
        std::round(continental_fraction*rows*cols));

    for (int i = 0; i < samples.size(); ++i) {
        int index = samples[i].second;
        const auto [row, col] = (
            impl::cell::CalcCellRowColFromIndex(index, cols));
        impl::cell::Cell& cell = field.GetCell(row, col);

        if (i < n_continental_cells) {
            // Continental
            cell.crust_type = impl::cell::CrustType::kContinental;
            cell.crust_thickness = kContinentalCrustThickness;

            continentalness_threshold = cell.continentalness;
        } else {
            // Oceanic
            cell.crust_type = impl::cell::CrustType::kOceanic;
            cell.crust_thickness = kOceanicCrustThickness;
        }
    }

    return continentalness_threshold;
}

namespace {

impl::plate::BoundaryType ClassifyBoundaryType(
    double v_rel_n, const impl::vector::Vector2D& v_rel, double threshold)
{
    impl::plate::BoundaryType type = impl::plate::BoundaryType::kInactive;
    double ratio = v_rel_n/v_rel.Length();
    if (ratio < -threshold) {
        type = impl::plate::BoundaryType::kConvergent;
    } else if (threshold < ratio) {
        type = impl::plate::BoundaryType::kDivergent;
    } else {
        type = impl::plate::BoundaryType::kTransform;
    }
    return type;
}

impl::plate::BoundaryFeature ClassifyBoundaryFeature(
    impl::plate::BoundaryType boundary_type,
    impl::cell::CrustType crust_type_1, impl::cell::CrustType crust_type_2)
{
    using CrType = impl::cell::CrustType;
    using BdType = impl::plate::BoundaryType;
    using BdFeat = impl::plate::BoundaryFeature;

    BdFeat feature = BdFeat::kInactive;
    switch (boundary_type) {
    case BdType::kConvergent:
        if ((crust_type_1 == CrType::kOceanic)
                && (crust_type_2 == CrType::kOceanic)) {
            feature = BdFeat::kOceanicOceanicSubduction;
        } else if (crust_type_1 != crust_type_2) {
            feature = BdFeat::kOceanicContinentalSubduction;
        } else {
            feature = BdFeat::kContinentalContinentalCollision;
        }
        break;
    case BdType::kDivergent:
        if ((crust_type_1 == CrType::kOceanic)
                && (crust_type_2 == CrType::kOceanic)) {
            feature = BdFeat::kMidOceanRidge;
        } else {
            feature = BdFeat::kContinentalRift;
        }
        break;
    case BdType::kTransform:
        feature = BdFeat::kTransformFault;
        break;
    default:
        break;
    }
    return feature;
}

}  // namespace

void PlatePool::DetectBoundaries(
    const impl::field::Field& field, double threshold)
{
    INUK_ASSERT(threshold > 0.0);
    boundaries_.clear();

    int rows = field.rows();
    int cols = field.cols();
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            const impl::cell::Cell& cell_1 = field.GetCell(i, j);
            int index_1 = cell_1.CalcIndex(cols);

            // Detect boundaries
            for (const impl::cell::Cell& cell_2 : cell_1.neighborhood) {
                if (cell_1.plate_id == cell_2.plate_id) { continue; }
                int index_2 = cell_2.CalcIndex(cols);

                // Prevent duplicate detections
                if (index_1 >= index_2) { continue; }

                // Classify the boundary type
                const impl::plate::Plate& plate_1 = GetPlate(cell_1.plate_id);
                const impl::plate::Plate& plate_2 = GetPlate(cell_2.plate_id);
                impl::vector::Vector2D v_rel = plate_2.v - plate_1.v;
                    // cell s-1

                impl::vector::Vector2D n = impl::cell::CalcRelativePos(
                    cell_1, cell_2, field.world_width()).Normal();

                double v_rel_n = impl::vector::Dot(v_rel, n);  // cell s-1
                double v_rel_t = (v_rel - v_rel_n*n).Length();
                    // (abs) / cell s-1

                impl::plate::BoundaryType type = ClassifyBoundaryType(
                    v_rel_n, v_rel, threshold);
                impl::plate::BoundaryFeature feature = ClassifyBoundaryFeature(
                    type, cell_1.crust_type, cell_2.crust_type);

                // Register a boundary
                impl::plate::PlateBoundary boundary(
                    plate_1.id, plate_2.id, cell_1.row, cell_1.col, cell_2.row,
                    cell_2.col, n, v_rel_n, v_rel_t, type, feature);
                boundaries_.push_back(boundary);
            }
        }
    }
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    PlatePool::CalcCellColorByPlateId(
        const impl::cell::Cell& cell, int rows, int cols) const
{
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t> color = {
        0x00, 0x00, 0x00, 0xff
    };
    const impl::plate::Plate& plate = GetPlate(cell.plate_id);
    uint8_t g = static_cast<uint8_t>(255.0*plate.col/cols);
    uint8_t b = static_cast<uint8_t>(255.0*plate.row/rows);
    color = { 0xff, g, b, 0xff };
    return color;
}

namespace {

void DrawVectorAdjusted(
    const impl::texture::Texture& target, const impl::vector::Vector2D& v,
    const impl::vector::Vector2D& offset)
{
    impl::vector::Vector2D v_adjusted(4*v.x, 8/std::sqrt(3)*v.y);
    impl::vector::Vector2D offset_adjusted(
        4*(offset.x + 0.5), 4*(2/std::sqrt(3)*offset.y + 0.5));
    target.DrawVector(v_adjusted, offset_adjusted);
}

constexpr double kRenderPlateVelocityScale = 100.0;

}  // namespace

void PlatePool::RenderPlatesInfo(
    const impl::texture::Texture& target,
    const impl::field::Field& field,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::plate::PlateBoundary&)>&
        boundary2rgba) const
{
    target.Clear(0x00, 0x00, 0x00, 0x00);

    // Render plates
    for (const auto& plate : plates_) {
        // Render the seed cell
        impl::cell::Cell seed_cell(plate.row, plate.col);
        seed_cell.Render(
            target,
            [](const impl::cell::Cell& _)
                -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
            {
                return { 0x00, 0xff, 0x00, 0xff };
            });

        // Render the velocy
        target.SetDrawColor(0xff, 0xff, 0x00, 0xff);
        DrawVectorAdjusted(target, kRenderPlateVelocityScale*plate.v, plate.r);
    }

    // Render boundaries
    for (const auto& boundary : boundaries_) {
        const auto [r, g, b, a] = boundary2rgba(boundary);
        target.SetDrawColor(r, g, b, a);

        const impl::cell::Cell& cell_1 = field.GetCell(
            boundary.row_1, boundary.col_1);
        DrawVectorAdjusted(target, boundary.n, cell_1.r);
    }
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    PlatePool::CalcBoundaryColorByType(
        const impl::plate::PlateBoundary& boundary) const
{
    uint8_t r = 0xff;
    uint8_t g = 0x00;
    uint8_t b = 0xff;
    switch (boundary.type) {
    case impl::plate::BoundaryType::kConvergent:
        r = 0xff;
        g = 0x00;
        b = 0x00;
        break;
    case impl::plate::BoundaryType::kDivergent:
        r = 0x00;
        g = 0x00;
        b = 0xff;
        break;
    case impl::plate::BoundaryType::kTransform:
        r = 0x00;
        g = 0xff;
        b = 0x00;
        break;
    case impl::plate::BoundaryType::kInactive:
        r = 0xff;
        g = 0xff;
        b = 0xff;
        break;
    default:
        break;
    }
    return { r, g, b, 0xff };
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    PlatePool::CalcBoundaryColorByFeature(
        const impl::plate::PlateBoundary& boundary) const
{
    uint8_t r = 0x00;
    uint8_t g = 0x00;
    uint8_t b = 0x00;
    switch (boundary.feature) {
    case impl::plate::BoundaryFeature::kOceanicOceanicSubduction:
        r = 0xff;
        g = 0x00;
        b = 0xff;
        break;
    case impl::plate::BoundaryFeature::kOceanicContinentalSubduction:
        r = 0xff;
        g = 0x00;
        b = 0x00;
        break;
    case impl::plate::BoundaryFeature::kContinentalContinentalCollision:
        r = 0xff;
        g = 0xff;
        b = 0x00;
        break;
    case impl::plate::BoundaryFeature::kMidOceanRidge:
        r = 0x00;
        g = 0x00;
        b = 0xff;
        break;
    case impl::plate::BoundaryFeature::kContinentalRift:
        r = 0x00;
        g = 0xff;
        b = 0xff;
        break;
    case impl::plate::BoundaryFeature::kTransformFault:
        r = 0x00;
        g = 0xff;
        b = 0x00;
        break;
    default:
        break;
    }
    return { r, g, b, 0xff };
}

void TerrainGenerator::GenerateBaseElevation(
    impl::field::Field& field, double continentalness_threshold) const
{
    double sl = impl::field::kSeaLevel;
    double boe = kBaseMinOceanicElev;
    double bce = kBaseMaxContinentalElev;
    double ctn_thres = continentalness_threshold;

    for (int i = 0; i < field.rows(); ++i) {
        for (int j = 0; j < field.cols(); ++j) {
            impl::cell::Cell& cell = field.GetCell(i, j);
            double ctn = cell.continentalness;

            switch (cell.crust_type) {
            case impl::cell::CrustType::kOceanic:
                cell.elev = boe + (sl - boe)*ctn/ctn_thres;  // m
                break;
            case impl::cell::CrustType::kContinental:
                cell.elev = (
                    sl + (bce - sl)*(ctn - ctn_thres)/(1.0 - ctn_thres));  // m
                break;
            default:
                cell.elev = 0.0;  // m
                break;
            }
        }
    }
}

}  // namespace civilarium::field::terrain
