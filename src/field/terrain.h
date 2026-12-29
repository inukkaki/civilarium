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

inline constexpr double kDefaultPlateRDistMin = 50.0;
inline constexpr double kMinimumPlateRDistMin = 12.0;

inline constexpr double kPlateComplexity = 100.0;

class PlatePool {
public:
    PlatePool() {}

    const std::vector<impl::plate::Plate>& plates() const { return plates_; }

    void GeneratePlates(
        int n_plates, impl::field::Field& field,
        std::mt19937::result_type seed);

    void RenderPlatesInfo(const impl::texture::Texture& target) const;

private:
    std::vector<impl::plate::Plate> plates_;
};

}  // namespace civilarium::field::terrain

#endif  // CIVILARIUM_FIELD_TERRAIN_H_
