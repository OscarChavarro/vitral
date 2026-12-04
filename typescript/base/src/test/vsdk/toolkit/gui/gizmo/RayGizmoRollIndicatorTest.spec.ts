import { describe, expect, it } from "vitest";
import { RayGizmo } from "vsdk/toolkit/gui/gizmo/RayGizmo.js";

describe("RayGizmoRollIndicatorTest", () => {
    it("rollIndicator_isDisabledByDefault", () => {
        // Action
        const isRollIndicatorEnabled = new RayGizmo(null, 0).isRollIndicatorEnabled();

        // Assert
        expect(isRollIndicatorEnabled).toBe(false);
    });
});
