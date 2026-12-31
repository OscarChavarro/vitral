#include <climits>
#include <cmath>
#include <gtest/gtest.h>

#include "java/io/ObjectStreamConstants.h"
#include "java/io/StreamTokenizer.h"
#include "java/lang/Byte.h"
#include "java/lang/Double.h"
#include "java/lang/Float.h"
#include "java/lang/Integer.h"
#include "java/lang/Long.h"
#include "java/lang/Math.h"
#include "java/lang/Short.h"
#include "java/net/http/WebSocket.h"

using java::Double;
using java::Float;
using java::Math;

static const float FLOAT_NAN = std::nanf("");
static const float FLOAT_INFINITY = HUGE_VALF;

TEST(MathTest, RoundTakesTheMiddleUp) {
    EXPECT_EQ(3, Math::round(2.5));
    EXPECT_EQ(-2, Math::round(-2.5));
    EXPECT_EQ(-3, Math::round(-2.6));
    EXPECT_EQ(0, Math::round(-0.5));
    EXPECT_EQ(0, Math::round(0.49999999999999994));
    EXPECT_EQ(4503599627370497L, Math::round(4503599627370497.0));
}

TEST(MathTest, RoundSaturatesAndGivesZeroForNaN) {
    EXPECT_EQ(0, Math::round(Double::NaN));
    EXPECT_EQ(LONG_MAX, Math::round(1e300));
    EXPECT_EQ(LONG_MIN, Math::round(-1e300));
    EXPECT_EQ(LONG_MAX, Math::round(Double::POSITIVE_INFINITY));
    EXPECT_EQ(LONG_MIN, Math::round(Double::NEGATIVE_INFINITY));
}

TEST(MathTest, MinAndMaxPropagateNaN) {
    EXPECT_TRUE(Double::isNaN(Math::min(Double::NaN, 1.0)));
    EXPECT_TRUE(Double::isNaN(Math::min(1.0, Double::NaN)));
    EXPECT_TRUE(Double::isNaN(Math::max(Double::NaN, 1.0)));
    EXPECT_TRUE(Double::isNaN(Math::max(1.0, Double::NaN)));
    EXPECT_TRUE(std::isnan(Math::min(FLOAT_NAN, 1.0f)));
    EXPECT_TRUE(std::isnan(Math::min(1.0f, FLOAT_NAN)));
    EXPECT_TRUE(std::isnan(Math::max(FLOAT_NAN, 1.0f)));
    EXPECT_TRUE(std::isnan(Math::max(1.0f, FLOAT_NAN)));
}

TEST(MathTest, MinAndMaxOrderTheZeros) {
    EXPECT_TRUE(std::signbit(Math::min(0.0, -0.0)));
    EXPECT_TRUE(std::signbit(Math::min(-0.0, 0.0)));
    EXPECT_FALSE(std::signbit(Math::max(0.0, -0.0)));
    EXPECT_FALSE(std::signbit(Math::max(-0.0, 0.0)));
    EXPECT_TRUE(std::signbit(Math::min(0.0f, -0.0f)));
    EXPECT_TRUE(std::signbit(Math::min(-0.0f, 0.0f)));
    EXPECT_FALSE(std::signbit(Math::max(0.0f, -0.0f)));
    EXPECT_FALSE(std::signbit(Math::max(-0.0f, 0.0f)));
}

TEST(MathTest, MinAndMaxOfEachType) {
    EXPECT_EQ(-1, Math::min(-1, 2));
    EXPECT_EQ(-1, Math::min(2, -1));
    EXPECT_EQ(2, Math::max(-1, 2));
    EXPECT_EQ(2, Math::max(2, -1));
    EXPECT_EQ(-1L, Math::min(-1L, 2L));
    EXPECT_EQ(-1L, Math::min(2L, -1L));
    EXPECT_EQ(2L, Math::max(-1L, 2L));
    EXPECT_EQ(2L, Math::max(2L, -1L));
    EXPECT_EQ(-1.5f, Math::min(-1.5f, 2.0f));
    EXPECT_EQ(-1.5f, Math::min(2.0f, -1.5f));
    EXPECT_EQ(2.0f, Math::max(-1.5f, 2.0f));
    EXPECT_EQ(2.0f, Math::max(2.0f, -1.5f));
    EXPECT_EQ(-1.5, Math::min(-1.5, 2.0));
    EXPECT_EQ(-1.5, Math::min(2.0, -1.5));
    EXPECT_EQ(2.0, Math::max(-1.5, 2.0));
    EXPECT_EQ(2.0, Math::max(2.0, -1.5));
}

TEST(MathTest, AbsOfEachType) {
    EXPECT_EQ(3, Math::abs(-3));
    EXPECT_EQ(3L, Math::abs(-3L));
    EXPECT_EQ(2.5f, Math::abs(-2.5f));
    EXPECT_EQ(2.5f, Math::abs(2.5f));
    EXPECT_EQ(2.5, Math::abs(-2.5));
    EXPECT_FALSE(std::signbit(Math::abs(-0.0)));
    EXPECT_FALSE(std::signbit(Math::abs(-0.0f)));
    EXPECT_TRUE(Double::isNaN(Math::abs(Double::NaN)));
}

TEST(MathTest, GetExponentIsTheUnbiasedField) {
    EXPECT_EQ(0, Math::getExponent(1.5));
    EXPECT_EQ(3, Math::getExponent(-8.0));
    EXPECT_EQ(-1022, Math::getExponent(Double::MIN_NORMAL));
    EXPECT_EQ(-1023, Math::getExponent(Double::MIN_VALUE));
    EXPECT_EQ(-1023, Math::getExponent(0.0));
    EXPECT_EQ(1023, Math::getExponent(Double::MAX_VALUE));
    EXPECT_EQ(1024, Math::getExponent(Double::NEGATIVE_INFINITY));
    EXPECT_EQ(1024, Math::getExponent(Double::NaN));
    EXPECT_EQ(3, Math::getExponent(-8.0f));
    EXPECT_EQ(-127, Math::getExponent(Float::MIN_VALUE));
    EXPECT_EQ(-127, Math::getExponent(0.0f));
    EXPECT_EQ(127, Math::getExponent(Float::MAX_VALUE));
    EXPECT_EQ(128, Math::getExponent(FLOAT_INFINITY));
    EXPECT_EQ(128, Math::getExponent(FLOAT_NAN));
}

TEST(MathTest, PowGivesNaNWhereTheCLibraryGivesOne) {
    EXPECT_TRUE(Double::isNaN(Math::pow(1.0, Double::NaN)));
    EXPECT_TRUE(Double::isNaN(Math::pow(1.0, Double::POSITIVE_INFINITY)));
    EXPECT_TRUE(Double::isNaN(Math::pow(-1.0, Double::NEGATIVE_INFINITY)));
    EXPECT_TRUE(std::isnan(Math::pow(1.0f, FLOAT_NAN)));
    EXPECT_TRUE(std::isnan(Math::pow(1.0f, FLOAT_INFINITY)));
    EXPECT_TRUE(std::isnan(Math::pow(-1.0f, FLOAT_INFINITY)));
}

TEST(MathTest, PowOfOtherValues) {
    EXPECT_EQ(8.0, Math::pow(2.0, 3.0));
    EXPECT_EQ(8.0f, Math::pow(2.0f, 3.0f));
    EXPECT_EQ(1.0, Math::pow(Double::NaN, 0.0));
    EXPECT_EQ(0.0, Math::pow(2.0, Double::NEGATIVE_INFINITY));
    EXPECT_EQ(FLOAT_INFINITY, Math::pow(2.0f, FLOAT_INFINITY));
}

TEST(MathTest, RoundingToIntegers) {
    EXPECT_EQ(-3.0, Math::floor(-2.5));
    EXPECT_EQ(-3.0f, Math::floor(-2.5f));
    EXPECT_EQ(-2.0, Math::ceil(-2.5));
}

TEST(MathTest, ElementaryFunctionsOfDouble) {
    EXPECT_EQ(3.0, Math::sqrt(9.0));
    EXPECT_NEAR(1.0, Math::log(Math::E), 1e-15);
    EXPECT_NEAR(3.0, Math::log10(1000.0), 1e-15);
    EXPECT_NEAR(Math::E, Math::exp(1.0), 1e-15);
    EXPECT_NEAR(0.5, Math::sin(Math::PI / 6.0), 1e-15);
    EXPECT_NEAR(0.5, Math::cos(Math::PI / 3.0), 1e-15);
    EXPECT_NEAR(1.0, Math::tan(Math::PI / 4.0), 1e-15);
    EXPECT_NEAR(Math::PI / 6.0, Math::asin(0.5), 1e-15);
    EXPECT_NEAR(Math::PI / 3.0, Math::acos(0.5), 1e-15);
    EXPECT_NEAR(Math::PI / 4.0, Math::atan(1.0), 1e-15);
    EXPECT_NEAR(3.0 * Math::PI / 4.0, Math::atan2(1.0, -1.0), 1e-15);
}

TEST(MathTest, ElementaryFunctionsOfFloat) {
    const float pi = static_cast<float>(Math::PI);
    EXPECT_EQ(3.0f, Math::sqrt(9.0f));
    EXPECT_NEAR(1.0f, Math::log(static_cast<float>(Math::E)), 1e-6f);
    EXPECT_NEAR(2.7182818f, Math::exp(1.0f), 1e-6f);
    EXPECT_NEAR(0.5f, Math::sin(pi / 6.0f), 1e-6f);
    EXPECT_NEAR(0.5f, Math::cos(pi / 3.0f), 1e-6f);
    EXPECT_NEAR(1.0f, Math::tan(pi / 4.0f), 1e-6f);
    EXPECT_NEAR(pi / 6.0f, Math::asin(0.5f), 1e-6f);
    EXPECT_NEAR(pi / 3.0f, Math::acos(0.5f), 1e-6f);
}

TEST(MathTest, AngleConversions) {
    EXPECT_EQ(Math::PI, Math::toRadians(180.0));
    EXPECT_EQ(180.0, Math::toDegrees(Math::PI));
}

TEST(MathTest, NeighboursAndScales) {
    EXPECT_EQ(Double::MIN_VALUE, Math::nextAfter(0.0, 1.0));
    EXPECT_EQ(5.0, Math::nextAfter(5.0, 5.0));
    EXPECT_EQ(12.0, Math::scalb(1.5, 3));
    EXPECT_EQ(12.0f, Math::scalb(1.5f, 3));
}

/// Takes the constant by reference, that needs its definition.
template <class T>
static T
valueOf(const T &constant) {
    return constant;
}

TEST(MathTest, UlpIsTheDistanceToTheNextMagnitude) {
    EXPECT_EQ(std::ldexp(1.0, -52), Math::ulp(1.0));
    EXPECT_EQ(std::ldexp(1.0, -52), Math::ulp(-1.0));
    EXPECT_EQ(std::ldexp(1.0, -53), Math::ulp(Math::nextAfter(1.0, 0.0)));
    EXPECT_EQ(std::ldexp(1.0, -43), Math::ulp(1000.0));
    EXPECT_EQ(1.0, Math::ulp(4503599627370496.0));
    EXPECT_EQ(std::ldexp(1.0f, -23), Math::ulp(1.0f));
    EXPECT_EQ(std::ldexp(1.0f, -23), Math::ulp(-1.5f));
    EXPECT_EQ(std::ldexp(1.0f, -24), Math::ulp(0.99f));
    EXPECT_EQ(1.0f, Math::ulp(8388608.0f));
}

TEST(MathTest, UlpOfTheExtremes) {
    EXPECT_EQ(Double::MIN_VALUE, Math::ulp(0.0));
    EXPECT_EQ(Double::MIN_VALUE, Math::ulp(-0.0));
    EXPECT_EQ(Double::MIN_VALUE, Math::ulp(Double::MIN_VALUE));
    EXPECT_EQ(Double::MIN_VALUE, Math::ulp(Double::MIN_NORMAL));
    EXPECT_EQ(std::ldexp(1.0, 971), Math::ulp(Double::MAX_VALUE));
    EXPECT_EQ(std::ldexp(1.0, 971), Math::ulp(-Double::MAX_VALUE));
    EXPECT_EQ(Double::POSITIVE_INFINITY, Math::ulp(Double::POSITIVE_INFINITY));
    EXPECT_EQ(Double::POSITIVE_INFINITY, Math::ulp(Double::NEGATIVE_INFINITY));
    EXPECT_TRUE(Double::isNaN(Math::ulp(Double::NaN)));
    EXPECT_EQ(Float::MIN_VALUE, Math::ulp(0.0f));
    EXPECT_EQ(Float::MIN_VALUE, Math::ulp(-Float::MIN_VALUE));
    EXPECT_EQ(std::ldexp(1.0f, 104), Math::ulp(Float::MAX_VALUE));
    EXPECT_EQ(FLOAT_INFINITY, Math::ulp(-FLOAT_INFINITY));
    EXPECT_TRUE(std::isnan(Math::ulp(FLOAT_NAN)));
}

TEST(MathTest, TheConstantsOfTheClassesHaveADefinition) {
    EXPECT_EQ(2.7182818284590452354, valueOf(Math::E));
    EXPECT_EQ(3.14159265358979323846, valueOf(Math::PI));
    EXPECT_TRUE(Double::isNaN(valueOf(Double::NaN)));
    EXPECT_EQ(HUGE_VAL, valueOf(Double::POSITIVE_INFINITY));
    EXPECT_EQ(-HUGE_VAL, valueOf(Double::NEGATIVE_INFINITY));
    EXPECT_LT(valueOf(Double::MIN_VALUE), valueOf(Double::MIN_NORMAL));
    EXPECT_LT(valueOf(Float::MIN_VALUE), valueOf(Float::MAX_VALUE));
    EXPECT_LT(1e308, valueOf(Double::MAX_VALUE));
    EXPECT_EQ(INT_MIN, valueOf(java::Integer::MIN_VALUE));
    EXPECT_EQ(INT_MAX, valueOf(java::Integer::MAX_VALUE));
    EXPECT_EQ(LLONG_MIN, valueOf(java::Long::MIN_VALUE));
    EXPECT_EQ(LLONG_MAX, valueOf(java::Long::MAX_VALUE));
    EXPECT_EQ(SHRT_MIN, valueOf(java::Short::MIN_VALUE));
    EXPECT_EQ(SHRT_MAX, valueOf(java::Short::MAX_VALUE));
    EXPECT_EQ(-128, static_cast<signed char>(valueOf(java::Byte::MIN_VALUE)));
    EXPECT_EQ(127, valueOf(java::Byte::MAX_VALUE));
    EXPECT_EQ(-1, valueOf(java::StreamTokenizer::TT_EOF));
    EXPECT_EQ(0xaced, valueOf(java::ObjectStreamConstants::STREAM_MAGIC));
    EXPECT_EQ(1000, valueOf(java::net::http::WebSocket::NORMAL_CLOSURE));
}
