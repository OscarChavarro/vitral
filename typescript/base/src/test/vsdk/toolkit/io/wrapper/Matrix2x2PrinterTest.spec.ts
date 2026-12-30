import { describe, expect, it } from "vitest";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { PrintStream } from "java/io/PrintStream.js";
import { Matrix2x2 } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix2x2.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Matrix2x2Printer } from "vsdk/toolkit/io/wrapper/Matrix2x2Printer.js";
import { Vector3DPrinter } from "vsdk/toolkit/io/wrapper/Vector3DPrinter.js";

// It tests the printing of vectors too. The numbers are written with a dot,
// whatever the locale.

function textOf(bytes: ByteArrayOutputStream): string {
    return new TextDecoder("utf-8").decode(bytes.toByteArray());
}

describe("Matrix2x2PrinterTest", () => {
    it("null stream is ignored", () => {
        // Action / Assert
        // The call must not throw
        Matrix2x2Printer.print(new Matrix2x2(), null);
    });

    it("given_matrix_when_printing_then_writesARowAndItsTranslationByLine", () => {
        // 1. Arrange
        const matrix = new Matrix2x2(1, -2, 0.5, 4, 10, -0.25);
        const text = new ByteArrayOutputStream();

        // Action
        Matrix2x2Printer.print(matrix, new PrintStream(text, true));

        // Assert
        expect(textOf(text)).toBe("\t1.000000 -2.000000    10.000000\n" + "\t0.500000 4.000000    -0.250000\n");
    });

    it("given_vector_when_printing_then_writesItsCoordinates", () => {
        // 1. Arrange
        const text = new ByteArrayOutputStream();
        const stream = new PrintStream(text, true);

        // Action
        Vector3DPrinter.print(new Vector3Dd(1, 2.5, -0.125), stream);
        Vector3DPrinter.print(new Vector3Dd(1, 2, 3), null);

        // Assert
        expect(textOf(text)).toBe("1.0 2.5 -0.125");
    });
});
