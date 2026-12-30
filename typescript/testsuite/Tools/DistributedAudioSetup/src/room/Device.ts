import { Vector3Dd } from "@vitral/base";
import type { SoundEntry } from "../sounds/SoundEntry";
import { LoudspeakerModel } from "./LoudspeakerModel";
import { MicrophoneModel } from "./MicrophoneModel";
import { PlacedModel } from "./PlacedModel";
import { VirtualMicrophoneModel } from "./VirtualMicrophoneModel";
import { VirtualSourceModel } from "./VirtualSourceModel";

/** The first two are of the real world, and the other two of the virtual one */
export type DeviceKind = "loudspeaker" | "microphone" | "virtualSource" | "virtualMicrophone";

/** What there is to know of a kind of device; lengths are meters */
interface DeviceTraits {
    /** How much it goes up from its place */
    readonly height: number;
    readonly radius: number;
    /** Height over the floor where it is put */
    readonly altitude: number;
    readonly takesSound: boolean;
}

const TRAITS: Readonly<Record<DeviceKind, DeviceTraits>> = {
    loudspeaker: {
        height: LoudspeakerModel.HEIGHT,
        radius: Math.hypot(LoudspeakerModel.DEPTH, LoudspeakerModel.WIDTH) / 2.0 + 0.05,
        altitude: 0.0,
        takesSound: true,
    },
    microphone: {
        height: MicrophoneModel.HEIGHT + 0.16,
        radius: MicrophoneModel.BASE_RADIUS + 0.06,
        altitude: 0.0,
        takesSound: false,
    },
    virtualSource: {
        height: VirtualSourceModel.RADIUS,
        radius: VirtualSourceModel.RADIUS + 0.06,
        altitude: 1.5,
        takesSound: true,
    },
    virtualMicrophone: {
        height: VirtualMicrophoneModel.RADIUS,
        radius: 0.1,
        altitude: 1.6,
        takesSound: false,
    },
};

/**
A loudspeaker or a microphone of the real world, or a source or a microphone of the virtual one.

The place of a real device is the middle of its base, and it is put on the floor. The place of a virtual one is the
point where its sound starts or arrives, and it is put in the air. The ones that give sound may have a file.
*/
export class Device extends PlacedModel {
    private static readonly NAME_DISTANCE = 0.12;

    private sound: SoundEntry | null = null;

    public constructor(
        private readonly kind: DeviceKind,
        name: string,
        position: Vector3Dd,
    ) {
        super(name, position);
    }

    public static altitudeOf(kind: DeviceKind): number {
        return TRAITS[kind].altitude;
    }

    public static radiusOf(kind: DeviceKind): number {
        return TRAITS[kind].radius;
    }

    public getKind(): DeviceKind {
        return this.kind;
    }

    public takesSound(): boolean {
        return TRAITS[this.kind].takesSound;
    }

    public getRadius(): number {
        return TRAITS[this.kind].radius;
    }

    public getTop(): Vector3Dd {
        const { height, radius } = TRAITS[this.kind];
        const end = this.getRotation().multiply(new Vector3Dd(0.0, 0.0, height));
        const up = Math.max(end.z(), radius) + Device.NAME_DISTANCE;
        return this.getPosition().add(new Vector3Dd(end.x(), end.y(), up));
    }

    public getSound(): SoundEntry | null {
        return this.sound;
    }

    public setSound(newSound: SoundEntry | null): void {
        this.sound = newSound;
    }
}
