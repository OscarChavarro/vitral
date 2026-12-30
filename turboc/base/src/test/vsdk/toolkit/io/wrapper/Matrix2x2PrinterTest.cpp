#include <stddef.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/PrintStream.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix2x2.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/wrapper/Matrix2x2Printer.h"
#include "vsdk/toolkit/io/wrapper/Vector3DPrinter.h"

// It tests the printing of vectors too. The numbers are written with a dot,
// whatever the locale.

static BOOLEAN
hasText(const ByteArrayOutputStream &bytes, const char *expected)
{
    const int length = (int)strlen(expected);
    return (bytes.size() == length &&
        memcmp(bytes.toByteArray(), expected, length) == 0) ? TRUE : FALSE;
}

TEST(Matrix2x2PrinterTest, NullStreamIsIgnored)
{
    // Action
    // The call must not fail
    Matrix2x2Printer::print(Matrix2x2(), NULL);
}

TEST(Matrix2x2PrinterTest, given_matrix_when_printing_then_writesARowAndItsTranslationByLine)
{
    // 1. Arrange
    const Matrix2x2 matrix(1, -2, 0.5, 4, 10, -0.25);
    ByteArrayOutputStream text;
    PrintStream stream(&text, TRUE);

    // Action
    Matrix2x2Printer::print(matrix, &stream);

    // Assert
    EXPECT_TRUE(hasText(text, "\t1.000000 -2.000000    10.000000\n"
                              "\t0.500000 4.000000    -0.250000\n"));
}

TEST(Matrix2x2PrinterTest, given_vector_when_printing_then_writesItsCoordinates)
{
    // 1. Arrange
    ByteArrayOutputStream text;
    PrintStream stream(&text, TRUE);

    // Action
    Vector3DPrinter::print(Vector3Dd(1, 2.5, -0.125), &stream);
    Vector3DPrinter::print(Vector3Dd(1, 2, 3), NULL);
    stream.flush();

    // Assert
    EXPECT_TRUE(hasText(text, "1.0 2.5 -0.125"));
}

VITRAL_TEST_MAIN()
