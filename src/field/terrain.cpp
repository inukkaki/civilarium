#include "field/terrain.h"

#include <algorithm>
#include <cmath>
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

namespace civilarium::field::terrain {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::field;
namespace plate = civilarium::field::plate;
namespace texture = civilarium::graphics::texture;
namespace a = civilarium::math::arithmetic;
namespace vector = civilarium::math::vector;

}  // namespace impl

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
        // Queue (distance: double, plate ID: int, cell index: int)

    // Register the seed cell of each plate
    for (const impl::plate::Plate& plate : plates) {
        int row = plate.row;
        int col = plate.col;
        int index = cols*row + col;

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

        int row = index/cols;
        int col = index % cols;
        impl::cell::Cell& cell = field.GetCell(row, col);
        for (impl::cell::Cell& neighbor : cell.neighborhood) {
            int index_next = cols*neighbor.row + neighbor.col;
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
            int index = cols*i + j;
            cell.plate_id = plate_ids[index];
        }
    }
}

}  // namespace

void PlatePool::GeneratePlates(
    int n_plates, impl::field::Field& field, std::mt19937::result_type seed)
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
}

void PlatePool::RenderPlatesInfo(const impl::texture::Texture& target) const
{
    target.Clear(0x00, 0x00, 0x00, 0x00);
    for (const auto& plate : plates_) {
        impl::cell::Cell center_cell(plate.row, plate.col);
        center_cell.Render(
            target,
            [](const impl::cell::Cell& _)
                -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
            {
                return { 0x00, 0xff, 0x00, 0xff };
            });
    }
}

}  // namespace civilarium::field::terrain
