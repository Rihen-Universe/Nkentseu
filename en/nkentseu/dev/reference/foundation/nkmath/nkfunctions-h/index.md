# NkFunctions.h

`#include "NKMath/NkFunctions.h"`

## Types

- [nkentseu::math::Ldiv](../nkentseu-math-ldiv/index.md)
- [nkentseu::math::NkPrimitiveType](../nkentseu-math-nkprimitivetype/index.md)

## Functions

### NkRadiansFromDegrees

```cpp
float32 NkRadiansFromDegrees(float32 degrees) noexcept
```

Converts an angle from degrees to radians (float32)

### NkRadiansFromDegrees

```cpp
float64 NkRadiansFromDegrees(float64 degrees) noexcept
```

Converts an angle from degrees to radians (float64)

### NkDegreesFromRadians

```cpp
float32 NkDegreesFromRadians(float32 radians) noexcept
```

Converts an angle from radians to degrees (float32)

### NkDegreesFromRadians

```cpp
float64 NkDegreesFromRadians(float64 radians) noexcept
```

Converts an angle from radians to degrees (float64)

### NkToRadians

```cpp
float32 NkToRadians(float32 degrees) noexcept
```

Legacy alias for NkRadiansFromDegrees (float32)

### NkToRadians

```cpp
float64 NkToRadians(float64 degrees) noexcept
```



### NkToDegrees

```cpp
float32 NkToDegrees(float32 radians) noexcept
```

Legacy alias for NkDegreesFromRadians (float32)

### NkToDegrees

```cpp
float64 NkToDegrees(float64 radians) noexcept
```



### NkAbs

```cpp
template <typename T> T NkAbs(const T &t)
```



### NkAbs

```cpp
int32 NkAbs(int32 v) noexcept
```

Absolute value for a signed 32-bit integer

### NkAbs

```cpp
int64 NkAbs(int64 v) noexcept
```

Absolute value for a signed 64-bit integer

### NkFabs

```cpp
float32 NkFabs(float32 v) noexcept
```

Absolute value for a 32-bit float

### NkFabs

```cpp
float64 NkFabs(float64 v) noexcept
```

Absolute value for a 64-bit float

### NkMin

```cpp
template <typename T> T NkMin(T a, T b) noexcept
```

Minimum of two values of the same type

### NkMax

```cpp
template <typename T> T NkMax(T a, T b) noexcept
```

Maximum of two values of the same type

### NkMin

```cpp
template <typename T> T NkMin(std::initializer_list<T> list) noexcept
```

Minimum of a list of values of the same type

### NkMax

```cpp
template <typename T> T NkMax(std::initializer_list<T> list) noexcept
```

Maximum of a list of values of the same type

### NkClamp

```cpp
template <typename T> T NkClamp(T v, T lo, T hi) noexcept
```

Clamps a value into the interval [lo, hi]

### NkSaturate

```cpp
template <typename T> T NkSaturate(T v) noexcept
```

Clamps a value into the interval [0, 1]

### NkIsNearlyZero

```cpp
nk_bool NkIsNearlyZero(float32 value, float32 absEpsilon = constants::kCompareAbsEpsilonF) noexcept
```

Tests whether a float32 is "almost zero"

### NkIsNearlyZero

```cpp
nk_bool NkIsNearlyZero(float64 value, float64 absEpsilon = constants::kCompareAbsEpsilonD) noexcept
```

Tests whether a float64 is "almost zero"

### NkNearlyEqual

```cpp
nk_bool NkNearlyEqual(float32 a, float32 b, float32 absEpsilon = constants::kCompareAbsEpsilonF, float32 relEpsilon = constants::kCompareRelEpsilonF) noexcept
```

Compares two float32 with an absolute and a relative tolerance

### NkNearlyEqual

```cpp
nk_bool NkNearlyEqual(float64 a, float64 b, float64 absEpsilon = constants::kCompareAbsEpsilonD, float64 relEpsilon = constants::kCompareRelEpsilonD) noexcept
```

Compares two float64 with an absolute and a relative tolerance

### NkFloor

```cpp
float32 NkFloor(float32 x) noexcept
```

Rounds down to the integer below (floor)

### NkFloor

```cpp
float64 NkFloor(float64 x) noexcept
```



### NkCeil

```cpp
float32 NkCeil(float32 x) noexcept
```

Rounds up to the integer above (ceil)

### NkCeil

```cpp
float64 NkCeil(float64 x) noexcept
```



### NkTrunc

```cpp
float32 NkTrunc(float32 x) noexcept
```

Rounds toward zero (truncation)

### NkTrunc

```cpp
float64 NkTrunc(float64 x) noexcept
```



### NkRound

```cpp
float32 NkRound(float32 x) noexcept
```

Rounds to the nearest integer (half away from zero)

### NkRound

```cpp
float64 NkRound(float64 x) noexcept
```



### NkSqrt

```cpp
float32 NkSqrt(float32 x) noexcept
```

Square root (float32)

### NkSqrt

```cpp
float64 NkSqrt(float64 x) noexcept
```



### NkRsqrt

```cpp
float32 NkRsqrt(float32 x) noexcept
```

Inverse square root (1/√x)

### NkRsqrt

```cpp
float64 NkRsqrt(float64 x) noexcept
```



### NkCbrt

```cpp
float32 NkCbrt(float32 x) noexcept
```

Cube root

### NkCbrt

```cpp
float64 NkCbrt(float64 x) noexcept
```



### NkExp

```cpp
float32 NkExp(float32 x) noexcept
```

Exponential (e^x)

### NkExp

```cpp
float64 NkExp(float64 x) noexcept
```



### NkLog

```cpp
float32 NkLog(float32 x) noexcept
```

Natural logarithm (ln(x))

### NkLog

```cpp
float64 NkLog(float64 x) noexcept
```



### NkLog10

```cpp
float32 NkLog10(float32 x) noexcept
```

Base 10 logarithm (log₁₀(x))

### NkLog10

```cpp
float64 NkLog10(float64 x) noexcept
```



### NkLog2

```cpp
float32 NkLog2(float32 x) noexcept
```

Base 2 logarithm (log₂(x))

### NkLog2

```cpp
float64 NkLog2(float64 x) noexcept
```



### NkPow

```cpp
float32 NkPow(float32 x, float32 y) noexcept
```

Real power (x^y)

### NkPow

```cpp
float64 NkPow(float64 x, float64 y) noexcept
```



### NkPowInt

```cpp
float32 NkPowInt(float32 x, int32 n) noexcept
```

Optimized integer power (x^n)

### NkPowInt

```cpp
float64 NkPowInt(float64 x, int32 n) noexcept
```



### NkSin

```cpp
float32 NkSin(float32 x) noexcept
```

Sine (argument in radians)

### NkSin

```cpp
float64 NkSin(float64 x) noexcept
```



### NkCos

```cpp
float32 NkCos(float32 x) noexcept
```

Cosine (argument in radians)

### NkCos

```cpp
float64 NkCos(float64 x) noexcept
```



### NkTan

```cpp
float32 NkTan(float32 x) noexcept
```

Tangent (argument in radians)

### NkTan

```cpp
float64 NkTan(float64 x) noexcept
```



### NkAtan

```cpp
float32 NkAtan(float32 x) noexcept
```

Arc tangent (result in radians)

### NkAtan

```cpp
float64 NkAtan(float64 x) noexcept
```



### NkAtan2

```cpp
float32 NkAtan2(float32 y, float32 x) noexcept
```

Arc tangent with two arguments (quadrant-aware)

### NkAtan2

```cpp
float64 NkAtan2(float64 y, float64 x) noexcept
```



### NkAsin

```cpp
float32 NkAsin(float32 a) noexcept
```

Arc sine (result in radians)

### NkAsin

```cpp
float64 NkAsin(float64 a) noexcept
```



### NkAcos

```cpp
float32 NkAcos(float32 a) noexcept
```

Arc cosine (result in radians)

### NkAcos

```cpp
float64 NkAcos(float64 a) noexcept
```



### NkSinh

```cpp
float32 NkSinh(float32 x) noexcept
```

Hyperbolic sine

### NkSinh

```cpp
float64 NkSinh(float64 x) noexcept
```



### NkCosh

```cpp
float32 NkCosh(float32 x) noexcept
```

Hyperbolic cosine

### NkCosh

```cpp
float64 NkCosh(float64 x) noexcept
```



### NkTanh

```cpp
float32 NkTanh(float32 x) noexcept
```

Hyperbolic tangent

### NkTanh

```cpp
float64 NkTanh(float64 x) noexcept
```



### NkFmod

```cpp
float32 NkFmod(float32 x, float32 y) noexcept
```

Remainder of a floating-point division (x - y*trunc(x/y))

### NkFmod

```cpp
float64 NkFmod(float64 x, float64 y) noexcept
```



### NkIsFinite

```cpp
nk_bool NkIsFinite(float32 x) noexcept
```

Tests whether a float32 is finite (neither NaN nor Inf)

### NkIsFinite

```cpp
nk_bool NkIsFinite(float64 x) noexcept
```

Tests whether a float64 is finite (neither NaN nor Inf)

### NkFrexp

```cpp
float32 NkFrexp(float32 x, int32 *exp) noexcept
```

Splits a float into a normalized mantissa and an exponent

### NkFrexp

```cpp
float64 NkFrexp(float64 x, int32 *exp) noexcept
```



### NkLdexp

```cpp
float32 NkLdexp(float32 x, int32 exp) noexcept
```

Rebuilds a float from a mantissa and an exponent

### NkLdexp

```cpp
float64 NkLdexp(float64 x, int32 exp) noexcept
```



### NkModf

```cpp
float32 NkModf(float32 x, float32 *iptr) noexcept
```

Splits a float into its integer part and its fractional part

### NkModf

```cpp
float64 NkModf(float64 x, float64 *iptr) noexcept
```



### NkDivI64

```cpp
DivResult64 NkDivI64(int64 numerator, int64 denominator) noexcept
```

64-bit integer division with quotient and remainder

### NkDivMod64

```cpp
DivResult64 NkDivMod64(int64 numerator, int64 denominator) noexcept
```

Semantic alias for NkDivI64 (clearer for modulo use)

### NkGcd

```cpp
uint64 NkGcd(uint64 a, uint64 b) noexcept
```

Greatest common divisor (Euclid's algorithm)

### NkLcm

```cpp
uint64 NkLcm(uint64 a, uint64 b) noexcept
```

Least common multiple, computed from the GCD

### NkIsPowerOf2

```cpp
nk_bool NkIsPowerOf2(uint64 x) noexcept
```

Tests whether an integer is an exact power of 2

### NkNextPowerOf2

```cpp
uint64 NkNextPowerOf2(uint64 x) noexcept
```

Rounds up to the next power of 2 (or the same value if it already is one)

### NkClz

```cpp
uint32 NkClz(uint32 x) noexcept
```

Counts the leading zeros (Count Leading Zeros) for uint32

### NkClz

```cpp
uint32 NkClz(uint64 x) noexcept
```



### NkCtz

```cpp
uint32 NkCtz(uint32 x) noexcept
```

Counts the trailing zeros (Count Trailing Zeros) for uint32

### NkCtz

```cpp
uint32 NkCtz(uint64 x) noexcept
```



### NkPopcount

```cpp
uint32 NkPopcount(uint32 x) noexcept
```

Counts the bits set to 1 (Population Count) for uint32

### NkPopcount

```cpp
uint32 NkPopcount(uint64 x) noexcept
```



### NkLerp

```cpp
template <typename T> T NkLerp(T a, T b, float32 t) noexcept
```

Linear interpolation between two values

### NkMix

```cpp
template <typename T> T NkMix(T a, T b, float32 t) noexcept
```

Semantic alias for NkLerp (graphics wording)

### NkSmoothstep

```cpp
float32 NkSmoothstep(float32 t) noexcept
```

Cubic Hermite interpolation (smoothstep)

### NkSmoothstep

```cpp
float64 NkSmoothstep(float64 t) noexcept
```



### NkSmootherstep

```cpp
float32 NkSmootherstep(float32 t) noexcept
```

Quintic interpolation (smootherstep)

### NkSmootherstep

```cpp
float64 NkSmootherstep(float64 t) noexcept
```



### NkILogb

```cpp
int32 NkILogb(float32 x) noexcept
```

Extracts the integer exponent (log2 of the magnitude)

### NkCopysign

```cpp
float32 NkCopysign(float32 number, float32 sign) noexcept
```

Copies the sign bit of one float onto another (bitwise)

## Aliases

### DivResult64

```cpp
using DivResult64 = Ldiv
```

Alias for clarity: DivResult64 = Ldiv

## Variables

### kPiF

```cpp
constexpr float32 kPiF = 3.14159265358979323846f
```

π (Pi) in float32 precision

### kPi

```cpp
constexpr float64 kPi = 3.14159265358979323846
```

π (Pi) in float64 precision

### kHalfPiF

```cpp
constexpr float32 kHalfPiF = 1.57079632679489661923f
```

π/2 in float32 precision

### kHalfPi

```cpp
constexpr float64 kHalfPi = 1.57079632679489661923
```

π/2 in float64 precision

### kQuarterPiF

```cpp
constexpr float32 kQuarterPiF = 0.78539816339744830961f
```

π/4 in float32 precision

### kQuarterPi

```cpp
constexpr float64 kQuarterPi = 0.78539816339744830961
```

π/4 in float64 precision

### kTauF

```cpp
constexpr float32 kTauF = 6.28318530717958647692f
```

2π (Tau) in float32 precision

### kTau

```cpp
constexpr float64 kTau = 6.28318530717958647692
```

2π (Tau) in float64 precision

### kInvPiF

```cpp
constexpr float32 kInvPiF = 0.31830988618379067154f
```

1/π in float32 precision

### kInvPi

```cpp
constexpr float64 kInvPi = 0.31830988618379067154
```

1/π in float64 precision

### kEpsilonF

```cpp
constexpr float32 kEpsilonF = 1.0e-6f
```

Machine epsilon for float32 (smallest value > 1.0)

### kEpsilonD

```cpp
constexpr float64 kEpsilonD = 1.0e-15
```

Machine epsilon for float64 (smallest value > 1.0)

### kCompareAbsEpsilonF

```cpp
constexpr float32 kCompareAbsEpsilonF = 1.0e-6f
```

Absolute epsilon for float32 comparisons

### kCompareAbsEpsilonD

```cpp
constexpr float64 kCompareAbsEpsilonD = 1.0e-12
```

Absolute epsilon for float64 comparisons

### kCompareRelEpsilonF

```cpp
constexpr float32 kCompareRelEpsilonF = 1.0e-5f
```

Relative epsilon for float32 comparisons

### kCompareRelEpsilonD

```cpp
constexpr float64 kCompareRelEpsilonD = 1.0e-12
```

Relative epsilon for float64 comparisons

### kEF

```cpp
constexpr float32 kEF = 2.71828182845904523536f
```

Euler's number (e) in float32 precision

### kE

```cpp
constexpr float64 kE = 2.71828182845904523536
```

Euler's number (e) in float64 precision

### kLn2F

```cpp
constexpr float32 kLn2F = 0.69314718055994530942f
```

ln(2) in float32 precision

### kLn2

```cpp
constexpr float64 kLn2 = 0.69314718055994530942
```

ln(2) in float64 precision

### kLn10F

```cpp
constexpr float32 kLn10F = 2.30258509299404568402f
```

ln(10) in float32 precision

### kLn10

```cpp
constexpr float64 kLn10 = 2.30258509299404568402
```

ln(10) in float64 precision

### kSqrt2F

```cpp
constexpr float32 kSqrt2F = 1.41421356237309504880f
```

√2 in float32 precision

### kSqrt2

```cpp
constexpr float64 kSqrt2 = 1.41421356237309504880
```

√2 in float64 precision

### kSqrt3F

```cpp
constexpr float32 kSqrt3F = 1.73205080756887729353f
```

√3 in float32 precision

### kSqrt3

```cpp
constexpr float64 kSqrt3 = 1.73205080756887729353
```

√3 in float64 precision

### kGravity

```cpp
constexpr float64 kGravity = 9.80665
```

Standard gravitational acceleration (m/s²)

### kLightSpeed

```cpp
constexpr float64 kLightSpeed = 299792458.0
```

Speed of light in a vacuum (m/s)

### kGravConstant

```cpp
constexpr float64 kGravConstant = 6.67430e-11
```

Gravitational constant (m³⋅kg⁻¹⋅s⁻²)

### kPlanck

```cpp
constexpr float64 kPlanck = 6.62607015e-34
```

Planck constant (J⋅s)

### kBoltzmann

```cpp
constexpr float64 kBoltzmann = 1.380649e-23
```

Boltzmann constant (J/K)

### kAvogadro

```cpp
constexpr float64 kAvogadro = 6.02214076e23
```

Avogadro number (mol⁻¹)

### kGasConstant

```cpp
constexpr float64 kGasConstant = 8.314462618
```

Ideal gas constant (J⋅mol⁻¹⋅K⁻¹)

### NK_PI_F

```cpp
constexpr float32 NK_PI_F = constants::kPiF
```



### NK_PI_D

```cpp
constexpr float64 NK_PI_D = constants::kPi
```



### NK_PI_2_F

```cpp
constexpr float32 NK_PI_2_F = constants::kHalfPiF
```



### NK_PI_2_D

```cpp
constexpr float64 NK_PI_2_D = constants::kHalfPi
```



### NK_PI_4_F

```cpp
constexpr float32 NK_PI_4_F = constants::kQuarterPiF
```



### NK_PI_4_D

```cpp
constexpr float64 NK_PI_4_D = constants::kQuarterPi
```



### NK_2PI_F

```cpp
constexpr float32 NK_2PI_F = constants::kTauF
```



### NK_2PI_D

```cpp
constexpr float64 NK_2PI_D = constants::kTau
```



### NK_INV_PI_F

```cpp
constexpr float32 NK_INV_PI_F = constants::kInvPiF
```



### NK_INV_PI_D

```cpp
constexpr float64 NK_INV_PI_D = constants::kInvPi
```



### NK_E_F

```cpp
constexpr float32 NK_E_F = constants::kEF
```



### NK_E_D

```cpp
constexpr float64 NK_E_D = constants::kE
```



### NK_LN2_F

```cpp
constexpr float32 NK_LN2_F = constants::kLn2F
```



### NK_LN2_D

```cpp
constexpr float64 NK_LN2_D = constants::kLn2
```



### NK_LN10_F

```cpp
constexpr float32 NK_LN10_F = constants::kLn10F
```



### NK_LN10_D

```cpp
constexpr float64 NK_LN10_D = constants::kLn10
```



### NK_COMPARE_ABS_EPSILON_F

```cpp
constexpr float32 NK_COMPARE_ABS_EPSILON_F = constants::kCompareAbsEpsilonF
```



### NK_COMPARE_ABS_EPSILON_D

```cpp
constexpr float64 NK_COMPARE_ABS_EPSILON_D = constants::kCompareAbsEpsilonD
```



### NK_COMPARE_REL_EPSILON_F

```cpp
constexpr float32 NK_COMPARE_REL_EPSILON_F = constants::kCompareRelEpsilonF
```



### NK_COMPARE_REL_EPSILON_D

```cpp
constexpr float64 NK_COMPARE_REL_EPSILON_D = constants::kCompareRelEpsilonD
```



### PI_F

```cpp
constexpr float32 PI_F = constants::kPiF
```



### PI

```cpp
constexpr float64 PI = constants::kPi
```



### NK_C

```cpp
constexpr float64 NK_C = constants::kLightSpeed
```



### NK_G

```cpp
constexpr float64 NK_G = constants::kGravConstant
```



### NK_H

```cpp
constexpr float64 NK_H = constants::kPlanck
```



### NK_K_B

```cpp
constexpr float64 NK_K_B = constants::kBoltzmann
```



### NK_NA

```cpp
constexpr float64 NK_NA = constants::kAvogadro
```



### NK_R

```cpp
constexpr float64 NK_R = constants::kGasConstant
```



### NK_G_ACCEL

```cpp
constexpr float64 NK_G_ACCEL = constants::kGravity
```



### DEG_TO_RAD_F

```cpp
constexpr float32 DEG_TO_RAD_F = constants::kPiF / 180.0f
```

Conversion factor from degrees to radians (float32)

### DEG_TO_RAD

```cpp
constexpr float64 DEG_TO_RAD = constants::kPi / 180.0
```

Conversion factor from degrees to radians (float64)

### RAD_TO_DEG_F

```cpp
constexpr float32 RAD_TO_DEG_F = 180.0f / constants::kPiF
```

Conversion factor from radians to degrees (float32)

### RAD_TO_DEG

```cpp
constexpr float64 RAD_TO_DEG = 180.0 / constants::kPi
```

Conversion factor from radians to degrees (float64)

### NkPi

```cpp
constexpr float64 NkPi = constants::kPi
```



### NkPis2

```cpp
constexpr float64 NkPis2 = constants::kHalfPi
```



### NkPi2

```cpp
constexpr float64 NkPi2 = constants::kTau
```



### NkSqrt2

```cpp
constexpr float64 NkSqrt2 = constants::kSqrt2
```



### NkSqrt3

```cpp
constexpr float64 NkSqrt3 = constants::kSqrt3
```



### NkDEG2RAD

```cpp
constexpr float64 NkDEG2RAD = constants::kPi / 180.0
```



### NkRAD2DEG

```cpp
constexpr float64 NkRAD2DEG = 180.0 / constants::kPi
```



### NkPuissanceApprox

```cpp
constexpr float64 NkPuissanceApprox = 8192.0
```



### NkEpsilon

```cpp
constexpr float64 NkEpsilon = constants::kCompareAbsEpsilonD
```



### NkVectorEpsilon

```cpp
constexpr float64 NkVectorEpsilon = constants::kCompareAbsEpsilonD
```



### NkMatrixEpsilon

```cpp
constexpr float64 NkMatrixEpsilon = constants::kCompareAbsEpsilonD
```



### NkQuatEpsilon

```cpp
constexpr float64 NkQuatEpsilon = constants::kCompareAbsEpsilonD
```



## Macros

### NK_FORCE_INLINE

```cpp
#define NK_FORCE_INLINE
```

Macro that forces the inlining of math functions

