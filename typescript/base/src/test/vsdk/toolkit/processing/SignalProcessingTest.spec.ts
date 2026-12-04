import { describe, expect, it } from "vitest";
import { SignalProcessing } from "vsdk/toolkit/processing/SignalProcessing.js";

describe("SignalProcessingTest", () => {
    it("transforms an empty signal", () => {
        // Action
        const transform = SignalProcessing.fft([]);

        // Assert
        expect(transform).toEqual([]);
    });
});
