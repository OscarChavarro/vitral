import { Matrix4x4d, Vector3Dd } from "@vitral/base";
import { beforeEach, describe, expect, it } from "vitest";
import { Device } from "./Device";
import { MicrophoneSet } from "./MicrophoneSet";

function expectAt(actual: Vector3Dd, x: number, y: number, z: number): void {
    expect(actual.subtract(new Vector3Dd(x, y, z)).length()).toBeLessThan(1.0e-9);
}

const QUARTER_TURN = new Matrix4x4d().axisRotation(Math.PI / 2.0, 0.0, 0.0, 1.0);

describe("MicrophoneSet", () => {
    let first: Device;
    let second: Device;

    beforeEach(() => {
        first = new Device("virtualMicrophone", "Left ear", new Vector3Dd(1.0, 0.0, 1.0));
        second = new Device("virtualMicrophone", "Right ear", new Vector3Dd(3.0, 0.0, 1.0));
    });

    it("moves and turns the ears with the head", () => {
        const head = new MicrophoneSet("Head 1", new Vector3Dd(2.0, 0.0, 1.0), true);
        head.setMembers([first, second]);
        const before = first.getRotation();
        head.setPosition(new Vector3Dd(0.0, 0.0, 2.0));
        expectAt(first.getPosition(), -1.0, 0.0, 2.0);
        head.setRotation(QUARTER_TURN.multiply(head.getRotation()));
        expectAt(first.getPosition(), 0.0, -1.0, 2.0);
        expectAt(head.getPosition(), 0.0, 0.0, 2.0);
        const front = new Vector3Dd(1.0, 0.0, 0.0);
        const expected = QUARTER_TURN.multiply(before.multiply(front));
        expectAt(first.getRotation().multiply(front), expected.x(), expected.y(), expected.z());
    });

    it("has its place in the middle of its microphones when it is not a head", () => {
        const set = new MicrophoneSet("Set 1", new Vector3Dd(), false);
        expect(set.canBePlaced()).toBe(false);
        set.setMembers([first, second]);
        expect(set.canBePlaced()).toBe(true);
        expectAt(set.getPosition(), 2.0, 0.0, 1.0);
        set.setRotation(QUARTER_TURN.multiply(set.getRotation()));
        expectAt(first.getPosition(), 2.0, -1.0, 1.0);
        expectAt(second.getPosition(), 2.0, 1.0, 1.0);
        second.setPosition(new Vector3Dd(2.0, 3.0, 1.0));
        expectAt(set.getPosition(), 2.0, 1.0, 1.0);
    });
});
