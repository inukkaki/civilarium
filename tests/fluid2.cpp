// Fluid simulator (with OpenMP)

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

#include "SDL2/SDL.h"

#include "graphics/texture.h"
#include "interface/keyboard.h"
#include "interface/mouse.h"
#include "math/arithmetic.h"
#include "math/vector.h"
#include "routine/event.h"
#include "system/assert.h"
#include "system/launch.h"
#include "time/framerate.h"

#if (defined(__WIN32) || defined(__WIN64))
    #include "system/winfunc.h"
#endif

namespace impl {

namespace texture = civilarium::graphics::texture;
namespace kbd = civilarium::interface::keyboard;
namespace mouse = civilarium::interface::mouse;
namespace arithmetic = civilarium::math::arithmetic;
namespace vector = civilarium::math::vector;
namespace event = civilarium::routine::event;
namespace launch = civilarium::system::launch;
namespace framerate = civilarium::time::framerate;

}  // namespace impl

constexpr int kWindowWidth = 1024;
constexpr int kWindowHeight = 512;

constexpr int kFrameRate = 60;  // s-1

constexpr int kFieldWidth = 128;
constexpr int kFieldHeight = 64;

constexpr double kDensity = 100.0;  // kg m-3
constexpr double kL = 0.01;         // m

constexpr int kNIters = 50;
constexpr double kSorValue = 1.9;

constexpr double kFieldRenderScale = 8.0;
constexpr double kVelocityRenderScale = 50.0;

void CalcColorMap(
    double v, double v_min, double v_max, uint8_t& r, uint8_t& g, uint8_t& b)
{
    INUK_ASSERT(v_max >= v_min);
    double width = v_max - v_min;
    double n = 0.5;
    if (!impl::arithmetic::EqualsZero(width)) {
        n = (std::clamp(v, v_min, v_max) - v_min)/width;
    }
    int level = static_cast<int>(4*n);
    double c = 4*(n - level/4.0);
    switch (level) {
    case 0:
        r = 0x00;
        g = static_cast<uint8_t>(255*c);
        b = 0xff;
        break;
    case 1:
        r = 0x00;
        g = 0xff;
        b = static_cast<uint8_t>(255*(1 - c));
        break;
    case 2:
        r = static_cast<uint8_t>(255*c);
        g = 0xff;
        b = 0x00;
        break;
    case 3:
        r = 0xff;
        g = static_cast<uint8_t>(255*(1 - c));
        b = 0x00;
        break;
    default:
        r = 0xff;
        g = 0x00;
        b = 0x00;
        break;
    }
}

class Fluid {
public:
    Fluid(int width, int height, double density, double l, int n_iters,
          double sor_value)
        : w_(width), h_(height), density_(density), l_(l), n_iters_(n_iters),
          sor_value_(sor_value)
    {
        s_.assign(h_, std::vector<double>(w_, 1.0));
        p_.assign(h_, std::vector<double>(w_, 0.0));
        vv_.assign(h_, std::vector<double>(w_ + 1, 0.0));
        vh_.assign(h_ + 1, std::vector<double>(w_, 0.0));
        vv_next_.assign(h_, std::vector<double>(w_ + 1, 0.0));
        vh_next_.assign(h_ + 1, std::vector<double>(w_, 0.0));
    }

    void Init()
    {
        // Obstacle
        for (int i = 0; i < h_; ++i) {
            for (int j = 0; j < w_; ++j) {
                double rx = j - 40.0;
                double ry = i - h_/2.0;
                double r = std::sqrt(rx*rx + ry*ry);
                if (r < 12.0) {
                    s_[i][j] = 0.0;
                }
            }
        }

        // Ceiling and floor
        for (int j = 0; j < w_; ++j) {
            s_[0][j] = 0.0;
            s_[h_ - 1][j] = 0.0;
        }
    }

    double CalcDivergence(int i, int j) const
    {
        INUK_ASSERT(i <= h_ - 2);
        INUK_ASSERT(j <= w_ - 2);
        double div = (-vh_[i][j] - vv_[i][j] + vv_[i][j + 1] + vh_[i + 1][j]);
            // m s-1
        return div;
    }

    void AdjustVelocityBasedOnDivergence(int i, int j, double coeff_p)
    {
        if (impl::arithmetic::EqualsZero(s_[i][j])) {
            return;
        }

        double sy0 = s_[i - 1][j];
        double sx0 = s_[i][j - 1];
        double sx1 = s_[i][j + 1];
        double sy1 = s_[i + 1][j];
        double s = sy0 + sx0 + sx1 + sy1;
        if (impl::arithmetic::EqualsZero(s)) {
            return;
        }

        double div = CalcDivergence(i, j);  // m s-1
        double p = -div/s;                  // m s-1
        p *= sor_value_;
        p_[i][j] += coeff_p*p;

        vh_[i][j] -= p*sy0;
        vv_[i][j] -= p*sx0;
        vv_[i][j + 1] += p*sx1;
        vh_[i + 1][j] += p*sy1;
    }

    void SolveIncompressibility(double dt)
    {
        double coeff_p = density_*l_/dt;  // kg m-2 s-1
        for (int iter = 0; iter < n_iters_; ++iter) {
            #pragma omp parallel for
            for (int i = 1; i < h_ - 1; ++i) {
                int offset = i % 2;
                #pragma omp parallel for
                for (int j = 1 + offset; j < w_ - 1; j += 2) {
                    AdjustVelocityBasedOnDivergence(i, j, coeff_p);
                }
            }

            #pragma omp parallel for
            for (int i = 1; i < h_ - 1; ++i) {
                int offset = (i + 1) % 2;
                #pragma omp parallel for
                for (int j = 1 + offset; j < w_ - 1; j += 2) {
                    AdjustVelocityBasedOnDivergence(i, j, coeff_p);
                }
            }
        }
    }

    void Extrapolate()
    {
        for (int i = 0; i < h_; ++i) {
            vv_[i][0] = vv_[i][1];
            vv_[i][w_] = vv_[i][w_ - 1];
        }
        for (int j = 0; j < w_; ++j) {
            vh_[0][j] = vh_[1][j];
            vh_[h_][j] = vh_[h_ - 1][j];
        }
    }

    double AverageVv(int i, int j) const
    {
        INUK_ASSERT((1 <= i) && (i <= h_ - 1));
        INUK_ASSERT((0 <= j) && (j <= w_ - 2));
        double v = (
            vv_[i - 1][j] + vv_[i - 1][j + 1] + vv_[i][j] + vv_[i][j + 1])/4;
        return v;
    }

    double AverageVh(int i, int j) const
    {
        INUK_ASSERT((0 <= i) && (i <= h_ - 2));
        INUK_ASSERT((1 <= j) && (j <= w_ - 1));
        double v = (
            vh_[i][j - 1] + vh_[i][j] + vh_[i + 1][j - 1] + vh_[i + 1][j])/4;
        return v;
    }

    void AdvectVv(double dt, int i, int j, double l2)
    {
        INUK_ASSERT((0 <= i) && (i <= h_ - 1));
        INUK_ASSERT((1 <= j) && (j <= w_ - 1));
        if (!impl::arithmetic::EqualsZero(s_[i][j])
                && !impl::arithmetic::EqualsZero(s_[i][j - 1])) {
            double x = j*l_;
            double y = i*l_ + l2;
            double vv = vv_[i][j];
            double vh = AverageVh(i, j);
            x -= vv*dt;
            y -= vh*dt;
            int i0 = std::clamp(static_cast<int>((y - l2)/l_), 0, h_ - 1);
            int i1 = std::clamp(i0 + 1, 0, h_ - 1);
            int j0 = std::clamp(static_cast<int>(x/l_), 0, w_ - 1);
            int j1 = std::clamp(j0 + 1, 0, w_ - 1);
            double u0 = (x - j0*l_)/l_;
            double u1 = 1.0 - u0;
            double v0 = ((y - l2) - i0*l_)/l_;
            double v1 = 1.0 - v0;
            vv_next_[i][j] = (
                u1*v1*vv_[i0][j0] + u0*v1*vv_[i0][j1] + u1*v0*vv_[i1][j0]
                + u0*v0*vv_[i1][j1]);
        }
    }

    void AdvectVh(double dt, int i, int j, double l2)
    {
        INUK_ASSERT((1 <= i) && (i <= h_ - 1));
        INUK_ASSERT((0 <= j) && (j <= w_ - 1));
        if (!impl::arithmetic::EqualsZero(s_[i][j])
                && !impl::arithmetic::EqualsZero(s_[i - 1][j])) {
            double x = j*l_ + l2;
            double y = i*l_;
            double vv = AverageVv(i, j);
            double vh = vh_[i][j];
            x -= vv*dt;
            y -= vh*dt;
            int i0 = std::clamp(static_cast<int>(y/l_), 0, h_ - 1);
            int i1 = std::clamp(i0 + 1, 0, h_ - 1);
            int j0 = std::clamp(static_cast<int>((x - l2)/l_), 0, w_ - 1);
            int j1 = std::clamp(j0 + 1, 0, w_ - 1);
            double u0 = ((x - l2) - j0*l_)/l_;
            double u1 = 1.0 - u0;
            double v0 = (y - i0*l_)/l_;
            double v1 = 1.0 - v0;
            vh_next_[i][j] = (
                u1*v1*vh_[i0][j0] + u0*v1*vh_[i0][j1] + u1*v0*vh_[i1][j0]
                + u0*v0*vh_[i1][j1]);
        }
    }

    void AdvectVelocity(double dt)
    {
        vv_next_ = vv_;
        vh_next_ = vh_;
        double l2 = l_/2;
        #pragma omp parallel for
        for (int i = 1; i < h_ - 1; ++i) {
            #pragma omp parallel for
            for (int j = 1; j < w_ - 1; ++j) {
                AdvectVv(dt, i, j, l2);
                AdvectVh(dt, i, j, l2);
            }
        }
        vv_ = vv_next_;
        vh_ = vh_next_;
    }

    void Simulate(double dt)
    {
        for (int i = 0; i < h_; ++i) {
            vv_[i][1] = 1.0;
        }

        p_.assign(h_, std::vector<double>(w_, 0.0));
        SolveIncompressibility(dt);
        Extrapolate();
        AdvectVelocity(dt);
    }

    void RenderPressure(const impl::texture::Texture& texture) const
    {
        double p_min = std::numeric_limits<double>::max();
        double p_max = -std::numeric_limits<double>::max();
        for (const auto& row : p_) {
            double p_min_tmp = *std::min_element(row.begin(), row.end());
            double p_max_tmp = *std::max_element(row.begin(), row.end());
            if (p_min_tmp < p_min) {
                p_min = p_min_tmp;
            }
            if (p_max < p_max_tmp) {
                p_max = p_max_tmp;
            }
        }

        texture.Clear(0x00, 0x00, 0x00, 0x00);
        for (int i = 0; i < h_; ++i) {
            for (int j = 0; j < w_; ++j) {
                uint8_t r, g, b;
                CalcColorMap(p_[i][j], p_min, p_max, r, g, b);
                uint8_t a = static_cast<uint8_t>(
                    255*std::clamp(s_[i][j], 0.0, 1.0));
                texture.SetDrawColor(r, g, b, a);
                texture.DrawPoint(j, i);
            }
        }
    }

    void RenderVelocity(const impl::texture::Texture& texture) const
    {
        texture.Clear(0x00, 0x00, 0x00, 0x00);
        texture.SetDrawColor(0x00, 0x00, 0x00, 0xff);
        for (int i = 0; i < h_; ++i) {
            for (int j = 0; j < w_; ++j) {
                impl::vector::Vector2D v;
                v.x = (vv_[i][j] + vv_[i][j + 1])/2;
                v.y = (vh_[i][j] + vh_[i + 1][j])/2;
                v *= kVelocityRenderScale;
                impl::vector::Vector2D offset(j + 0.5, i + 0.5);
                offset *= kFieldRenderScale;
                texture.DrawVector(v, offset);
            }
        }
    }

private:
    int w_;
    int h_;

    double density_;  // kg m-3
    double l_;        // Length of one side of a cell / m

    int n_iters_;       // Number of iterations
    double sor_value_;  // Used for Successive Over-Relaxation

    std::vector<std::vector<double>> s_;  // Emptiness of the cell

    std::vector<std::vector<double>> p_;  // Pressure / kg m-1 s-2

    std::vector<std::vector<double>> vv_;  // Velocity (vertical) / m s-1
    std::vector<std::vector<double>> vh_;  // Velocity (horizontal) / m s-1
    std::vector<std::vector<double>> vv_next_;
    std::vector<std::vector<double>> vh_next_;
};

void MainRoutine(SDL_Window* window, SDL_Renderer* renderer)
{
    // Fluid
    Fluid fluid(kFieldWidth, kFieldHeight, kDensity, kL, kNIters, kSorValue);
    fluid.Init();

    double dt = 1/60.0;  // s-1

    // Texture
    impl::texture::Texture main_texture(renderer);
    main_texture.CreateTexture(kWindowWidth, kWindowHeight);
    impl::texture::RenderRect src_rect(0, 0, kWindowWidth, kWindowHeight);

    impl::texture::Texture p_texture(renderer);
    impl::texture::Texture v_texture(renderer);
    p_texture.CreateTexture(kFieldWidth, kFieldHeight);
    v_texture.CreateTexture(
        kFieldWidth*kFieldRenderScale, kFieldHeight*kFieldRenderScale);
    impl::texture::RenderRect fluid_rect(
        0, 0, static_cast<int>(kFieldRenderScale*kFieldWidth),
        static_cast<int>(kFieldRenderScale*kFieldHeight));

    // Interfaces
    impl::kbd::Keyboard kbd;
    impl::mouse::Mouse mouse;

    // Frame rate
    int frame_rate = kFrameRate;  // s -1

    impl::framerate::FrameRateAdjuster fra(frame_rate);
    impl::framerate::FrameRateMeasurer frm;
    double measured_frame_rate = 0.0;

    // Main routine
    bool quits = false;
    while (!quits) {
        // Handle events
        quits = impl::event::HandleEvents(kbd, mouse);

        // Clear the main texture
        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0xff);
        SDL_RenderClear(renderer);
        main_texture.Clear(0x00, 0x00, 0x00, 0xff);

        // Simulation
        fluid.Simulate(dt);

        // Render the fluid
        fluid.RenderPressure(p_texture);
        fluid.RenderVelocity(v_texture);
        p_texture.Render(main_texture, fluid_rect, 0.0, 0.0);
        v_texture.Render(main_texture, fluid_rect, 0.0, 0.0);

        // Update the window
        main_texture.Render(nullptr, src_rect, 0.0, 0.0);
        SDL_RenderPresent(renderer);

        // Frame rate
        if (frm.MeasureFrameRate(measured_frame_rate)) {
            std::cout << "FPS: " << measured_frame_rate << std::endl;
        }
        fra.Adjust();
    }
}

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
        window, renderer, kWindowWidth, kWindowHeight, "fluid", 1.0f);

    // Main routine
    if (initializes_gui) {
        MainRoutine(window, renderer);
    }

    // Close the GUI
    impl::launch::CloseGui(window, renderer);

    return 0;
}
