#include "field/render.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <tuple>
#include <utility>
#include <vector>

#include "SDL2/SDL.h"

#include "field/cell.h"
#include "field/field.h"
#include "field/plate.h"
#include "field/terrain.h"
#include "graphics/texture.h"
#include "math/vector.h"

namespace civilarium::field::render {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::field;
namespace plate = civilarium::field::plate;
namespace terrain = civilarium::field::terrain;
namespace texture = civilarium::graphics::texture;
namespace vector = civilarium::math::vector;

}  // namespace impl

std::pair<impl::texture::Texture, impl::texture::RenderRect>
    CreateFieldTexture(SDL_Renderer* renderer, const impl::field::Field& field)
{
    impl::texture::Texture texture(renderer);
    int w = 4*field.cols() + 2;
    int h = 4*field.rows();
    texture.CreateTexture(w, h);
    impl::texture::RenderRect rrect(0, 0, w, h);
    return { std::move(texture), rrect };
}

void DrawVectorOnFieldTexture(
    const impl::texture::Texture& target, const impl::vector::Vector2D& v,
    const impl::vector::Vector2D& offset)
{
    impl::vector::Vector2D v_adjusted(4*v.x, 8/std::sqrt(3)*v.y);
    impl::vector::Vector2D offset_adjusted(
        4*(offset.x + 0.5), 4*(2/std::sqrt(3)*offset.y + 0.5));
    target.DrawVector(v_adjusted, offset_adjusted);
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByRowCol(
        const impl::cell::Cell& cell, const impl::field::Field& field)
{
    uint8_t g = static_cast<uint8_t>(255.0*cell.col/field.cols());
    uint8_t b = static_cast<uint8_t>(255.0*cell.row/field.rows());
    return { 0xff, g, b, 0xff };
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByPlateId(
        const impl::cell::Cell& cell,
        const impl::terrain::PlatePool& plate_pool,
        const impl::field::Field& field)
{
    const impl::plate::Plate& plate = plate_pool.GetPlate(cell.plate_id);
    const impl::cell::Cell& seed_cell = field.GetCell(plate.row, plate.col);
    return CalcCellColorByRowCol(seed_cell, field);
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByCrustType(const impl::cell::Cell& cell)
{
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t> color = {
        0x00, 0x00, 0x00, 0xff
    };
    switch (cell.crust_type) {
    case impl::cell::CrustType::kOceanic:
        color = { 0x13, 0x33, 0x9c, 0xff };
        break;
    case impl::cell::CrustType::kContinental:
        color = { 0xdb, 0xc1, 0x88, 0xff };
        break;
    default:
        break;
    }
    return color;
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByCrustTypeGray(const impl::cell::Cell& cell)
{
    uint8_t c = 0xff;
    switch (cell.crust_type) {
    case impl::cell::CrustType::kOceanic:
        c = 0x00;
        break;
    case impl::cell::CrustType::kContinental:
        c = 0x7f;
        break;
    default:
        break;
    }
    return { c, c, c, 0xff };
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByContinentalness(const impl::cell::Cell& cell)
{
    return impl::texture::CalcGrayscaleColor(cell.continentalness, 0.0, 1.0);
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByElev(const impl::cell::Cell& cell)
{
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t> color = {
        0x00, 0x00, 0x00, 0xff
    };
    double level = std::clamp(cell.elev, kRenderMinElev, kRenderMaxElev);
    if (cell.elev < impl::field::kSeaLevel) {
        level = std::floor(level/1000.0);
        level -= 8.0;
        color = impl::texture::CalcGrayscaleColor(level, -16.0, 16.0);
    } else {
        level = std::floor(level/500.0);
        color = impl::texture::CalcGrayscaleColor(level, -8.0, 8.0);
    }
    return color;
}

void RenderCell(
    const impl::texture::Texture& target, const impl::cell::Cell& cell,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::cell::Cell&)>&
        cell2rgba)
{
    double x = 4.0*cell.col + 2.0*(cell.row % 2);
    double y = 4.0*cell.row;
    const auto [r, g, b, a] = cell2rgba(cell);
    target.SetDrawColor(r, g, b, a);
    target.FillRect(x, y, 4.0, 4.0);
}

void RenderCell(
    const impl::texture::Texture& target, const impl::cell::Cell& cell,
    uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    double x = 4.0*cell.col + 2.0*(cell.row % 2);
    double y = 4.0*cell.row;
    target.SetDrawColor(r, g, b, a);
    target.FillRect(x, y, 4.0, 4.0);
}

void RenderField(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::cell::Cell&)>&
        cell2rgba)
{
    for (int i = 0; i < field.rows(); ++i) {
        for (int j = 0; j < field.cols(); ++j) {
            const impl::cell::Cell& cell = field.GetCell(i, j);
            RenderCell(target, cell, cell2rgba);
        }
    }
}

void RenderFieldCellInfo(
    const impl::texture::Texture& target, const impl::field::Field& field,
    int row, int col)
{
    const impl::cell::Cell& target_cell = field.GetCell(row, col);
    for (int i = 0; i < field.rows(); ++i) {
        for (int j = 0; j < field.cols(); ++j) {
            const impl::cell::Cell& cell = field.GetCell(i, j);
            if (&cell == &target_cell) {
                RenderCell(target, cell, 0xff, 0x00, 0x00, 0xff);
            } else if (std::ranges::any_of(
                    target_cell.neighborhood,
                    [&cell](const impl::cell::Cell& neighbor)
                    {
                        return &neighbor == &cell;
                    })) {
                RenderCell(target, cell, 0x00, 0xff, 0xff, 0xff);
            } else {
                RenderCell(target, cell, 0xff, 0xff, 0xff, 0xff);
            }
        }
    }
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcBoundaryColorByType(const impl::plate::PlateBoundary& boundary)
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
    CalcBoundaryColorByFeature(const impl::plate::PlateBoundary& boundary)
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

namespace {

void RenderPlateSeedCells(
    const impl::texture::Texture& target,
    const std::vector<impl::plate::Plate>& plates)
{
    auto cell2rgba = [](const impl::cell::Cell&)
        -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    {
        return { 0x00, 0xff, 0x00, 0xff };
    };
    for (const auto& plate : plates) {
        impl::cell::Cell seed_cell(plate.row, plate.col);
        RenderCell(target, seed_cell, cell2rgba);
    }
}

void RenderPlateVelocities(
    const impl::texture::Texture& target,
    const std::vector<impl::plate::Plate>& plates)
{
    target.SetDrawColor(0xff, 0xff, 0x00, 0xff);
    for (const auto& plate : plates) {
        DrawVectorOnFieldTexture(
            target, kRenderPlateVelocityScale*plate.v, plate.r);
    }
}

void RenderPlateBoundaries(
    const impl::texture::Texture& target,
    const std::vector<impl::plate::PlateBoundary>& boundaries,
    const impl::field::Field& field,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::plate::PlateBoundary&)>&
        boundary2rgba)
{
    for (const auto& boundary : boundaries) {
        const auto [r, g, b, a] = boundary2rgba(boundary);
        int row_1 = boundary.row_1;
        int col_1 = boundary.col_1;
        const impl::cell::Cell& cell_1 = field.GetCell(row_1, col_1);

        target.SetDrawColor(r, g, b, a);
        DrawVectorOnFieldTexture(target, boundary.n, cell_1.r);
    }
}

}  // namespace

void RenderPlatesInfo(
    const impl::texture::Texture& target,
    const impl::terrain::PlatePool& plate_pool,
    const impl::field::Field& field,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::plate::PlateBoundary&)>&
        boundary2rgba)
{
    target.Clear(0x00, 0x00, 0x00, 0x00);
    RenderPlateSeedCells(target, plate_pool.plates());
    RenderPlateVelocities(target, plate_pool.plates());
    RenderPlateBoundaries(
        target, plate_pool.boundaries(), field, boundary2rgba);
}

std::pair<impl::texture::Texture, impl::texture::RenderRect>
    CreateTopographicTextureRow(
        SDL_Renderer* renderer, const impl::field::Field& field)
{
    impl::texture::Texture texture(renderer);
    int w = 4*field.cols() + 2;
    int h = kTopographicTextureWidth;
    texture.CreateTexture(w, h);
    impl::texture::RenderRect rrect(0, 0, w, h);
    return { std::move(texture), rrect };
}

namespace {

void RenderTPRowElev(
    const impl::texture::Texture& target, const impl::field::Field& field,
    int row)
{
    double th = kTopographicTextureWidth - kTopographicTexturePlateWidth;
    for (int j = 0; j < field.cols(); ++j) {
        const impl::cell::Cell& cell = field.GetCell(row, j);

        const auto [r, g, b, a] = CalcCellColorByElev(cell);
        double x = 4.0*j + 2.0*(row % 2);
        double h = std::clamp(cell.elev, kRenderMinElev, kRenderMaxElev);
        h = std::floor((h - kRenderMinElev)/50.0);

        target.SetDrawColor(r, g, b, a);
        target.FillRect(x, th - h, 4.0, h);
    }
}

void RenderTPRowPlate(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const impl::terrain::PlatePool& plate_pool, int row)
{
    double y = kTopographicTextureWidth - kTopographicTexturePlateWidth;
    double h = kTopographicTexturePlateWidth - 1.0;

    int plate_id_prev = field.GetCell(row, 0).plate_id;

    for (int j = 0; j < field.cols(); ++j) {
        const impl::cell::Cell& cell = field.GetCell(row, j);

        const auto [r, g, b, a] = (
            CalcCellColorByPlateId(cell, plate_pool, field));
        double x = 4.0*j + 2.0*(row % 2);

        target.SetDrawColor(r, g, b, a);
        target.FillRect(x, y, 4.0, h);

        // Border
        if (cell.plate_id != plate_id_prev) {
            target.SetDrawColor(0x1f, 0x3f, 0x6f, 0xff);
            target.DrawLine(x, y, x, y + h);

            plate_id_prev = cell.plate_id;
        }
    }
}

}  // namespace

void RenderTopographicProfileByRow(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const impl::terrain::PlatePool& plate_pool, int row)
{
    target.Clear(0x1f, 0x3f, 0x6f, 0xff);
    RenderTPRowElev(target, field, row);
    RenderTPRowPlate(target, field, plate_pool, row);
}

std::pair<impl::texture::Texture, impl::texture::RenderRect>
    CreateTopographicTextureCol(
        SDL_Renderer* renderer, const impl::field::Field& field)
{
    impl::texture::Texture texture(renderer);
    int w = kTopographicTextureWidth;
    int h = 4*field.rows();
    texture.CreateTexture(w, h);
    impl::texture::RenderRect rrect(0, 0, w, h);
    return { std::move(texture), rrect };
}

namespace {

void RenderTPColElev(
    const impl::texture::Texture& target, const impl::field::Field& field,
    int col)
{
    double tw = kTopographicTextureWidth - kTopographicTexturePlateWidth;
    for (int i = 0; i < field.rows(); ++i) {
        const impl::cell::Cell& cell = field.GetCell(i, col);

        const auto [r, g, b, a] = CalcCellColorByElev(cell);
        double y = 4.0*i;
        double w = std::clamp(cell.elev, kRenderMinElev, kRenderMaxElev);
        w = std::floor((w - kRenderMinElev)/50.0);

        target.SetDrawColor(r, g, b, a);
        target.FillRect(tw - w, y, w, 4.0);
    }
}

void RenderTPColPlate(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const impl::terrain::PlatePool& plate_pool, int col)
{
    double x = kTopographicTextureWidth - kTopographicTexturePlateWidth;
    double w = kTopographicTexturePlateWidth - 1.0;

    int plate_id_prev = field.GetCell(0, col).plate_id;

    for (int i = 0; i < field.rows(); ++i) {
        const impl::cell::Cell& cell = field.GetCell(i, col);

        const auto [r, g, b, a] = (
            CalcCellColorByPlateId(cell, plate_pool, field));
        double y = 4.0*i;

        target.SetDrawColor(r, g, b, a);
        target.FillRect(x, y, w, 4.0);

        // Border
        if (cell.plate_id != plate_id_prev) {
            target.SetDrawColor(0x1f, 0x3f, 0x6f, 0xff);
            target.DrawLine(x, y, x + w, y);

            plate_id_prev = cell.plate_id;
        }
    }
}

}  // namespace

void RenderTopographicProfileByCol(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const impl::terrain::PlatePool& plate_pool, int col)
{
    target.Clear(0x1f, 0x3f, 0x6f, 0xff);
    RenderTPColElev(target, field, col);
    RenderTPColPlate(target, field, plate_pool, col);
}

}  // namespace civilarium::field::render
