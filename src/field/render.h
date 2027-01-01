#ifndef CIVILARIUM_FIELD_RENDER_H_
#define CIVILARIUM_FIELD_RENDER_H_

#include <cstdint>
#include <functional>
#include <tuple>
#include <utility>

#include "SDL2/SDL.h"

#include "field/cell.h"
#include "field/field.h"
#include "field/plate.h"
#include "field/terrain.h"
#include "graphics/texture.h"
#include "math/vector.h"

namespace civilarium::field::render {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::field;
namespace plate = civilarium::field::plate;
namespace terrain = civilarium::field::terrain;
namespace texture = civilarium::graphics::texture;
namespace vector = civilarium::math::vector;

}  // namespace impl

inline constexpr double kRenderMinElev = -8000.0;  // m
inline constexpr double kRenderMaxElev = 4000.0;   // m

std::pair<impl::texture::Texture, impl::texture::RenderRect>
    CreateFieldTexture(
        SDL_Renderer* renderer, const impl::field::Field& field);

void DrawVectorOnFieldTexture(
    const impl::texture::Texture& target, const impl::vector::Vector2D& v,
    const impl::vector::Vector2D& offset);

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByRowCol(
        const impl::cell::Cell& cell, const impl::field::Field& field);
std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByPlateId(
        const impl::cell::Cell& cell,
        const impl::terrain::PlatePool& plate_pool,
        const impl::field::Field& field);
std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByCrustType(const impl::cell::Cell& cell);
std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByCrustTypeGray(const impl::cell::Cell& cell);
std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByContinentalness(const impl::cell::Cell& cell);
std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcCellColorByElev(const impl::cell::Cell& cell);

void RenderCell(
    const impl::texture::Texture& target, const impl::cell::Cell& cell,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::cell::Cell&)>&
        cell2rgba);
void RenderCell(
    const impl::texture::Texture& target, const impl::cell::Cell& cell,
    uint8_t r, uint8_t g, uint8_t b, uint8_t a);

void RenderField(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::cell::Cell&)>&
        cell2rgba);
void RenderFieldCellInfo(
    const impl::texture::Texture& target, const impl::field::Field& field,
    int row, int col);

inline constexpr double kRenderPlateVelocityScale = 100.0;

std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcBoundaryColorByType(const impl::plate::PlateBoundary& boundary);
std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    CalcBoundaryColorByFeature(const impl::plate::PlateBoundary& boundary);

void RenderPlatesInfo(
    const impl::texture::Texture& target,
    const impl::terrain::PlatePool& plate_pool,
    const impl::field::Field& field,
    const std::function<
        std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>(
            const impl::plate::PlateBoundary&)>&
        boundary2rgba);

inline constexpr int kTopographicTextureWidth = 250;
inline constexpr int kTopographicTexturePlateWidth = 10;

std::pair<impl::texture::Texture, impl::texture::RenderRect>
    CreateTopographicTextureRow(
        SDL_Renderer* renderer, const impl::field::Field& field);

void RenderTopographicProfileByRow(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const impl::terrain::PlatePool& plate_pool, int row);

std::pair<impl::texture::Texture, impl::texture::RenderRect>
    CreateTopographicTextureCol(
        SDL_Renderer* renderer, const impl::field::Field& field);

void RenderTopographicProfileByCol(
    const impl::texture::Texture& target, const impl::field::Field& field,
    const impl::terrain::PlatePool& plate_pool, int col);

}  // namespace civilarium::field::render

#endif  // CIVILARIUM_FIELD_RENDER_H_
