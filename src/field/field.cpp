#include "field/field.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <tuple>

#include "field/cell.h"
#include "graphics/texture.h"
#include "system/assert.h"

namespace civilarium::field::field {

namespace impl {

namespace cell = civilarium::field::cell;
namespace texture = civilarium::graphics::texture;

}  // namespace impl

impl::cell::Cell& Field::GetCell(int row, int col)
{
    INUK_ASSERT((0 <= row) && (row < h_));
    INUK_ASSERT((0 <= col) && (col < w_));
    int i = w_*row + col;
    INUK_ASSERT((0 <= i) && (static_cast<std::size_t>(i) < cells_.size()));
    return cells_[i];
}

const impl::cell::Cell& Field::GetCell(int row, int col) const
{
    INUK_ASSERT((0 <= row) && (row < h_));
    INUK_ASSERT((0 <= col) && (col < w_));
    int i = w_*row + col;
    INUK_ASSERT((0 <= i) && (static_cast<std::size_t>(i) < cells_.size()));
    return cells_[i];
}

void Field::InitCells()
{
    cells_.clear();
    for (int i = 0; i < h_; ++i) {
        for (int j = 0; j < w_; ++j) {
            impl::cell::Cell cell(i, j);
            cells_.push_back(cell);
        }
    }
    SetNeighborhoodOfCells();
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
                c1 = (w_ + ((c - 1) % w_)) % w_;
                c2 = c;
            } else {
                c1 = c;
                c2 = (c + 1) % w_;
            }
            cell.neighborhood.push_back(std::ref(GetCell(r - 1, c1)));
            cell.neighborhood.push_back(std::ref(GetCell(r - 1, c2)));
        }
        cell.neighborhood.push_back(
            std::ref(GetCell(r, (w_ + ((c - 1) % w_)) % w_)));
        cell.neighborhood.push_back(std::ref(GetCell(r, (c + 1) % w_)));
        if (r < h_ - 1) {
            int c1 = -1;
            int c2 = -1;
            if (r % 2 == 0) {
                c1 = (w_ + ((c - 1) % w_)) % w_;
                c2 = c;
            } else {
                c1 = c;
                c2 = (c + 1) % w_;
            }
            cell.neighborhood.push_back(std::ref(GetCell(r + 1, c1)));
            cell.neighborhood.push_back(std::ref(GetCell(r + 1, c2)));
        }
    }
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
    uint8_t g = static_cast<uint8_t>(255.0*cell.col/w_);
    uint8_t b = static_cast<uint8_t>(255.0*cell.row/h_);
    return { 0xff, g, b, 0xff };
}

}  // namespace civilarium::field::field
