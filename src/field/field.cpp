#include "field/field.h"

#include <algorithm>
#include <functional>
#include <vector>

#include "field/cell.h"
#include "field/field.h"
#include "math/arithmetic.h"
#include "system/assert.h"

namespace civilarium::field::field {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::plate;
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
