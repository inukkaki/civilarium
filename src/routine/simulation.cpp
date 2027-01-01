#include "routine/simulation.h"

#include "SDL2/SDL.h"

// DEBUG
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <tuple>

#include "field/cell.h"
#include "field/field.h"
#include "field/plate.h"
#include "field/render.h"
#include "field/terrain.h"
#include "graphics/texture.h"
#include "interface/keyboard.h"
#include "interface/mouse.h"
#include "math/arithmetic.h"
#include "routine/event.h"
#include "system/config.h"
#include "time/framerate.h"

namespace civilarium::routine::simulation {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::field;
namespace plate = civilarium::field::plate;
namespace frender = civilarium::field::render;
namespace terrain = civilarium::field::terrain;
namespace texture = civilarium::graphics::texture;
namespace kbd = civilarium::interface::keyboard;
namespace mouse = civilarium::interface::mouse;
namespace a = civilarium::math::arithmetic;
namespace event = civilarium::routine::event;
namespace config = civilarium::system::config;
namespace framerate = civilarium::time::framerate;

}  // namespace impl

void Simulate(SDL_Window* window, SDL_Renderer* renderer)
{
    // DEBUG

    // Field
    int f_rows = impl::field::kFieldDefaultRows;
    int f_cols = impl::field::kFieldDefaultCols;
    impl::field::Field field(f_rows, f_cols);

    // Terrain generation
    std::uint32_t seed = 0u;

    impl::terrain::PlatePool plate_pool;
    plate_pool.GeneratePlates(impl::terrain::kDefaultNPlates, field, seed);
    double continentalness_threshold = plate_pool.GenerateCrusts(
        field, seed, 8, 4, 8, impl::terrain::kDefaultContinentalFraction);
    plate_pool.DetectBoundaries(
        field, impl::terrain::kDefaultPlateBoundaryThreshold);

    impl::terrain::TerrainGenerator tgen;
    tgen.GenerateBaseElevation(field, continentalness_threshold);

    // Texture (main)
    impl::texture::Texture texture_main(renderer);
    texture_main.CreateTexture(
        impl::config::kWindowWidth, impl::config::kWindowHeight);
    impl::texture::RenderRect rr_main(
        0, 0, impl::config::kWindowWidth, impl::config::kWindowHeight);

    // Texture (field)
    auto [texture_f, rr_f] = impl::frender::CreateFieldTexture(renderer, field);

    auto cell2rgba = [&field, &plate_pool](const impl::cell::Cell& cell)
        -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    {
        //return impl::frender::CalcCellColorByRowCol(cell, field);
        //return impl::frender::CalcCellColorByPlateId(cell, plate_pool, field);
        //return impl::frender::CalcCellColorByCrustType(cell);
        //return impl::frender::CalcCellColorByCrustTypeGray(cell);
        //return impl::frender::CalcCellColorByContinentalness(cell);
        return impl::frender::CalcCellColorByElev(cell);
    };
    impl::frender::RenderField(texture_f, field, cell2rgba);

    // Texture (topographic profiles)
    int row = 0;
    int col = 0;
    int row_prev = row;
    int col_prev = col;

    auto [texture_tr, rr_tr] = (
        impl::frender::CreateTopographicTextureRow(renderer, field));
    impl::frender::RenderTopographicProfileByRow(texture_tr, field, plate_pool, row);

    auto [texture_tc, rr_tc] = (
        impl::frender::CreateTopographicTextureCol(renderer, field));
    impl::frender::RenderTopographicProfileByCol(texture_tc, field, plate_pool, col);

    // Texture (plates)
    auto [texture_plates, _] = impl::frender::CreateFieldTexture(renderer, field);

    auto boundary2rgba = [](const impl::plate::PlateBoundary& boundary)
        -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    {
        //return impl::frender::CalcBoundaryColorByType(boundary);
        return impl::frender::CalcBoundaryColorByFeature(boundary);
    };
    impl::frender::RenderPlatesInfo(texture_plates, plate_pool, field, boundary2rgba);

    // Interfaces
    impl::kbd::Keyboard kbd;
    impl::mouse::Mouse mouse;

    // Frame rate
    impl::framerate::FrameRateAdjuster fra(impl::config::GetFrameRate());
    impl::framerate::FrameRateMeasurer frm;
    double measured_frame_rate = 0.0;

    // Main loop
    bool quits = false;
    while (!quits) {
        // Handle events
        quits = impl::event::HandleEvents(kbd, mouse);

        // Clear the main texture
        texture_main.Clear(0x1f, 0x3f, 0x6f, 0xff);

        // DEBUG
        if (kbd.Presses(impl::kbd::KeyCode::kW)) { --row; }
        if (kbd.Presses(impl::kbd::KeyCode::kA)) { --col; }
        if (kbd.Presses(impl::kbd::KeyCode::kD)) { ++col; }
        if (kbd.Presses(impl::kbd::KeyCode::kS)) { ++row; }
        row = impl::a::Wrap(row, 0, f_rows);
        col = impl::a::Wrap(col, 0, f_cols);

        //impl::frender::RenderFieldCellInfo(texture_f, field, row, col);

        if (row_prev != row) {
            impl::frender::RenderTopographicProfileByRow(texture_tr, field, plate_pool, row);
            row_prev = row;
        }
        if (col_prev != col) {
            impl::frender::RenderTopographicProfileByCol(texture_tc, field, plate_pool, col);
            col_prev = col;
        }

        // Render
        texture_f.Render(texture_main, rr_f, 0.0, 0.0);
        texture_plates.Render(texture_main, rr_f, 0.0, 0.0);
        texture_tr.Render(texture_main, rr_tr, 0.0, texture_f.h());
        texture_tc.Render(texture_main, rr_tc, texture_f.w(), 0.0);

        {
            impl::cell::Cell dummy_cell(row, col);
            impl::frender::RenderCell(texture_main, dummy_cell, 0xff, 0x00, 0x00, 0xff);
        }

        // Update the window
        texture_main.Render(nullptr, rr_main, 0.0, 0.0);
        SDL_RenderPresent(renderer);

        // Interfaces
        kbd.Update();
        mouse.Update();

        // Frame rate
        if (frm.MeasureFrameRate(measured_frame_rate)) {
            /*std::cout
                << "FPS: "
                << std::fixed << std::setprecision(3) << measured_frame_rate
                << std::endl;*/
        }
        fra.Adjust();
    }
}

}  // namespace civilarium::routine::simulation
