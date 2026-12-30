#ifndef CIVILARIUM_FIELD_TERRAIN_H_
#define CIVILARIUM_FIELD_TERRAIN_H_

#include <random>
#include <vector>

#include "field/field.h"
#include "field/plate.h"
#include "graphics/texture.h"

namespace civilarium::field::terrain {

namespace impl {

namespace field = civilarium::field::field;
namespace plate = civilarium::field::plate;
namespace texture = civilarium::graphics::texture;

}  // namespace impl

inline constexpr int kDefaultNPlates = 15;

inline constexpr double kDefaultPlateRDistMin = 40.0;
inline constexpr double kMinimumPlateRDistMin = 12.0;

inline constexpr double kPlateComplexity = 100.0;

inline constexpr double kDefaultPlateBoundaryThreshold = 0.2;

class PlatePool {
public:
    PlatePool() {}

    const std::vector<impl::plate::Plate>& plates() const { return plates_; }

    void GeneratePlates(
        int n_plates, impl::field::Field& field,
        std::mt19937::result_type seed);
    void DetectBoundaries(const impl::field::Field& field, double threshold);

    void RenderPlatesInfo(
        const impl::texture::Texture& target,
        const impl::field::Field& field) const;

private:
    std::vector<impl::plate::Plate> plates_;
    std::vector<impl::plate::PlateBoundary> boundaries_;
};

}  // namespace civilarium::field::terrain

#endif  // CIVILARIUM_FIELD_TERRAIN_H_
