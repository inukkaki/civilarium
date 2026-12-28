#include "field/field.h"

#include <cstdint>
#include <functional>
#include <tuple>

#include "field/cell.h"
#include "graphics/texture.h"

namespace civilarium::field::field {

namespace impl {

namespace cell = civilarium::field::cell;
namespace texture = civilarium::graphics::texture;

}  // namespace impl

void Field::InitCells()
{
    cells_.clear();
    for (int i = 0; i < h_; ++i) {
        for (int j = 0; j < w_; ++j) {
            impl::cell::Cell cell(i, j);
            cells_.push_back(cell);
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

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    Field::CalcCellByRowCol(const impl::cell::Cell& cell) const
{
    uint8_t g = static_cast<uint8_t>(255.0*cell.col()/w_);
    uint8_t b = static_cast<uint8_t>(255.0*cell.row()/h_);
    return { 0xff, g, b, 0xff };
}

}  // namespace civilarium::field::field
