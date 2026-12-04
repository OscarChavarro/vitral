import { describe, it } from "vitest";
import { Matrix2x2 } from "vsdk/toolkit/common/linealAlgebra/Matrix2x2.js";
import { Matrix2x2Printer } from "vsdk/toolkit/io/wrapper/Matrix2x2Printer.js";

describe("Matrix2x2PrinterTest", () => {
    it("null stream is ignored", () => {
        // Action / Assert
        // The call must not throw
        Matrix2x2Printer.print(new Matrix2x2(), null);
    });
});
