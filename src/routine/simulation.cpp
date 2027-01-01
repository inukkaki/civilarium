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

    // Field & terrain
    int f_rows = impl::field::kFieldDefaultRows;
    int f_cols = impl::field::kFieldDefaultCols;
    impl::field::Field field(f_rows, f_cols);

    std::uint32_t seed = 0u;

    impl::terrain::PlatePool plate_pool;
    plate_pool.GeneratePlates(impl::terrain::kDefaultNPlates, field, seed);
    double continentalness_threshold = plate_pool.GenerateCrusts(
        field, seed, 8, 4, 8, impl::terrain::kDefaultContinentalFraction);
    plate_pool.DetectBoundaries(
        field, impl::terrain::kDefaultPlateBoundaryThreshold);

    impl::terrain::TerrainGenerator tgen;
    tgen.GenerateBaseElevation(field, continentalness_threshold);

    // Texture
    impl::texture::Texture texture_main(renderer);
    texture_main.CreateTexture(
        impl::config::kWindowWidth, impl::config::kWindowHeight);
    impl::texture::RenderRect rr_main(
        0, 0, impl::config::kWindowWidth, impl::config::kWindowHeight);

    int texf_w = 2*(2*f_cols + 1);
    int texf_h = 2*2*f_rows;
    impl::texture::Texture texture_f(renderer);
    texture_f.CreateTexture(texf_w, texf_h);
    impl::texture::RenderRect rr_f(0, 0, texf_w, texf_h);

    auto cell2color = [&field, &plate_pool](const impl::cell::Cell& cell)
        -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    {
        //return field.CalcCellColorByRowCol(cell);
        //return field.CalcCellColorByCrustType(cell);
        //return field.CalcCellColorByCrustTypeGray(cell);
        //return field.CalcCellColorByContinentalness(cell);
        return field.CalcCellColorByElev(cell);
        //return plate_pool.CalcCellColorByPlateId(cell, field.rows(), field.cols());
    };
    field.Render(texture_f, cell2color);

    impl::texture::Texture texture_profile(renderer);
    texture_profile.CreateTexture(texf_w, 240);
    impl::texture::RenderRect rr_profile(0, 0, texf_w, 240);
    field.RenderElevationProfileByRow(texture_profile, 50);

    impl::texture::Texture texture_plates(renderer);
    texture_plates.CreateTexture(texf_w, texf_h);

    auto boundary2color = [&plate_pool](const impl::plate::PlateBoundary& boundary)
        -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    {
        //return plate_pool.CalcBoundaryColorByType(boundary);
        return plate_pool.CalcBoundaryColorByFeature(boundary);
    };
    plate_pool.RenderPlatesInfo(texture_plates, field, boundary2color);

    // Interfaces
    impl::kbd::Keyboard kbd;
    impl::mouse::Mouse mouse;

    int row = 0;
    int col = 0;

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
        //texture_main.Clear(0x1f, 0x3f, 0x6f, 0xff);
        texture_main.Clear(0x00, 0x00, 0x00, 0xff);

        // DEBUG
        if (kbd.Presses(impl::kbd::KeyCode::kW)) { --row; }
        if (kbd.Presses(impl::kbd::KeyCode::kA)) { --col; }
        if (kbd.Presses(impl::kbd::KeyCode::kD)) { ++col; }
        if (kbd.Presses(impl::kbd::KeyCode::kS)) { ++row; }
        row = impl::a::Wrap(row, 0, f_rows);
        col = impl::a::Wrap(col, 0, f_cols);

        //field.RenderCellInfo(texture_f, row, col);

        // Render
        texture_f.Render(texture_main, rr_f, 0.0, 0.0);
        texture_plates.Render(texture_main, rr_f, 0.0, 0.0);
        texture_profile.Render(texture_main, rr_profile, 0.0, texf_h);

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
