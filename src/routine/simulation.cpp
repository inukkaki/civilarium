#include "routine/simulation.h"

#include "SDL2/SDL.h"

#include "routine/event.h"
#include "time/framerate.h"

// DEBUG
#include <iomanip>
#include <iostream>

namespace civilarium::routine::simulation {

namespace impl {

namespace event = civilarium::routine::event;
namespace framerate = civilarium::time::framerate;

}  // namespace impl

void Simulate(SDL_Window* window, SDL_Renderer* renderer)
{
    // DEBUG

    // Frame rate
    impl::framerate::FrameRateAdjuster fra(60);
    impl::framerate::FrameRateMeasurer frm;
    double measured_frame_rate = 0.0;

    // Main loop
    bool quits = false;
    while (!quits) {
        // Handle events
        quits = impl::event::HandleEvents();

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
