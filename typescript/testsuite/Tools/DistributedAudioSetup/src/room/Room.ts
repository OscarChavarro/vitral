import { Matrix4x4d, Vector3Dd, type Ray } from "@vitral/base";
import { Device, type DeviceKind } from "./Device";
import type { DeviceModels } from "./DeviceModels";
import { HeadModel } from "./HeadModel";
import { MicrophoneSet } from "./MicrophoneSet";

const LABELS: Readonly<Record<DeviceKind | "head" | "set", string>> = {
    loudspeaker: "Loudspeaker",
    microphone: "Microphone",
    virtualSource: "Source",
    virtualMicrophone: "Microphone",
    head: "Head",
    set: "Set",
};

/**
One of the two worlds, in meters: a floor in the plane Z = 0 with its center at the origin, and the devices that are in
it. The real one is a copy of the room of the user; the virtual one also has sets of microphones, with names that are
not repeated. A device or a set may be selected.
*/
export class Room {
    /** Half the side of the floor */
    public static readonly HALF_SIDE = 10.0;

    private readonly devices: Device[] = [];
    private readonly sets: MicrophoneSet[] = [];
    private readonly counts = new Map<string, number>();
    private selected: Device | MicrophoneSet | null = null;

    public constructor(private readonly models: DeviceModels) {}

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

    /** Puts a device over a point of the floor, at the height of its kind, and selects it */
    public addDevice(kind: DeviceKind, floorPoint: Vector3Dd): Device {
        const place = floorPoint.add(new Vector3Dd(0.0, 0.0, Device.altitudeOf(kind)));
        const device = this.createDevice(kind, this.newName(kind), place);
        this.selected = device;
        return device;
    }

    /** Puts over a point of the floor a set with the shape of a head and two microphones, its ears, and selects it */
    public addHead(floorPoint: Vector3Dd): MicrophoneSet {
        const place = floorPoint.add(new Vector3Dd(0.0, 0.0, MicrophoneSet.HEAD_ALTITUDE));
        const head = new MicrophoneSet(this.newName("head"), place, true);
        head.setModel(this.models.partsOf("head"));
        for (const [name, side] of [
            ["Left ear", 1.0],
            ["Right ear", -1.0],
        ] as const) {
            const arm = head.getRotation().multiply(new Vector3Dd(0.0, side * HeadModel.EAR_DISTANCE, 0.0));
            const ear = this.createDevice("virtualMicrophone", name, place.add(arm));
            // It looks out of the head
            ear.setRotation(new Matrix4x4d().axisRotation(Math.atan2(arm.y(), arm.x()), 0.0, 0.0, 1.0));
            head.addMember(ear);
        }
        this.sets.push(head);
        this.selected = head;
        return head;
    }

    /** Makes an empty set, and selects it */
    public addSet(): MicrophoneSet {
        const set = new MicrophoneSet(this.newName("set"), new Vector3Dd(), false);
        this.sets.push(set);
        this.selected = set;
        return set;
    }

    /** The set that has a microphone, or null */
    public setOf(microphone: Device): MicrophoneSet | null {
        return this.sets.find((set) => set.getMembers().includes(microphone)) ?? null;
    }

    /** Takes a virtual microphone to a set, or out of the one that it has when it is null */
    public assign(microphone: Device, set: MicrophoneSet | null): void {
        if (microphone.getKind() === "virtualMicrophone" && this.setOf(microphone) !== set) {
            this.setOf(microphone)?.removeMember(microphone);
            set?.addMember(microphone);
        }
    }

    /** Takes a set away and leaves its microphones */
    public dissolve(set: MicrophoneSet): void {
        this.forget(this.sets, set);
    }

    /** @returns false, and no change, when the name is empty or other set has it */
    public renameSet(set: MicrophoneSet, name: string): boolean {
        const text = name.trim();
        if (text === "" || this.sets.some((other) => other !== set && other.getName() === text)) {
            return false;
        }
        set.setName(text);
        return true;
    }

    /** Takes away the selected device, or the selected set with its microphones */
    public removeSelected(): void {
        const target = this.selected;
        if (target instanceof MicrophoneSet) {
            for (const member of target.getMembers()) {
                this.forget(this.devices, member);
            }
            this.forget(this.sets, target);
        } else if (target !== null) {
            this.setOf(target)?.removeMember(target);
            this.forget(this.devices, target);
        }
    }

    /** Gives the devices the models that arrived after them */
    public refreshModels(): void {
        for (const device of this.devices) {
            device.setModel(this.models.partsOf(device.getKind()));
        }
        for (const set of this.sets.filter((candidate) => candidate.isHead())) {
            set.setModel(this.models.partsOf("head"));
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
    public static floorPointOf(ray: Ray): Vector3Dd | null {
        const origin = ray.getOrigin();
        const direction = ray.getDirection();
        if (origin.z() <= 0.0 || direction.z() >= 0.0) {
            return null;
        }
        const point = origin.add(direction.multiply(-origin.z() / direction.z()));
        return Math.max(Math.abs(point.x()), Math.abs(point.y())) <= Room.HALF_SIDE
            ? new Vector3Dd(point.x(), point.y(), 0.0)
            : null;
    }

    private createDevice(kind: DeviceKind, name: string, position: Vector3Dd): Device {
        const device = new Device(kind, name, position);
        device.setModel(this.models.partsOf(kind));
        this.devices.push(device);
        return device;
    }

    /** The next number of a kind; a set does not get a name that the user gave to other */
    private newName(kind: keyof typeof LABELS): string {
        let name: string;
        do {
            const count = (this.counts.get(kind) ?? 0) + 1;
            this.counts.set(kind, count);
            name = LABELS[kind] + " " + count;
        } while (this.sets.some((set) => set.getName() === name));
        return name;
    }

    private forget<T extends Device | MicrophoneSet>(list: T[], item: T): void {
        const index = list.indexOf(item);
        if (index >= 0) {
            list.splice(index, 1);
        }
        if (this.selected === item) {
            this.selected = null;
        }
    }
}
