import { Camera, KeyEvent, MouseEvent, Vector3Dd } from "@vitral/base";
import { beforeEach, describe, expect, it, vi } from "vitest";
import { Device } from "./Device";
import { DeviceGizmos } from "./DeviceGizmos";

function mouseAt(point: Vector3Dd): MouseEvent {
    const event = new MouseEvent();
    event.setX(Math.round(point.x()));
    event.setY(Math.round(point.y()));
    return event;
}

function key(text: string, keycode: number): KeyEvent {
    const event = new KeyEvent();
    event.setKeycode(keycode);
    event.setUnicodeId(text === "" ? KeyEvent.KEY_NONE : text.charCodeAt(0));
    return event;
}

describe("DeviceGizmos", () => {
    let camera: Camera;
    let device: Device;
    let gizmos: DeviceGizmos;
    const placed = vi.fn();

    beforeEach(() => {
        camera = new Camera();
        camera.setPosition(new Vector3Dd(4.0, -5.0, 3.0));
        camera.setUpDirect(new Vector3Dd(0.0, 0.0, 1.0));
        camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(0.0, 0.0, 0.0));
        camera.updateViewportResize(1000, 800);
        device = new Device("loudspeaker", "Loudspeaker 1", new Vector3Dd(1.0, 0.0, 0.0));
        gizmos = new DeviceGizmos(camera, placed);
        placed.mockReset();
        gizmos.setTarget(device);
    });

    /** Looks for a handle around the device, and takes it */
    function grab(): MouseEvent | null {
        const center = camera.projectPoint(device.getPosition())!;
        for (let radius = 10; radius < 200; radius += 3) {
            for (let angle = 0; angle < 360; angle += 5) {
                const turn = (angle * Math.PI) / 180.0;
                const event = mouseAt(center.add(new Vector3Dd(radius * Math.cos(turn), radius * Math.sin(turn), 0.0)));
                if (gizmos.processMousePressedEvent(event)) {
                    return event;
                }
            }
        }
        return null;
    }

    function dragged(from: MouseEvent): MouseEvent {
        return mouseAt(new Vector3Dd(from.getX() + 40, from.getY() + 25, 0.0));
    }

    it("takes no event without a kind of gizmo or without a device", () => {
        expect(gizmos.isVisible()).toBe(false);
        expect(grab()).toBeNull();
        gizmos.setKind("translate");
        gizmos.setTarget(null);
        expect(gizmos.isVisible()).toBe(false);
        expect(grab()).toBeNull();
    });

    it("moves the device with the handles, without turning it", () => {
        gizmos.setKind("translate");
        const rotation = device.getRotation();
        const start = grab()!;
        expect(gizmos.processMouseDraggedEvent(dragged(start))).toBe(true);
        expect(
            device
                .getPosition()
                .subtract(new Vector3Dd(1.0, 0.0, 0.0))
                .length(),
        ).toBeGreaterThan(0.01);
        expect(device.getRotation()).toBe(rotation);
        expect(placed).not.toHaveBeenCalled();
        expect(gizmos.processMouseReleasedEvent(start)).toBe(true);
        expect(placed).toHaveBeenCalledOnce();
        expect(placed.mock.calls[0][0]).toBe(device);
        expect(placed.mock.calls[0][1].position.x()).toBe(1.0);
        expect(gizmos.processMouseDraggedEvent(start)).toBe(false);
    });

    it("turns the device with the rings, without moving it", () => {
        gizmos.setKind("rotate");
        const front = device.getRotation().multiply(new Vector3Dd(1.0, 1.0, 1.0));
        const start = grab()!;
        gizmos.processMouseDraggedEvent(dragged(start));
        gizmos.processMouseReleasedEvent(start);
        const turned = device.getRotation().multiply(new Vector3Dd(1.0, 1.0, 1.0));
        expect(turned.subtract(front).length()).toBeGreaterThan(0.01);
        expect(turned.length()).toBeCloseTo(front.length(), 9);
        expect(device.getPosition().x()).toBe(1.0);
    });

    it("moves the device to the number that is typed", () => {
        gizmos.setKind("translate");
        expect(gizmos.processKeyPressedEvent(key("3", KeyEvent.KEY_3))).toBe(true);
        expect(gizmos.processKeyPressedEvent(key("", KeyEvent.KEY_ENTER))).toBe(true);
        expect(device.getPosition().x()).toBeCloseTo(3.0, 9);
        expect(placed).toHaveBeenCalledOnce();
        expect(device.getPosition().z()).toBeCloseTo(0.0, 9);
    });
});
