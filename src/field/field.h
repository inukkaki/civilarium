#ifndef CIVILARIUM_FIELD_FIELD_H_
#define CIVILARIUM_FIELD_FIELD_H_

#include <cstdint>
#include <functional>
#include <tuple>
#include <vector>

#include "field/cell.h"
#include "graphics/texture.h"

namespace civilarium::field::field {

namespace impl {

namespace cell = civilarium::field::cell;
namespace texture = civilarium::graphics::texture;

}  // namespace impl

class Field {
public:
    Field(int scale, int base_width, int base_height)
        : scale_(scale), w_(scale*base_width), h_(scale*base_height)
    {
        InitCells();
    }

    impl::cell::Cell& GetCell(int row, int col);
    const impl::cell::Cell& GetCell(int row, int col) const;

    void InitCells();
    void SetNeighborhoodOfCells();

    void Render(
        const impl::texture::Texture& target,
        const std::function<
            std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
                const impl::cell::Cell&)>&
            cell2rgba) const;
    void RenderCellInfo(
        const impl::texture::Texture& target, int row, int col) const;

    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
        CalcCellColorByRowCol(const impl::cell::Cell& cell) const;

private:
    int scale_;
    int w_;      // Num of cell columns
    int h_;      // Num of cell rows

    std::vector<impl::cell::Cell> cells_;
};

}  // namespace civilarium::field::field

#endif  // CIVILARIUM_FIELD_FIELD_H_
