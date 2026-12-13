# nkentseu::math::NkAngleT

Template class to handle angles with a configurable precision

`#include "NKMath/NkAngle.h"`


## Method descriptions

### NkAngleT

```cpp
constexpr NkAngleT() noexcept
```

Default constructor: zero angle (0°)

### NkAngleT

```cpp
explicit constexpr NkAngleT(Precision degrees) noexcept
```

Constructor from a value in degrees, with automatic wrapping

### NkAngleT

```cpp
NkAngleT(const NkAngleT &) noexcept = default
```

Default copy constructor

### NkAngleT

```cpp
NkAngleT(NkAngleT &&) noexcept = default
```

Default move constructor

### operator=

```cpp
NkAngleT &operator=(const NkAngleT &) noexcept = default
```

Default copy assignment operator

### operator=

```cpp
NkAngleT &operator=(NkAngleT &&) noexcept = default
```

Default move assignment operator

### ~NkAngleT

```cpp
~NkAngleT() noexcept = default
```

Default destructor

### FromRad

```cpp
static NkAngleT FromRad(Precision radians) noexcept
```

Creates a NkAngleT from a value in radians

### FromRadian

```cpp
static NkAngleT FromRadian(Precision radians) noexcept
```

Legacy alias for FromRad (compatibility with old code)

### FromDeg

```cpp
static NkAngleT FromDeg(Precision degrees) noexcept
```

Creates a NkAngleT from a value in DEGREES (the counterpart of FromRad)

### Deg

```cpp
Precision Deg() const noexcept
```

Returns the value of the angle in degrees

### Rad

```cpp
Precision Rad() const noexcept
```

Returns the value of the angle in radians (computed on demand)

### Deg

```cpp
void Deg(Precision d) noexcept
```

Sets the value of the angle in degrees, with automatic wrapping

### Rad

```cpp
void Rad(Precision r) noexcept
```

Sets the value of the angle in radians, with automatic wrapping

### operator type-parameter-0-0

```cpp
explicit operator Precision() const noexcept
```

Implicit conversion to Precision (value in degrees)

### operator-

```cpp
NkAngleT operator-() const noexcept
```

Unary negation: returns the opposite angle

### operator+

```cpp
NkAngleT operator+(const NkAngleT &o) const noexcept
```



### operator-

```cpp
NkAngleT operator-(const NkAngleT &o) const noexcept
```



### operator*

```cpp
NkAngleT operator*(const NkAngleT &o) const noexcept
```



### operator/

```cpp
NkAngleT operator/(const NkAngleT &o) const noexcept
```



### operator+=

```cpp
NkAngleT &operator+=(const NkAngleT &o) noexcept
```



### operator-=

```cpp
NkAngleT &operator-=(const NkAngleT &o) noexcept
```



### operator*=

```cpp
NkAngleT &operator*=(const NkAngleT &o) noexcept
```



### operator/=

```cpp
NkAngleT &operator/=(const NkAngleT &o) noexcept
```



### operator+

```cpp
NkAngleT operator+(Precision d) const noexcept
```



### operator-

```cpp
NkAngleT operator-(Precision d) const noexcept
```



### operator*

```cpp
NkAngleT operator*(Precision s) const noexcept
```



### operator/

```cpp
NkAngleT operator/(Precision s) const noexcept
```



### operator+=

```cpp
NkAngleT &operator+=(Precision d) noexcept
```



### operator-=

```cpp
NkAngleT &operator-=(Precision d) noexcept
```



### operator*=

```cpp
NkAngleT &operator*=(Precision s) noexcept
```



### operator/=

```cpp
NkAngleT &operator/=(Precision s) noexcept
```



### operator++

```cpp
NkAngleT &operator++() noexcept
```



### operator--

```cpp
NkAngleT &operator--() noexcept
```



### operator++

```cpp
NkAngleT operator++(int) noexcept
```



### operator--

```cpp
NkAngleT operator--(int) noexcept
```



### ToString

```cpp
NkString ToString() const
```



### Save

```cpp
usize Save(void *buffer, usize bufferSize) const noexcept
```

Writes the angle into a binary buffer

### Load

```cpp
bool Load(const void *buffer, usize bufferSize) noexcept
```

Reads an angle from a binary buffer

### SerializedSize

```cpp
static constexpr usize SerializedSize() noexcept
```

Returns the size required for the binary serialization

## Constant descriptions

### kEpsilon

```cpp
static constexpr Precision kEpsilon = sizeof(Precision) == sizeof(float32) ? constants::kCompareAbsEpsilonF : constants::kCompareAbsEpsilonD
```

Comparison epsilon suited to the precision

### kDegToRad

```cpp
static constexpr Precision kDegToRad = sizeof(Precision) == sizeof(float32) ? static_cast<Precision>(constants::kPiF / 180.0f) : static_cast<Precision>(constants::kPi / 180.0)
```

Conversion factor from degrees to radians for this precision

### kRadToDeg

```cpp
static constexpr Precision kRadToDeg = sizeof(Precision) == sizeof(float32) ? static_cast<Precision>(180.0f / constants::kPiF) : static_cast<Precision>(180.0 / constants::kPi)
```

Conversion factor from radians to degrees for this precision

## Member type descriptions

### PrecisionType

```cpp
using PrecisionType = Precision
```

Precision type used by this instance
