import type { Vector3Dd } from "@vitral/base";
import type { SoundEntry } from "../sounds/SoundEntry";
import { Device, type DeviceKind } from "./Device";
import type { MicrophoneSet } from "./MicrophoneSet";
import type { PlacedPose } from "./PlacedModel";
import type { Room } from "./Room";

/** What a click puts in a world: a device, or the set of microphones of a head */
export type PlacedKind = DeviceKind | "head";

/** Makes what the user asks for in a world, and then shows it in its `Room` */
export interface RoomEdits {
    /** Puts something over a point of the floor, and selects it */
    add(kind: PlacedKind, floorPoint: Vector3Dd): void;
    /** The user has moved or turned something in the room, which was in other pose */
    place(target: Device | MicrophoneSet, before: PlacedPose): void;
    /** Takes away a device, or a set with its microphones */
    remove(target: Device | MicrophoneSet): void;
    setSound(device: Device, sound: SoundEntry): void;
    /** Where the next one will look to, in radians from +X, or null when that depends on its place */
    getHeading(): number | null;
}

/** The edits of a world that only the page has */
export class LocalRoomEdits implements RoomEdits {
    public constructor(private readonly room: Room) {}

    public add(kind: PlacedKind, floorPoint: Vector3Dd): void {
        if (kind !== "head") {
            this.room.addDevice(kind, floorPoint);
        }
    }

    /** The room has it already where it was left */
    public place(): void {}

    public remove(target: Device | MicrophoneSet): void {
        if (target instanceof Device) {
            this.room.removeDevice(target);
        }
    }

    public setSound(device: Device, sound: SoundEntry): void {
        device.setSound(sound);
    }

    public getHeading(): null {
        return null;
    }
}
