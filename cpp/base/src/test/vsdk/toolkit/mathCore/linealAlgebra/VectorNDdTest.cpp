#include <memory>
#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/VectorNDd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/exceptions/MatrixExceptions.h"

TEST(VectorNDdTest, given_sizeOrValues_when_constructing_then_componentsAreZeroOrACopy) {
    // 1. Arrange
    double values[] = {1.0, -2.0, 3.0, 4.0, 5.0};

    // Action
    const VectorNDd zero(5);
    const VectorNDd vector(5, values);
    values[1] = 100.0;

    // Assert
    EXPECT_EQ(zero.getNumComponents(), 5);
    EXPECT_EQ(zero.length(), 0.0);
    EXPECT_EQ(vector.getNumComponents(), 5);
    EXPECT_EQ(vector.getVal(0), 1.0);
    EXPECT_EQ(vector.getVal(1), -2.0);
    EXPECT_EQ(vector.getVal(4), 5.0);
}

TEST(VectorNDdTest, given_vector_when_withVal_then_theOriginalDoesNotChange) {
    // 1. Arrange
    const VectorNDd vector(3);

    // Action
    const VectorNDd changed = vector.withVal(2, 7.0);

    // Assert
    EXPECT_EQ(changed.getVal(2), 7.0);
    EXPECT_EQ(vector.getVal(2), 0.0);
}

TEST(VectorNDdTest, given_vectors_when_operating_then_componentsMatch) {
    // 1. Arrange
    const double valuesA[] = {1.0, 2.0, 3.0, 4.0, 5.0};
    const double valuesB[] = {2.0, 0.0, -1.0, 0.5, 1.0};
    const double sum[] = {3.0, 2.0, 2.0, 4.5, 6.0};
    const double difference[] = {-1.0, 2.0, 4.0, 3.5, 4.0};
    const double scaled[] = {2.0, 4.0, 6.0, 8.0, 10.0};
    const VectorNDd a(5, valuesA);
    const VectorNDd b(5, valuesB);

    // Action / Assert
    EXPECT_TRUE(a.add(b) == VectorNDd(5, sum));
    EXPECT_TRUE(a.subtract(b) == VectorNDd(5, difference));
    EXPECT_TRUE(a.multiply(2.0) == VectorNDd(5, scaled));
    EXPECT_EQ(a.dotProduct(b), 6.0);
    EXPECT_EQ(a.lengthSquared(), 55.0);
}

TEST(VectorNDdTest, given_vectors_when_normalized_then_lengthIsOneExceptForTheZeroVector) {
    // 1. Arrange
    const double values[] = {1.0, 1.0, 1.0, 1.0};
    const double expected[] = {0.5, 0.5, 0.5, 0.5};
    const VectorNDd vector(4, values);
    const VectorNDd zero(4);

    // Action
    const VectorNDd unitVector = vector.normalized();

    // Assert
    EXPECT_EQ(vector.length(), 2.0);
    EXPECT_TRUE(unitVector.epsilonEquals(VectorNDd(4, expected), 1.0e-12));
    EXPECT_TRUE(zero.normalized() == zero);
}

TEST(VectorNDdTest, given_invalidOperations_when_executing_then_throwsTypedExceptions) {
    // 1. Arrange
    const VectorNDd a(3);
    const VectorNDd b(4);

    // Action / Assert
    EXPECT_THROW(VectorNDd(0), MatrixDimensionMismatchException);
    EXPECT_THROW(VectorNDd(-1), MatrixDimensionMismatchException);
    EXPECT_THROW(a.getVal(-1), MatrixIndexOutOfBoundsException);
    EXPECT_THROW(a.getVal(3), MatrixIndexOutOfBoundsException);
    EXPECT_THROW(a.withVal(3, 1.0), MatrixIndexOutOfBoundsException);
    EXPECT_THROW(a.add(b), MatrixDimensionMismatchException);
    EXPECT_THROW(a.subtract(b), MatrixDimensionMismatchException);
    EXPECT_THROW(a.dotProduct(b), MatrixDimensionMismatchException);
    EXPECT_THROW(a.epsilonEquals(a, -1.0), java::IllegalArgumentException);
}

TEST(VectorNDdTest, given_vectors_when_comparing_then_sizeAndToleranceCount) {
    // 1. Arrange
    const double values[] = {1.0, 2.0};
    const VectorNDd a(2, values);
    const VectorNDd close = a.withVal(1, 2.0 + 1.0e-7);
    const VectorNDd copy = VectorNDd::copyOf(a);

    // Action / Assert
    EXPECT_TRUE(a.epsilonEquals(close, 1.0e-6));
    EXPECT_FALSE(a.epsilonEquals(close, 1.0e-9));
    EXPECT_FALSE(a.epsilonEquals(VectorNDd(3), 10.0));
    EXPECT_FALSE(a == close);
    EXPECT_FALSE(a == VectorNDd(3));
    EXPECT_TRUE(copy.equals(a));
    EXPECT_EQ(copy.hashCode(), a.hashCode());
}

TEST(VectorNDdTest, given_vector_when_convertedToString_then_componentsAreListed) {
    // 1. Arrange
    const double values[] = {1.0, 2.0, 3.0, 4.0};
    const VectorNDd vector(4, values);

    // Action
    const std::unique_ptr<java::String> text(vector.toString());
    const std::unique_ptr<java::String> expected(Vector4Dd(1.0, 2.0, 3.0, 4.0).toString());

    // Assert
    EXPECT_TRUE(text->equals(*expected));
}

TEST(VectorNDdTest, given_vector_when_moved_then_itsValuesAreHandedOver) {
    // 1. Arrange
    const double values[] = {1.0, 2.0, 3.0};
    VectorNDd source(3, values);

    // Action
    VectorNDd moved(static_cast<VectorNDd&&>(source));
    VectorNDd target(1);
    target = static_cast<VectorNDd&&>(moved);
    source = target;

    // Assert
    EXPECT_TRUE(target == VectorNDd(3, values));
    EXPECT_TRUE(source == target);
    EXPECT_EQ(moved.getNumComponents(), 0);
}
