import { describe, expect, it } from "vitest";
import { Quaterniond } from "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { TangibleInterfaceEvent } from "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.js";

/** Translation of `java/base/src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEventTest.java`. */
describe("TangibleInterfaceEventTest", () => {
    it("given_pose_when_buildingAnEvent_then_keepsItsMarkerGroupAndPose", () => {
        // 1. Arrange
        const position = new Vector3Dd(1, 2, 3);
        const rotation = new Quaterniond(new Vector3Dd(0, 1, 0), 1);

        // Action
        const event = new TangibleInterfaceEvent("rayCube", position, rotation);

        // Assert
        expect(event.getId()).toBe("rayCube");
        expect(event.getPosition()).toBe(position);
        expect(event.getRotation()).toBe(rotation);
        expect(event.toString()).toBe(
            "TangibleInterfaceEvent{id=rayCube, position=" +
                position.toString() +
                ", rotation=" +
                rotation.toString() +
                "}",
        );
    });
});
