#include "field/cell.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <tuple>
#include <utility>

#include "graphics/texture.h"
#include "math/vector.h"

namespace civilarium::field::cell {

namespace impl {

namespace texture = civilarium::graphics::texture;
namespace vector = civilarium::math::vector;

}  // namespace impl

double CalcWorldPositionX(int row, int col)
{
    return col + (row % 2)/2.0;  // cell
}

double CalcWorldPositionY(int row)
{
    return std::sqrt(3.0)/2*row;  // cell
}

impl::vector::Vector2D CalcWorldPosition(int row, int col)
{
    return impl::vector::Vector2D(
        CalcWorldPositionX(row, col), CalcWorldPositionY(row));  // cell
}

int CalcCellRow(double y)
{
    return static_cast<int>(2/std::sqrt(3.0)*y);
}

int CalcCellCol(double x, int row)
{
    return static_cast<int>(x - (row % 2)/2.0);
}

std::pair<int, int> CalcCellRowCol(double x, double y)
{
    int row = CalcCellRow(y);
    int col = CalcCellCol(x, row);
    return { row, col };
}

int CalcCellIndex(int row, int col, int cols)
{
    return cols*row + col;
}

std::pair<int, int> CalcCellRowColFromIndex(int index, int cols)
{
    int row = index/cols;
    int col = index % cols;
    return { row, col };
}

int Cell::CalcIndex(int cols) const
{
    return cols*row + col;
}

void Cell::Render(
    const impl::texture::Texture& target,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(const Cell&)>&
        cell2rgba) const
{
    double x = 2.0*(2.0*col + (row % 2));
    double y = 4.0*row;
    const auto [r, g, b, a] = cell2rgba(*this);
    target.SetDrawColor(r, g, b, a);
    target.FillRect(x, y, 4.0, 4.0);
}

impl::vector::Vector2D CalcRelativePos(
    const Cell& cell_1, const Cell& cell_2, double world_width)
{
    impl::vector::Vector2D r_rel = cell_2.r - cell_1.r;
    if (world_width/2 < r_rel.x) {
        r_rel.x -= world_width;
    } else if (r_rel.x < -world_width/2) {
        r_rel.x += world_width;
    }
    return r_rel;
}

double CalcDistance(
    const impl::vector::Vector2D& v1, const impl::vector::Vector2D& v2,
    double world_width)
{
    double dx = std::abs(v2.x - v1.x);
    dx = std::min(dx, world_width - dx);
    double dy = v2.y - v1.y;
    return std::sqrt(dx*dx + dy*dy);  // cell
}

double CalcCellDistance(
    const Cell& cell_1, const Cell& cell_2, double world_width)
{
    return CalcDistance(cell_1.r, cell_2.r, world_width);  // cell
}

}  // namespace civilarium::field::cell
