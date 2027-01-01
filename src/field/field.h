#ifndef CIVILARIUM_FIELD_FIELD_H_
#define CIVILARIUM_FIELD_FIELD_H_

#include <cstdint>
#include <functional>
#include <tuple>
#include <vector>

#include "field/cell.h"
#include "field/plate.h"
#include "graphics/texture.h"

namespace civilarium::field::field {

namespace impl {

namespace cell = civilarium::field::cell;
namespace plate = civilarium::field::plate;
namespace texture = civilarium::graphics::texture;

}  // namespace impl

inline constexpr double kSeaLevel = 0.0;  // m

inline constexpr int kFieldDefaultRows = 129;
inline constexpr int kFieldDefaultCols = 256;

class Field {
public:
    Field(int rows, int cols)
        : rows_(rows), cols_(cols),
        world_width_(impl::cell::CalcWorldPositionX(0, cols_)),
        world_height_(impl::cell::CalcWorldPositionY(rows_))
    {
        InitCells();
    }

    int rows() const { return rows_; }
    int cols() const { return cols_; }

    double world_width() const { return world_width_; }
    double world_height() const { return world_height_; }

    impl::cell::Cell& GetCell(int row, int col);
    const impl::cell::Cell& GetCell(int row, int col) const;

    void InitCells();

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
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
        CalcCellColorByCrustType(const impl::cell::Cell& cell) const;
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
        CalcCellColorByCrustTypeGray(const impl::cell::Cell& cell) const;
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
        CalcCellColorByContinentalness(const impl::cell::Cell& cell) const;
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
        CalcCellColorByElev(const impl::cell::Cell& cell) const;

    void RenderElevationProfileByRow(
        const impl::texture::Texture& target, int row) const;

private:
    int rows_;  // Num of cell rows
    int cols_;  // Num of cell columns

    std::vector<impl::cell::Cell> cells_;

    double world_width_;   // Width (world) / cell
    double world_height_;  // Height (world) / cell

    void SetNeighborhoodOfCells();
};

}  // namespace civilarium::field::field

#endif  // CIVILARIUM_FIELD_FIELD_H_
