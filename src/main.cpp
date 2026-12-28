#include <iostream>

#include "SDL2/SDL.h"

#include "routine/simulation.h"
#include "system/config.h"
#include "system/launch.h"

#if (defined(__WIN32) || defined(__WIN64))
    #include "system/winfunc.h"
#endif

namespace impl {

namespace simulation = civilarium::routine::simulation;
namespace config = civilarium::system::config;
namespace launch = civilarium::system::launch;

}  // namespace impl

int main(int argc, char* argv[])
{
    // Resolve the blurriness of the screen
    #if (defined(__WIN32) || defined(__WIN64))
        civilarium::system::winfunc::ResolveBlurriness();
    #endif

    // Create the main window
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;

    bool initializes_gui = impl::launch::InitGui(
        window, renderer, impl::config::kWindowWidth,
        impl::config::kWindowHeight, impl::config::kTitle,
        impl::config::GetWindowScale());

    // Main routine
    if (initializes_gui) {
        impl::simulation::Simulate(window, renderer);
    }

    // Close the GUI
    impl::launch::CloseGui(window, renderer);

    return 0;
}
