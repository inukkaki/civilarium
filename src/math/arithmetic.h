#ifndef CIVILARIUM_MATH_ARITHMETIC_H_
#define CIVILARIUM_MATH_ARITHMETIC_H_

namespace civilarium::math::arithmetic {

inline constexpr double kZeroTolerance = 1e-15;

bool EqualsZero(double x);

int Wrap(int x, int min, int max);
double Wrap(double x, double min, double max);

}  // namespace civilarium::math::arithmetic

#endif  // CIVILARIUM_MATH_ARITHMETIC_H_
