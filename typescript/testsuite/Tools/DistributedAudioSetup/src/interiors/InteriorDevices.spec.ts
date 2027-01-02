import { Matrix4x4d, Vector3Dd } from "@vitral/base";
import { beforeEach, describe, expect, it, vi } from "vitest";
import type { Device } from "../room/Device";
import { DeviceModels } from "../room/DeviceModels";
import { HeadModel } from "../room/HeadModel";
import type { MicrophoneSet } from "../room/MicrophoneSet";
import { Room } from "../room/Room";
import type { InteriorDevices } from "./InteriorDevices";
import { InteriorEditor } from "./InteriorEditor";
import { InteriorSession } from "./InteriorSession";
import { FakeEventSource, FakeInteriorClient, INTERIOR, SOUNDING_INTERIOR } from "./testBuilding";

const X = new Vector3Dd(1.0, 0.0, 0.0);
const keyOf = (key: string): KeyboardEvent => new KeyboardEvent("keydown", { key });

describe("InteriorDevices", () => {
    let client: FakeInteriorClient;
    let editor: InteriorEditor;
    let room: Room;
    let devices: InteriorDevices;
    const last = (): object | undefined => client.commands.at(-1);
    const find = <T extends Device | MicrophoneSet>(id: string): T =>
        [...room.getDevices(), ...room.getSets()].find((each) => each.getId() === id) as T;
    const settle = async (): Promise<void> => {
        await editor.session.settle();
        await new Promise((resolve) => setTimeout(resolve));
    };

    beforeEach(async () => {
        client = new FakeInteriorClient();
        client.interior = SOUNDING_INTERIOR;
        client.sounds = [{ element: "source-3", sound: "music/\u00c3\u00b1u.wav", isFound: true, size: 1000 }];
        const events = new FakeEventSource();
        editor = new InteriorEditor(
            (self) => new InteriorSession(self, client, () => events as unknown as EventSource),
        );
        room = new Room(new DeviceModels());
        devices = editor.connectRoom(room) as InteriorDevices;
        await editor.loadGui();
        editor.session.connect();
        events.send("connected");
        await editor.session.open("Test");
        await settle();
        editor.executeCommand("mode-sound");
    });

    it("shows what the environment has, with the sound of each source", () => {
        const source = find<Device>("source-3");
        expect(room.getDevices()).toHaveLength(5);
        expect(source.getName()).toBe("Piano");
        expect(source.getRotation().multiply(X).y()).toBeCloseTo(1.0, 9);
        expect(source.getSound()).toMatchObject({ name: "\u00f1u.wav", path: "music/\u00c3\u00b1u.wav", size: 1000 });
        expect(source.getSound()!.isLost).toBe(false);
        const head = find<MicrophoneSet>("set-4");
        expect(head.isHead()).toBe(true);
        expect(head.getMembers().map((ear) => ear.getName())).toEqual(["Left ear", "Right ear"]);
        // The ears are at the sides of the model of the head
        expect(head.getMembers()[0].getPosition().y() - head.getPosition().y()).toBeCloseTo(HeadModel.EAR_DISTANCE, 9);
        expect(find<MicrophoneSet>("set-9").getPosition().x()).toBe(1.0);
    });

    it("keeps the same devices after a change, and none of other environment", async () => {
        const source = find<Device>("source-3");
        devices.getRoom().select(source);
        client.interior = {
            ...SOUNDING_INTERIOR,
            elements: SOUNDING_INTERIOR.elements.map((each) =>
                each.type === "source" ? { ...each, name: "Organ", position: { x: 0.0, y: 0.0, z: 0.0 } } : each,
            ),
        };
        await editor.session.execute({ command: "any" });
        expect(find("source-3")).toBe(source);
        expect(source.getName()).toBe("Organ");
        expect(source.getPosition().length()).toBe(0.0);
        expect(room.getSelected()).toBe(source);

        await editor.session.open("Other");
        expect(find("source-3")).not.toBe(source);
        expect(room.getSelected()).toBeNull();
        client.interior = INTERIOR;
        await editor.session.open("Test");
        expect(room.getDevices()).toHaveLength(0);
        expect(room.getSets()).toHaveLength(0);
    });

    it("puts sources, microphones and heads at the typed height, and selects them", async () => {
        const host = { chooseSoundTool: vi.fn(), removeSelectedDevice: vi.fn(), download: vi.fn() };
        editor.setHost(host);
        editor.executeCommand("sound-virtualSource");
        expect(editor.getFields().map(({ id }) => id)).toEqual(["sourceHeight", "soundYaw"]);
        editor.setField("sourceHeight", 0.8);
        expect(editor.processKey(keyOf("q"))).toBe(true);
        client.added = ["source-3"];
        devices.add("virtualSource", new Vector3Dd(1.012, 2.049, 0.0));
        await settle();
        expect(last()).toEqual({
            command: "source_add",
            position: { x: 1.0, y: 2.05, z: 0.8 },
            orientation: { yaw: 90.0, pitch: 0.0, roll: 0.0 },
        });
        expect(room.getSelected()?.getId()).toBe("source-3");

        client.added = ["microphone-5", "microphone-6", "set-4"];
        devices.add("head", new Vector3Dd(2.0, 2.0, 0.0));
        await settle();
        expect(last()).toEqual({ command: "head_add", position: { x: 2.0, y: 2.0, z: 1.6 }, yaw: 90.0 });
        expect(room.getSelected()?.getId()).toBe("set-4");
        devices.add("virtualMicrophone", new Vector3Dd(2.0, 2.0, 0.0));
        await settle();
        expect(last()).toMatchObject({ command: "microphone_add", position: { z: 1.6 } });
    });

    it("moves with the gizmo, and comes back when it is refused", async () => {
        const source = find<Device>("source-3");
        const before = source.getPose();
        source.setPosition(new Vector3Dd(1.25, 2.0, 1.0 + 0.5000000001));
        devices.place(source, before);
        await settle();
        expect(last()).toEqual({
            command: "element_move",
            element: "source-3",
            offsetX: 0.25,
            offsetY: 0.0,
            offsetZ: 0.0,
            snap: false,
        });
        client.refusal = "element_move";
        source.setPosition(new Vector3Dd(1.0, 2.0, -3.0));
        devices.place(source, before);
        await settle();
        expect(source.getPosition().z()).toBe(1.5);
        expect(editor.getNotice()?.isError).toBe(true);
    });

    it("turns with the gizmo around any axis", async () => {
        const head = find<MicrophoneSet>("set-4");
        const turned = async (angle: number, ...axis: [number, number, number]): Promise<unknown> => {
            const before = head.getPose();
            const turn = new Matrix4x4d().axisRotation((angle * Math.PI) / 180.0, ...axis);
            head.setRotation(turn.multiply(head.getRotation()));
            devices.place(head, before);
            await settle();
            return last();
        };
        expect(await turned(30.0, 0.0, 0.0, 1.0)).toEqual({ command: "element_turn", element: "set-4", angle: 30.0 });
        expect(await turned(-30.0, 0.0, 0.0, 1.0)).toMatchObject({ angle: -30.0 });
        expect(await turned(50.0, 0.0, 0.6, 0.8)).toMatchObject({ angle: 50.0 });
        const { axis } = last() as { axis: { x: number; y: number; z: number } };
        expect(axis.x).toBeCloseTo(0.0, 9);
        expect(axis.y).toBeCloseTo(0.6, 9);
        expect(axis.z).toBeCloseTo(0.8, 9);
        const { length } = client.commands;
        devices.place(head, head.getPose());
        await settle();
        expect(client.commands).toHaveLength(length);
    });

    it("gives a sound to a source, takes it away, and turns what is selected", async () => {
        const source = find<Device>("source-3");
        devices.setSound(source, { name: "a.wav", path: "other/a.wav", isFolder: false, size: 1 });
        await settle();
        expect(last()).toEqual({ command: "source_set_sound", element: "source-3", sound: "other/a.wav" });

        room.select(source);
        expect(editor.getFields().map(({ id }) => id)).toEqual(["name", "height", "yaw", "sound"]);
        expect(editor.getFields()[3].options).toEqual([
            ["", "None"],
            ["music/\u00c3\u00b1u.wav", "\u00f1u.wav"],
        ]);
        editor.setField("sound", "");
        await settle();
        expect(last()).toEqual({ command: "source_set_sound", element: "source-3", sound: null });
        editor.setField("height", 1.0);
        await settle();
        expect(last()).toMatchObject({ command: "element_move", offsetZ: -0.5 });
        editor.setField("yaw", 45.0);
        await settle();
        expect(last()).toEqual({ command: "element_turn", element: "source-3", angle: -45.0 });
        expect(editor.processKey(keyOf("e"))).toBe(true);
        await settle();
        expect(last()).toMatchObject({ command: "element_turn", angle: -90.0 });
    });

    it("tells once which sounds are not in the folder", async () => {
        client.sounds = [{ element: "source-3", sound: "music/\u00c3\u00b1u.wav", isFound: false }];
        await editor.session.open("Test");
        await editor.session.open("Other");
        await settle();
        expect(find<Device>("source-3").getSound()!.isLost).toBe(true);
        expect(editor.getNotice()).toMatchObject({ isError: true });
        expect(editor.getNotice()!.text).toContain("Piano has no file: music/\u00f1u.wav");
        editor.executeCommand("sound-select");
        expect(editor.getNotice()).toBeNull();
        await editor.session.execute({ command: "any" });
        expect(editor.getNotice()).toBeNull();
    });

    it("has no selection out of its mode, and no tools without an environment", async () => {
        room.select(find("source-3"));
        editor.executeCommand("mode-build");
        expect(room.getSelected()).toBeNull();
        const empty = new InteriorEditor(
            (self) => new InteriorSession(self, client, () => new FakeEventSource() as unknown as EventSource),
        );
        await empty.loadGui();
        expect(empty.executeCommand("sound-head")).toBe(false);
    });

    it("has a head that hears where who walks is, and is not in the room", async () => {
        expect(editor.getListener()).toBeNull();
        const { length } = client.commands;
        editor.executeCommand("camera-walk");
        const camera = editor.getCameraController().getCamera();
        const head = editor.getListener()!;
        for (const yaw of [0.3, 2.0]) {
            camera.setPosition(new Vector3Dd(1.0 + yaw, 2.0, 1.6));
            camera.setRotation(new Matrix4x4d().eulerAnglesRotation(yaw, 0.0, 0.0));
            expect(editor.getListener()).toBe(head);
            const toSide = new Vector3Dd(-Math.sin(yaw), Math.cos(yaw), 0.0);
            const front = new Vector3Dd(Math.cos(yaw), Math.sin(yaw), 0.0);
            expect(camera.getFront().subtract(front).length()).toBeLessThan(1.0e-9);
            expect(head.getRotation().multiply(X).subtract(front).length()).toBeLessThan(1.0e-9);
            head.getMembers().forEach((ear, i) => {
                const side = toSide.multiply(i === 0 ? 1.0 : -1.0);
                const place = camera.getPosition().add(side.multiply(HeadModel.EAR_DISTANCE));
                expect(ear.getPosition().subtract(place).length()).toBeLessThan(1.0e-9);
                expect(ear.getRotation().multiply(X).subtract(side).length()).toBeLessThan(1.0e-9);
            });
        }
        expect(room.getSets()).not.toContain(head);
        expect(room.getDevices()).not.toContain(head.getMembers()[0]);
        expect(client.commands).toHaveLength(length);
        editor.executeCommand("camera-above");
        expect(editor.getListener()).toBeNull();
    });
});
