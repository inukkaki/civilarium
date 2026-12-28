#include "routine/simulation.h"

#include "SDL2/SDL.h"

#include "graphics/texture.h"
#include "routine/event.h"
#include "system/config.h"
#include "time/framerate.h"

// DEBUG
#include <iomanip>
#include <iostream>

namespace civilarium::routine::simulation {

namespace impl {

namespace texture = civilarium::graphics::texture;
namespace event = civilarium::routine::event;
namespace config = civilarium::system::config;
namespace framerate = civilarium::time::framerate;

}  // namespace impl

void Simulate(SDL_Window* window, SDL_Renderer* renderer)
{
    // DEBUG

    // Texture
    impl::texture::Texture texture_main(renderer);
    texture_main.CreateTexture(
        impl::config::kWindowWidth, impl::config::kWindowHeight);
    impl::texture::RenderRect rr_main(
        0, 0, impl::config::kWindowWidth, impl::config::kWindowHeight);

    // Frame rate
    impl::framerate::FrameRateAdjuster fra(impl::config::GetFrameRate());
    impl::framerate::FrameRateMeasurer frm;
    double measured_frame_rate = 0.0;

    // Main loop
    bool quits = false;
    while (!quits) {
        // Handle events
        quits = impl::event::HandleEvents();

        // Clear the main texture
        texture_main.Clear(0x1f, 0x3f, 0x6f, 0xff);

        // Update the window
        texture_main.Render(nullptr, rr_main, 0.0, 0.0);
        SDL_RenderPresent(renderer);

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
