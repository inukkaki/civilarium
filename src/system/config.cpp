#include "system/config.h"

#include "system/assert.h"

namespace civilarium::system::config {

namespace {

float gWindowScale = kDefaultWindowScale;

}  // namespace

float GetWindowScale()
{
    return gWindowScale;
}

void SetWindowScale(float window_scale)
{
    INUK_ASSERT(window_scale > 0.0f);
    gWindowScale = window_scale;
}

namespace {

int gFrameRate = kDefaultFrameRate;  // s-1

}  // namespace

int GetFrameRate()
{
    return gFrameRate;
}

void SetFrameRate(int frame_rate)
{
    INUK_ASSERT(frame_rate > 0);
    gFrameRate = frame_rate;
}

}  // namespace civilarium::system::config
