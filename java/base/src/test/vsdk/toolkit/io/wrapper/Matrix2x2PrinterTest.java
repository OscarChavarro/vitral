package vsdk.toolkit.io.wrapper;

import java.io.ByteArrayOutputStream;
import java.io.PrintStream;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix2x2;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/io/wrapper/Matrix2x2PrinterTest.cpp`;
each test method has the name of its cpp test. It tests the printing of
vectors too. The numbers are written with a dot, whatever the locale.
*/
class Matrix2x2PrinterTest
{
    @Test
    void NullStreamIsIgnored()
    {
        // Action / Assert
        Matrix2x2Printer.print(new Matrix2x2(), null);
    }

    @Test
    void given_matrix_when_printing_then_writesARowAndItsTranslationByLine()
    {
        // 1. Arrange
        Matrix2x2 matrix = new Matrix2x2(1, -2, 0.5, 4, 10, -0.25);
        ByteArrayOutputStream text = new ByteArrayOutputStream();

        // Action
        Matrix2x2Printer.print(matrix, new PrintStream(text, true, StandardCharsets.UTF_8));

        // Assert
        assertThat(text.toString(StandardCharsets.UTF_8)).isEqualTo(
            "\t1.000000 -2.000000    10.000000\n" +
            "\t0.500000 4.000000    -0.250000\n");
    }

    @Test
    void given_vector_when_printing_then_writesItsCoordinates()
    {
        // 1. Arrange
        ByteArrayOutputStream text = new ByteArrayOutputStream();
        PrintStream stream = new PrintStream(text, true, StandardCharsets.UTF_8);

        // Action
        Vector3DPrinter.print(new Vector3Dd(1, 2.5, -0.125), stream);
        Vector3DPrinter.print(new Vector3Dd(1, 2, 3), null);

        // Assert
        assertThat(text.toString(StandardCharsets.UTF_8)).isEqualTo(
            "1.0 2.5 -0.125");
    }
}
