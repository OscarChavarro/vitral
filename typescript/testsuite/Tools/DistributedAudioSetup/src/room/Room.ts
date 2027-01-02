import { Vector3Dd, type Ray } from "@vitral/base";
import { Device, type DeviceKind } from "./Device";
import type { DeviceModels, ModelKind } from "./DeviceModels";
import type { MicrophoneSet } from "./MicrophoneSet";
import type { PlacedModel } from "./PlacedModel";

const LABELS: Readonly<Record<DeviceKind, string>> = {
    loudspeaker: "Loudspeaker",
    microphone: "Microphone",
    virtualSource: "Source",
    virtualMicrophone: "Microphone",
};

/**
One of the two worlds, in meters: a floor in the plane Z = 0 with its center at the origin, and the devices that are in
it. The real one is a copy of the room of the user, which is made here; the content of the virtual one is given by who
keeps it (`setContent`), and has sets of microphones too. A device or a set may be selected.
*/
export class Room {
    /** Half the side of the floor of a room of the user */
    public static readonly HALF_SIDE = 10.0;

    private devices: readonly Device[] = [];
    private sets: readonly MicrophoneSet[] = [];
    private readonly counts = new Map<DeviceKind, number>();
    private selected: Device | MicrophoneSet | null = null;

    /** @param halfSide half the side of its floor */
    public constructor(
        private readonly models: DeviceModels,
        private readonly halfSide = Room.HALF_SIDE,
    ) {}

    public getHalfSide(): number {
        return this.halfSide;
    }

    public getDevices(): readonly Device[] {
        return this.devices;
    }

    public getSets(): readonly MicrophoneSet[] {
        return this.sets;
    }

    public getSelected(): Device | MicrophoneSet | null {
        return this.selected;
    }

    public select(target: Device | MicrophoneSet | null): void {
        this.selected = target;
    }

    /** Gives the room other devices and sets. What is selected goes on only when it is one of them */
    public setContent(devices: readonly Device[], sets: readonly MicrophoneSet[]): void {
        this.devices = devices;
        this.sets = sets;
        if (![...devices, ...sets].some((each) => each === this.selected)) {
            this.selected = null;
        }
        this.refreshModels();
    }

    /** Puts a device on a point of the floor, and selects it */
    public addDevice(kind: DeviceKind, floorPoint: Vector3Dd): Device {
        const count = (this.counts.get(kind) ?? 0) + 1;
        this.counts.set(kind, count);
        const device = new Device(kind, LABELS[kind] + " " + count, floorPoint);
        this.setContent([...this.devices, device], this.sets);
        this.selected = device;
        return device;
    }

    public removeDevice(device: Device): void {
        this.setContent(
            this.devices.filter((each) => each !== device),
            this.sets,
        );
    }

    /** The set that has a microphone, or null */
    public setOf(microphone: Device): MicrophoneSet | null {
        return this.sets.find((set) => set.getMembers().includes(microphone)) ?? null;
    }

    /** Gives the devices the models that arrived after them */
    public refreshModels(): void {
        for (const device of this.devices) {
            this.giveModel(device, device.getKind());
        }
        for (const set of this.sets.filter((candidate) => candidate.isHead())) {
            this.giveModel(set, "head");
        }
    }

    /** The nearest device, or head, that a ray touches, or null */
    public pick(ray: Ray): Device | MicrophoneSet | null {
        let picked: Device | MicrophoneSet | null = null;
        let nearest = Number.POSITIVE_INFINITY;
        for (const candidate of [...this.devices, ...this.sets]) {
            const distance = candidate.intersect(ray);
            if (distance !== null && distance < nearest) {
                nearest = distance;
                picked = candidate;
            }
        }
        return picked;
    }

    /** The point of the floor where a ray arrives from above, or null when it does not */
    public floorPointOf(ray: Ray): Vector3Dd | null {
        const origin = ray.getOrigin();
        const direction = ray.getDirection();
        if (origin.z() <= 0.0 || direction.z() >= 0.0) {
            return null;
        }
        const point = origin.add(direction.multiply(-origin.z() / direction.z()));
        return Math.max(Math.abs(point.x()), Math.abs(point.y())) <= this.halfSide
            ? new Vector3Dd(point.x(), point.y(), 0.0)
            : null;
    }

    private giveModel(model: PlacedModel, kind: ModelKind): void {
        if (model.getBodies().length === 0) {
            model.setModel(this.models.partsOf(kind));
        }
    }
}
