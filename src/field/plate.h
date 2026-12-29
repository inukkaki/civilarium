#ifndef CIVILARIUM_FIELD_PLATE_H_
#define CIVILARIUM_FIELD_PLATE_H_

#include "math/vector.h"

namespace civilarium::field::plate {

namespace impl {

namespace vector = civilarium::math::vector;

}  // namespace impl

enum class CrustType : unsigned char {
    kOceanic,
    kContinental,
};

struct Plate {
    int id;

    int row;
    int col;

    impl::vector::Vector2D r;  // Position (world) / cell
    impl::vector::Vector2D v;  // Velocity (world) / cell s-1

    CrustType crust_type;

    Plate(int id, int row, int col, impl::vector::Vector2D r)
        : id(id), row(row), col(col), r(r) {}
};

}  // namespace civilarium::field::plate

#endif  // CIVILARIUM_FIELD_PLATE_H_
