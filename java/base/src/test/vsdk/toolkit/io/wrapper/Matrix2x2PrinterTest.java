package vsdk.toolkit.io.wrapper;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.linealAlgebra.Matrix2x2;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/io/wrapper/Matrix2x2PrinterTest.cpp`;
each test method has the name of its cpp test.
*/
class Matrix2x2PrinterTest
{
    @Test
    void NullStreamIsIgnored()
    {
        // Action / Assert
        Matrix2x2Printer.print(new Matrix2x2(), null);
    }
}
