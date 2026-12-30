import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { MouseEvent } from "vsdk/toolkit/gui/MouseEvent.js";
import { PercentageWheelWidget } from "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.js";
import { PercentageWheelWidgetController } from "vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetController.js";
import { VisualDoubleVariable } from "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.js";
import { VisualVariableSet } from "vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.js";

/**
Translation of
`java/base/src/test/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetControllerTest.java`.
The selection of the sectors of a percentage wheel with the mouse. The
camera is at (0, -10, 10) looking at the origin, so the central pixel of its
320x320 viewport (160, 159) sees the origin; the wheel is moved so that the
origin is at 45, 135, 225 or 315 degrees around its position.

TypeScript port note: the helper `wheel(int)` of Java is `wheelWithSectors`,
since the tests name their widget `wheel`.
*/

function camera(): Camera {
    const camera = new Camera();
    camera.setPosition(new Vector3Dd(0, -10, 10));
    camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 0));
    camera.updateVectors();
    return camera;
}

function centralPixel(): MouseEvent {
    const event = new MouseEvent();
    event.setX(160);
    event.setY(159);
    return event;
}

function wheelWithSectors(sectors: number): PercentageWheelWidget {
    const dataset = new VisualVariableSet();
    for (let i = 0; i < sectors; i++) {
        dataset.getDoubles().add(new VisualDoubleVariable());
    }
    return new PercentageWheelWidget(dataset);
}

describe("PercentageWheelWidgetControllerTest", () => {
    it("given_fourSectors_when_pressingOverEachOne_then_selectsItCounterclockwiseFromX", () => {
        // 1. Arrange
        const wheel = wheelWithSectors(4);
        const controller = new PercentageWheelWidgetController(wheel);
        const positions = [
            new Vector3Dd(-0.3, -0.3, 0),
            new Vector3Dd(0.3, -0.3, 0),
            new Vector3Dd(0.3, 0.3, 0),
            new Vector3Dd(-0.3, 0.3, 0),
        ];

        for (let i = 0; i < positions.length; i++) {
            // 1. Arrange
            wheel.setPosition(positions[i]!);

            // Action
            const pressed = controller.processMousePressedEvent(centralPixel(), camera());

            // Assert
            expect(pressed).toBe(true);
            expect(wheel.getSelectedSector()).toBe(i);
        }
        expect(wheel.getHighligtedSector()).toBe(-1);
        expect(controller.getControlledWidget()).toBe(wheel);
    });

    it("given_wheel_when_movingOverASector_then_highlightsIt", () => {
        // 1. Arrange
        const wheel = wheelWithSectors(4);
        const controller = new PercentageWheelWidgetController(wheel);
        wheel.setPosition(new Vector3Dd(0.3, -0.3, 0));

        // Action
        const moved = controller.processMouseMovedEvent(centralPixel(), camera());

        // Assert
        expect(moved).toBe(true);
        expect(wheel.getHighligtedSector()).toBe(1);
        expect(wheel.getSelectedSector()).toBe(-1);
    });

    it("given_pointOutsideTheRing_when_pressing_then_nothingIsSelected", () => {
        // 1. Arrange
        const wheel = wheelWithSectors(4);
        const controller = new PercentageWheelWidgetController(wheel);

        // Action
        // The origin at the center of the wheel, inside its label
        const atTheCenter = controller.processMousePressedEvent(centralPixel(), camera());
        // The origin at 0.42 units, beyond the border of a wheel scaled to 0.4
        wheel.setPosition(new Vector3Dd(-0.3, -0.3, 0));
        wheel.setScale(0.4);
        const beyondTheBorder = controller.processMouseMovedEvent(centralPixel(), camera());

        // Assert
        expect(atTheCenter).toBe(false);
        expect(beyondTheBorder).toBe(false);
        expect(wheel.getSelectedSector()).toBe(-1);
        expect(wheel.getHighligtedSector()).toBe(-1);
    });

    it("given_wheelWithoutSectors_when_pressing_then_nothingIsSelected", () => {
        // 1. Arrange
        const wheel = wheelWithSectors(0);
        const controller = new PercentageWheelWidgetController(wheel);
        wheel.setPosition(new Vector3Dd(-0.3, -0.3, 0));

        // Action
        const pressed = controller.processMousePressedEvent(centralPixel(), camera());

        // Assert
        expect(pressed).toBe(false);
        expect(wheel.getSelectedSector()).toBe(-1);
    });

    it("given_cameraLookingAwayFromThePlane_when_pressing_then_nothingIsSelected", () => {
        // 1. Arrange
        const wheel = wheelWithSectors(4);
        const controller = new PercentageWheelWidgetController(wheel);
        const c = new Camera();
        c.setPosition(new Vector3Dd(0, -10, 10));
        c.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0, 0, 20));
        c.updateVectors();

        // Action
        const pressed = controller.processMousePressedEvent(centralPixel(), c);

        // Assert
        expect(pressed).toBe(false);
    });

    it("given_wheel_when_releasingOrClicking_then_nothingHappens", () => {
        // 1. Arrange
        const controller = new PercentageWheelWidgetController(wheelWithSectors(4));

        // Action
        const released = controller.processMouseReleasedEvent(centralPixel());
        const clicked = controller.processMouseClickedEvent(centralPixel());

        // Assert
        expect(released).toBe(false);
        expect(clicked).toBe(false);
    });
});
