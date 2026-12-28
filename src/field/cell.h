#ifndef CIVILARIUM_FIELD_CELL_H_
#define CIVILARIUM_FIELD_CELL_H_

#include <cstdint>
#include <functional>
#include <tuple>

#include "graphics/texture.h"

namespace civilarium::field::cell {

namespace impl {

namespace texture = civilarium::graphics::texture;

}  // namespace impl

class Cell {
public:
    Cell(int row, int col) : row_(row), col_(col) {}

    int row() const { return row_; }
    int col() const { return col_; }

    void Render(
        const impl::texture::Texture& target,
        const std::function<
            std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(const Cell&)>&
            cell2rgba) const;

private:
    int row_;
    int col_;
};

}  // namespace civilarium::field::cell

#endif  // CIVILARIUM_FIELD_CELL_H_
