#include "field/cell.h"

#include <cstdint>
#include <functional>
#include <tuple>

#include "graphics/texture.h"

namespace civilarium::field::cell {

namespace impl {

namespace texture = civilarium::graphics::texture;

}  // namespace impl

void Cell::Render(
    const impl::texture::Texture& target,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(const Cell&)>&
        cell2rgba) const
{
    double x = 2.0*col_ + (row_ % 2);
    double y = 2.0*row_;
    const auto [r, g, b, a] = cell2rgba(*this);
    target.SetDrawColor(r, g, b, a);
    target.FillRect(x, y, 2.0, 2.0);
}

}  // namespace civilarium::field::cell
