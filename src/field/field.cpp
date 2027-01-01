#include "field/field.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <tuple>
#include <vector>

#include "field/cell.h"
#include "field/field.h"
#include "graphics/texture.h"
#include "math/arithmetic.h"
#include "system/assert.h"

namespace civilarium::field::field {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::plate;
namespace texture = civilarium::graphics::texture;
namespace a = civilarium::math::arithmetic;

}  // namespace impl

impl::cell::Cell& Field::GetCell(int row, int col)
{
    INUK_ASSERT((0 <= row) && (row < rows_));
    INUK_ASSERT((0 <= col) && (col < cols_));
    int i = impl::cell::CalcCellIndex(row, col, cols_);
    INUK_ASSERT((0 <= i) && (static_cast<std::size_t>(i) < cells_.size()));
    return cells_[i];
}

const impl::cell::Cell& Field::GetCell(int row, int col) const
{
    INUK_ASSERT((0 <= row) && (row < rows_));
    INUK_ASSERT((0 <= col) && (col < cols_));
    int i = impl::cell::CalcCellIndex(row, col, cols_);
    INUK_ASSERT((0 <= i) && (static_cast<std::size_t>(i) < cells_.size()));
    return cells_[i];
}

void Field::InitCells()
{
    cells_.clear();
    for (int i = 0; i < rows_; ++i) {
        for (int j = 0; j < cols_; ++j) {
            impl::cell::Cell cell(i, j);
            cells_.push_back(cell);
        }
    }
    SetNeighborhoodOfCells();
}

void Field::Render(
    const impl::texture::Texture& target,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::cell::Cell&)>&
        cell2rgba) const
{
    for (const auto& cell : cells_) {
        cell.Render(target, cell2rgba);
    }
}

void Field::RenderCellInfo(
    const impl::texture::Texture& target, int row, int col) const
{
    const impl::cell::Cell& target_cell = GetCell(row, col);
    for (const auto& cell : cells_) {
        if (&cell == &target_cell) {
            cell.Render(
                target,
                [](const impl::cell::Cell& _)
                    -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
                {
                    return { 0xff, 0x00, 0x00, 0xff };
                });
        } else if (std::ranges::any_of(
                target_cell.neighborhood,
                [&cell](const impl::cell::Cell& neighbor)
                {
                    return &neighbor == &cell;
                })) {
            cell.Render(
                target,
                [](const impl::cell::Cell& _)
                    -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
                {
                    return { 0x00, 0xff, 0xff, 0xff };
                });
        } else {
            cell.Render(
                target,
                [](const impl::cell::Cell& _)
                    -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
                {
                    return { 0xff, 0xff, 0xff, 0xff };
                });
        }
    }
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    Field::CalcCellColorByRowCol(const impl::cell::Cell& cell) const
{
    uint8_t g = static_cast<uint8_t>(255.0*cell.col/cols_);
    uint8_t b = static_cast<uint8_t>(255.0*cell.row/rows_);
    return { 0xff, g, b, 0xff };
}

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    Field::CalcCellColorByCrustType(const impl::cell::Cell& cell) const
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
    Field::CalcCellColorByCrustTypeGray(const impl::cell::Cell& cell) const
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
    Field::CalcCellColorByContinentalness(const impl::cell::Cell& cell) const
{
    return impl::texture::CalcGrayscaleColor(cell.continentalness, 0.0, 1.0);
}

namespace {

constexpr double kRenderMinElev = -8000.0;  // m
constexpr double kRenderMaxElev = 4000.0;   // m

}  // namespace

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    Field::CalcCellColorByElev(const impl::cell::Cell& cell) const
{
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t> color = {
        0x00, 0x00, 0x00, 0xff
    };
    double level = std::clamp(cell.elev, kRenderMinElev, kRenderMaxElev);
    if (cell.elev < kSeaLevel) {
        level = std::floor(level/1000.0);
        level -= 8.0;
        color = impl::texture::CalcGrayscaleColor(level, -16.0, 16.0);
    } else {
        level = std::floor(level/500.0);
        color = impl::texture::CalcGrayscaleColor(level, -8.0, 8.0);
    }
    return color;
}

namespace {

void RenderElevationProfile(
    const impl::texture::Texture& target, int index, const impl::cell::Cell& cell)
{
    double x = 4.0*index;

    // Sea level
    {
        double y = std::floor((kSeaLevel - kRenderMinElev)/50.0);
        target.SetDrawColor(0x00, 0x00, 0xff, 0xff);
        target.FillRect(x, 239.0 - y, 4.0, y);
    }

    // Elevation
    {
        double y = std::clamp(cell.elev, kRenderMinElev, kRenderMaxElev);
        y = std::floor((y - kRenderMinElev)/50.0);
        target.SetDrawColor(0xff, 0xff, 0xff, 0xff);
        target.FillRect(x, 239.0 - y, 4.0, y);
    }
}

}  // namespace

void Field::RenderElevationProfileByRow(
    const impl::texture::Texture& target, int row) const
{
    target.Clear(0x00, 0x00, 0x00, 0x00);
    for (int col = 0; col < cols_; ++col) {
        const impl::cell::Cell& cell = GetCell(row, col);
        RenderElevationProfile(target, col, cell);
    }
}

void Field::SetNeighborhoodOfCells()
{
    for (auto& cell : cells_) {
        cell.neighborhood.clear();
        int r = cell.row;
        int c = cell.col;
        if (r > 0) {
            int c1 = -1;
            int c2 = -1;
            if (r % 2 == 0) {
                c1 = impl::a::Wrap(c - 1, 0, cols_);
                c2 = c;
            } else {
                c1 = c;
                c2 = impl::a::Wrap(c + 1, 0, cols_);
            }
            cell.neighborhood.push_back(std::ref(GetCell(r - 1, c1)));
            cell.neighborhood.push_back(std::ref(GetCell(r - 1, c2)));
        }
        cell.neighborhood.push_back(
            std::ref(GetCell(r, impl::a::Wrap(c - 1, 0, cols_))));
        cell.neighborhood.push_back(
            std::ref(GetCell(r, impl::a::Wrap(c + 1, 0, cols_))));
        if (r < rows_ - 1) {
            int c1 = -1;
            int c2 = -1;
            if (r % 2 == 0) {
                c1 = impl::a::Wrap(c - 1, 0, cols_);
                c2 = c;
            } else {
                c1 = c;
                c2 = impl::a::Wrap(c + 1, 0, cols_);
            }
            cell.neighborhood.push_back(std::ref(GetCell(r + 1, c1)));
            cell.neighborhood.push_back(std::ref(GetCell(r + 1, c2)));
        }
    }
}

}  // namespace civilarium::field::field
