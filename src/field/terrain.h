#ifndef CIVILARIUM_FIELD_TERRAIN_H_
#define CIVILARIUM_FIELD_TERRAIN_H_

#include <cstdint>
#include <vector>

#include "field/cell.h"
#include "field/field.h"
#include "field/plate.h"

namespace civilarium::field::terrain {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::field;
namespace plate = civilarium::field::plate;

}  // namespace impl

inline constexpr int kDefaultNPlates = 20;

inline constexpr double kDefaultPlateRDistMin = 40.0;
inline constexpr double kMinimumPlateRDistMin = 12.0;

inline constexpr double kPlateComplexity = 100.0;

inline constexpr double kDefaultPlateBoundaryThreshold = 0.2;

inline constexpr double kContinentalCrustThickness = 35.0;  // km
inline constexpr double kOceanicCrustThickness = 7.0;       // km

inline constexpr double kDefaultContinentalFraction = 0.35;

class PlatePool {
public:
    PlatePool() {}

    const std::vector<impl::plate::Plate>& plates() const { return plates_; }
    const std::vector<impl::plate::PlateBoundary>& boundaries() const
    {
        return boundaries_;
    }

    impl::plate::Plate& GetPlate(int id);
    const impl::plate::Plate& GetPlate(int id) const;

    void GeneratePlates(
        int n_plates, impl::field::Field& field, uint32_t seed);
    double GenerateCrusts(
        impl::field::Field& field, uint32_t seed, int grid_x, int grid_y,
        int n_octaves, double continental_fraction);
    void DetectBoundaries(const impl::field::Field& field, double threshold);

private:
    std::vector<impl::plate::Plate> plates_;
    std::vector<impl::plate::PlateBoundary> boundaries_;
};

inline constexpr double kBaseMinOceanicElev = -6000.0;     // m
inline constexpr double kBaseMaxContinentalElev = 1000.0;  // m

class TerrainGenerator {
public:
    TerrainGenerator() {}

    void GenerateBaseElevation(
        impl::field::Field& field, double continentalness_threshold) const;
};

}  // namespace civilarium::field::terrain

#endif  // CIVILARIUM_FIELD_TERRAIN_H_
