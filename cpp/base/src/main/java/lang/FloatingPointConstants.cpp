#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/Math.h"

// The floating point constants of the classes have their value in the class, and are
// defined here, so that a program can also take a reference to them
constexpr double java::Math::E;
constexpr double java::Math::PI;
constexpr float java::Float::MIN_VALUE;
constexpr float java::Float::MAX_VALUE;
constexpr double java::Double::MIN_VALUE;
constexpr double java::Double::MAX_VALUE;
constexpr double java::Double::MIN_NORMAL;
constexpr double java::Double::POSITIVE_INFINITY;
constexpr double java::Double::NEGATIVE_INFINITY;
constexpr double java::Double::NaN;
