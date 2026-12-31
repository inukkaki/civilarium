#ifndef CIVILARIUM_FIELD_PLATE_H_
#define CIVILARIUM_FIELD_PLATE_H_

#include "math/vector.h"

namespace civilarium::field::plate {

namespace impl {

namespace vector = civilarium::math::vector;

}  // namespace impl

struct Plate {
    int id;  // Same as the index in PlatePool

    int row;
    int col;

    impl::vector::Vector2D r;  // Position (world) / cell
    impl::vector::Vector2D v;  // Velocity (world) / cell s-1

    Plate(int id, int row, int col, impl::vector::Vector2D r)
        : id(id), row(row), col(col), r(r) {}
};

enum class BoundaryType : unsigned char {
    kConvergent,
    kDivergent,
    kTransform,
    kInactive,
};

enum class BoundaryFeature : unsigned char {
    kOceanicOceanicSubduction,
    kOceanicContinentalSubduction,
    kContinentalContinentalCollision,
    kMidOceanRidge,
    kContinentalRift,
    kTransformFault,
    kInactive,
};

struct PlateBoundary {
    int plate_id_1;  // Plate 1
    int plate_id_2;  // Plate 2

    // Cells that are composed of this boundary
    int row_1, col_1;  // Cell 1 (has a smaller index than cell 2)
    int row_2, col_2;  // Cell 2

    impl::vector::Vector2D n;  // Unit normal vector from cell 1 to 2

    double v_rel_n;  // Relative velocity in the normal direction / cell s-1
    double v_rel_t;
        // Relative velocity in the tangential direction (abs) / cell s-1

    BoundaryType type;

    PlateBoundary(
        int plate_id_1, int plate_id_2, int row_1, int col_1, int row_2,
        int col_2, const impl::vector::Vector2D& n, double v_rel_n,
        double v_rel_t, BoundaryType type, BoundaryFeature feature)
        : plate_id_1(plate_id_1), plate_id_2(plate_id_2), row_1(row_1),
          col_1(col_1), row_2(row_2), col_2(col_2), n(n), v_rel_n(v_rel_n),
          v_rel_t(v_rel_t), type(type), feature(feature) {}

    BoundaryFeature feature;
};

}  // namespace civilarium::field::plate

#endif  // CIVILARIUM_FIELD_PLATE_H_
