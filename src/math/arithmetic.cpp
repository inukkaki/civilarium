#include "math/arithmetic.h"

#include <cmath>

#include "system/assert.h"

namespace civilarium::math::arithmetic {

bool EqualsZero(double x)
{
    return (-kZeroTolerance < x) && (x < kZeroTolerance);
}

int Wrap(int x, int min, int max)
{
    INUK_ASSERT(min < max);
    int range = max - min;
    return min + ((range + ((x - min) % range)) % range);
}

double Wrap(double x, double min, double max)
{
    INUK_ASSERT(min < max);
    double range = max - min;
    return min + std::fmod(range + std::fmod(x - min, range), range);
}

}  // namespace civilarium::math::arithmetic
