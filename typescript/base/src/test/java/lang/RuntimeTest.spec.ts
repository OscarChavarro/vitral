import { describe, expect, it } from "vitest";
import { Runtime } from "java/lang/Runtime.js";

describe("RuntimeTest", () => {
    it("ThereIsAProcessorAndOneRuntime", () => {
        expect(Runtime.getRuntime().availableProcessors()).toBeGreaterThanOrEqual(1);
        expect(Runtime.getRuntime()).toBe(Runtime.getRuntime());
    });
});
