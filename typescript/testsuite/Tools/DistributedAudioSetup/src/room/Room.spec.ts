import { Ray, Vector3Dd } from "@vitral/base";
import { describe, expect, it } from "vitest";
import { Device } from "./Device";
import { DeviceModels } from "./DeviceModels";
import { MicrophoneSet } from "./MicrophoneSet";
import { Room } from "./Room";

/** A triangle in the plane X = 0 that a horizontal ray at the height of half a meter touches */
const TRIANGLE = {
    positions: Float64Array.of(0, -0.2, 0, 0, 0.2, 0, 0, 0, 1),
    normals: Float64Array.of(1, 0, 0, 1, 0, 0, 1, 0, 0),
};

function modelsWithTriangles(): DeviceModels {
    const models = new DeviceModels();
    for (const kind of ["loudspeaker", "microphone"] as const) {
        models.add({
            kind,
            parts: [{ ...TRIANGLE, finish: { color: [0.5, 0.5, 0.5], shine: 0.1, phongExponent: 10.0 } }],
        });
    }
    return models;
}

function ray(origin: [number, number, number], direction: [number, number, number]): Ray {
    return new Ray(new Vector3Dd(...origin), new Vector3Dd(...direction));
}

describe("Room", () => {
    it("puts devices on the plane Z = 0, under the pointer", () => {
        const point = new Room(new DeviceModels()).floorPointOf(ray([1, 2, 5], [0, 0, -1]))!;
        expect([point.x(), point.y(), point.z()]).toEqual([1, 2, 0]);
        expect(new Room(new DeviceModels()).floorPointOf(ray([0, 0, 5], [0, 0, 1]))).toBeNull();
        expect(new Room(new DeviceModels()).floorPointOf(ray([0, 0, 5], [1, 0, 0]))).toBeNull();
        expect(new Room(new DeviceModels()).floorPointOf(ray([Room.HALF_SIDE + 1, 0, 5], [0, 0, -1]))).toBeNull();
    });

    it("numbers the devices of each kind and selects the new one", () => {
        const room = new Room(new DeviceModels());
        room.addDevice("loudspeaker", new Vector3Dd(1, 0, 0));
        const second = room.addDevice("loudspeaker", new Vector3Dd(2, 0, 0));
        const microphone = room.addDevice("microphone", new Vector3Dd(3, 0, 0));
        expect(room.getDevices().map((device) => device.getName())).toEqual([
            "Loudspeaker 1",
            "Loudspeaker 2",
            "Microphone 1",
        ]);
        expect(room.getSelected()).toBe(microphone);
        room.select(second);
        room.removeDevice(second);
        expect(room.getSelected()).toBeNull();
        expect(room.getDevices()).not.toContain(second);
        expect(room.getDevices()).toContain(microphone);
        expect(room.addDevice("loudspeaker", new Vector3Dd(2, 0, 0)).getName()).toBe("Loudspeaker 3");
    });

    it("picks the nearest device, which looks to the center", () => {
        const room = new Room(modelsWithTriangles());
        const far = room.addDevice("loudspeaker", new Vector3Dd(4, 0, 0));
        const near = room.addDevice("microphone", new Vector3Dd(-2, 0, 0));
        expect(room.pick(ray([-6, 0, 0.5], [1, 0, 0]))).toBe(near);
        expect(room.pick(ray([6, 0, 0.5], [-1, 0, 0]))).toBe(far);
        expect(room.pick(ray([-6, 3, 0.5], [1, 0, 0]))).toBeNull();
    });

    it("gives their models to the devices that were put before them", () => {
        const models = new DeviceModels();
        const room = new Room(models);
        const device = room.addDevice("loudspeaker", new Vector3Dd(4, 0, 0));
        expect(device.getBodies()).toHaveLength(0);
        models.add({
            kind: "loudspeaker",
            parts: [{ ...TRIANGLE, finish: { color: [1, 1, 1], shine: 0.1, phongExponent: 10.0 } }],
        });
        room.refreshModels();
        expect(device.getBodies()).toHaveLength(1);
    });

    it("keeps the selection only while it is in its content", () => {
        const room = new Room(new DeviceModels());
        const source = new Device("virtualSource", "Source 1", new Vector3Dd(), "source-1");
        const ear = new Device("virtualMicrophone", "Left ear", new Vector3Dd(), "microphone-3");
        const head = new MicrophoneSet("Head 1", new Vector3Dd(), true, "set-2");
        head.setMembers([ear]);
        room.setContent([source, ear], [head]);
        expect(room.setOf(ear)).toBe(head);
        expect(room.setOf(source)).toBeNull();
        room.select(head);
        room.setContent([ear], [head]);
        expect(room.getSelected()).toBe(head);
        room.setContent([ear], []);
        expect(room.getSelected()).toBeNull();
    });
});
