#include "routine/simulation.h"

#include "SDL2/SDL.h"

// DEBUG
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <tuple>

#include "field/cell.h"
#include "field/field.h"
#include "graphics/texture.h"
#include "interface/keyboard.h"
#include "interface/mouse.h"
#include "routine/event.h"
#include "system/config.h"
#include "time/framerate.h"

namespace civilarium::routine::simulation {

namespace impl {

namespace cell = civilarium::field::cell;
namespace field = civilarium::field::field;
namespace texture = civilarium::graphics::texture;
namespace kbd = civilarium::interface::keyboard;
namespace mouse = civilarium::interface::mouse;
namespace event = civilarium::routine::event;
namespace config = civilarium::system::config;
namespace framerate = civilarium::time::framerate;

}  // namespace impl

void Simulate(SDL_Window* window, SDL_Renderer* renderer)
{
    // DEBUG

    // Field
    int fs = 4;   // Field scale
    int fbw = 4;  // Field base width
    int fbh = 2;  // Field base height
    int fw = fs*fbw;
    int fh = fs*fbh;
    impl::field::Field field(fs, fbw, fbh);

    // Texture
    impl::texture::Texture texture_main(renderer);
    texture_main.CreateTexture(
        impl::config::kWindowWidth, impl::config::kWindowHeight);
    impl::texture::RenderRect rr_main(
        0, 0, impl::config::kWindowWidth, impl::config::kWindowHeight);

    int texf_w = 2*fw + 1;
    int texf_h = 2*fh;
    impl::texture::Texture texture_f(renderer);
    texture_f.CreateTexture(texf_w, texf_h);
    impl::texture::RenderRect rr_f(0, 0, texf_w, texf_h);

    // Interfaces
    impl::kbd::Keyboard kbd;
    impl::mouse::Mouse mouse;

    int row = 0;
    int col = 0;

    auto cell2color = [&field](const impl::cell::Cell& cell)
        -> std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>
    {
        return field.CalcCellColorByRowCol(cell);
    };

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
        row = (fh + (row % fh)) % fh;
        col = (fw + (col % fw)) % fw;

        //field.Render(texture_f, cell2color);
        field.RenderCellInfo(texture_f, row, col);

        // Render
        texture_f.Render(texture_main, rr_f, 10.0, 5.0);

        // Update the window
        texture_main.Render(nullptr, rr_main, 0.0, 0.0);
        SDL_RenderPresent(renderer);

        // Interfaces
        kbd.Update();
        mouse.Update();

        // Frame rate
        if (frm.MeasureFrameRate(measured_frame_rate)) {
            std::cout
                << "FPS: "
                << std::fixed << std::setprecision(3) << measured_frame_rate
                << std::endl;
        }
        fra.Adjust();
    }
}

}  // namespace civilarium::routine::simulation
