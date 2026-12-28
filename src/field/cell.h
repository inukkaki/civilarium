#ifndef CIVILARIUM_FIELD_CELL_H_
#define CIVILARIUM_FIELD_CELL_H_

#include <cstdint>
#include <functional>
#include <tuple>
#include <vector>

#include "graphics/texture.h"

namespace civilarium::field::cell {

namespace impl {

namespace texture = civilarium::graphics::texture;

}  // namespace impl

struct Cell {
    int row;
    int col;

    std::vector<std::reference_wrapper<Cell>> neighborhood;

    Cell(int row, int col) : row(row), col(col) {}

    void Render(
        const impl::texture::Texture& target,
        const std::function<
            std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(const Cell&)>&
            cell2rgba) const;
};

}  // namespace civilarium::field::cell

#endif  // CIVILARIUM_FIELD_CELL_H_
