#ifndef CIVILARIUM_FIELD_CELL_H_
#define CIVILARIUM_FIELD_CELL_H_

#include <cstdint>
#include <functional>
#include <tuple>
#include <utility>
#include <vector>

#include "graphics/texture.h"
#include "math/vector.h"

namespace civilarium::field::cell {

namespace impl {

namespace texture = civilarium::graphics::texture;
namespace vector = civilarium::math::vector;

}  // namespace impl

double CalcWorldPositionX(int row, int col);
double CalcWorldPositionY(int row);
impl::vector::Vector2D CalcWorldPosition(int row, int col);

int CalcCellRow(double y);
int CalcCellCol(double x, int row);
std::pair<int, int> CalcCellRowCol(double x, double y);

int CalcCellIndex(int row, int col, int cols);
std::pair<int, int> CalcCellRowColFromIndex(int index, int cols);

enum class CrustType : unsigned char {
    kOceanic,
    kContinental,
};

struct Cell {
    int row;
    int col;

    impl::vector::Vector2D r;  // Position (World) / cell

    std::vector<std::reference_wrapper<Cell>> neighborhood;

    int plate_id;

    CrustType crust_type;
    double crust_thickness;  // km
    double continentalness;  // [0.0, 1.0]

    double elev;  // Elevation / m

    Cell(int row, int col)
        : row(row), col(col), r(CalcWorldPosition(row, col)), plate_id(-1),
          crust_type(CrustType::kOceanic), crust_thickness(0.0),
          continentalness(0.0), elev(0.0) {}

    int CalcIndex(int cols) const;

    void Render(
        const impl::texture::Texture& target,
        const std::function<
            std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(const Cell&)>&
            cell2rgba) const;
};

impl::vector::Vector2D CalcRelativePos(
    const Cell& cell_1, const Cell& cell_2, double world_width);

double CalcDistance(
    const impl::vector::Vector2D& v1, const impl::vector::Vector2D& v2,
    double world_width);
double CalcCellDistance(
    const Cell& cell_1, const Cell& cell_2, double world_width);

}  // namespace civilarium::field::cell

#endif  // CIVILARIUM_FIELD_CELL_H_
