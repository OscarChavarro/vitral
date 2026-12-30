import { Matrix4x4d, Vector3Dd } from "@vitral/base";
import { beforeEach, describe, expect, it } from "vitest";
import type { Device } from "./Device";
import { DeviceModels } from "./DeviceModels";
import { HeadModel } from "./HeadModel";
import { MicrophoneSet } from "./MicrophoneSet";
import { Room } from "./Room";

function expectAt(actual: Vector3Dd, x: number, y: number, z: number): void {
    expect(actual.subtract(new Vector3Dd(x, y, z)).length()).toBeLessThan(1.0e-9);
}

function frontOf(device: Device): Vector3Dd {
    return device.getRotation().multiply(new Vector3Dd(1.0, 0.0, 0.0));
}

const QUARTER_TURN = new Matrix4x4d().axisRotation(Math.PI / 2.0, 0.0, 0.0, 1.0);

describe("MicrophoneSet", () => {
    let room: Room;

    beforeEach(() => {
        room = new Room(new DeviceModels());
    });

    it("makes a head with an ear in each side, which look out of it", () => {
        // At this place it looks to -X
        const head = room.addHead(new Vector3Dd(2.0, 0.0, 0.0));
        const [left, right] = head.getMembers();
        expect(room.getSelected()).toBe(head);
        expect([left.getName(), right.getName()]).toEqual(["Left ear", "Right ear"]);
        expectAt(left.getPosition(), 2.0, -HeadModel.EAR_DISTANCE, MicrophoneSet.HEAD_ALTITUDE);
        expectAt(right.getPosition(), 2.0, HeadModel.EAR_DISTANCE, MicrophoneSet.HEAD_ALTITUDE);
        expectAt(frontOf(left), 0.0, -1.0, 0.0);
        expectAt(frontOf(right), 0.0, 1.0, 0.0);
    });

    it("moves and turns the ears with the head", () => {
        const head = room.addHead(new Vector3Dd(2.0, 0.0, 0.0));
        const [left] = head.getMembers();
        head.setPosition(new Vector3Dd(0.0, 0.0, 1.0));
        expectAt(left.getPosition(), 0.0, -HeadModel.EAR_DISTANCE, 1.0);
        head.setRotation(QUARTER_TURN.multiply(head.getRotation()));
        expectAt(left.getPosition(), HeadModel.EAR_DISTANCE, 0.0, 1.0);
        expectAt(frontOf(left), 1.0, 0.0, 0.0);
        expectAt(head.getPosition(), 0.0, 0.0, 1.0);
    });

    it("turns the other sets around the middle of their microphones", () => {
        const first = room.addDevice("virtualMicrophone", new Vector3Dd(1.0, 0.0, 0.0));
        const second = room.addDevice("virtualMicrophone", new Vector3Dd(3.0, 0.0, 0.0));
        const set = room.addSet();
        expect(set.canBePlaced()).toBe(false);
        room.assign(first, set);
        room.assign(second, set);
        const height = first.getPosition().z();
        expectAt(set.getPosition(), 2.0, 0.0, height);
        set.setRotation(QUARTER_TURN.multiply(set.getRotation()));
        expectAt(first.getPosition(), 2.0, -1.0, height);
        expectAt(second.getPosition(), 2.0, 1.0, height);
        second.setPosition(new Vector3Dd(2.0, 3.0, height));
        expectAt(set.getPosition(), 2.0, 1.0, height);
    });

    it("has each microphone in one set at most, and no other kind of device", () => {
        const microphone = room.addDevice("virtualMicrophone", new Vector3Dd(1.0, 0.0, 0.0));
        const source = room.addDevice("virtualSource", new Vector3Dd(1.0, 0.0, 0.0));
        const first = room.addSet();
        const second = room.addSet();
        room.assign(microphone, first);
        room.assign(microphone, second);
        room.assign(source, second);
        expect(first.getMembers()).toEqual([]);
        expect(second.getMembers()).toEqual([microphone]);
        room.assign(microphone, null);
        expect(room.setOf(microphone)).toBeNull();
    });

    it("does not repeat the names of the sets", () => {
        const head = room.addHead(new Vector3Dd(1.0, 0.0, 0.0));
        const set = room.addSet();
        expect(room.renameSet(head, " Set 2 ")).toBe(true);
        expect(room.renameSet(set, "Set 2")).toBe(false);
        expect(room.renameSet(set, "  ")).toBe(false);
        expect(set.getName()).toBe("Set 1");
        expect(room.addSet().getName()).toBe("Set 3");
    });

    it("is removed with its microphones, or dissolved without them", () => {
        const head = room.addHead(new Vector3Dd(1.0, 0.0, 0.0));
        const other = room.addHead(new Vector3Dd(2.0, 0.0, 0.0));
        room.select(head);
        room.removeSelected();
        expect(room.getSets()).toEqual([other]);
        expect(room.getDevices()).toHaveLength(2);
        room.dissolve(other);
        expect(room.getSets()).toEqual([]);
        expect(room.getDevices()).toHaveLength(2);
    });
});
