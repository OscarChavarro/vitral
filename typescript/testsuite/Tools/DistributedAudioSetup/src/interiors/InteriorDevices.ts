import { Matrix4x4d, Vector3Dd } from "@vitral/base";
import { Device } from "../room/Device";
import { MicrophoneSet } from "../room/MicrophoneSet";
import type { PlacedPose } from "../room/PlacedModel";
import type { Room } from "../room/Room";
import type { PlacedKind, RoomEdits } from "../room/RoomEdits";
import type { SoundEntry } from "../sounds/SoundEntry";
import { SoundPath } from "../sounds/SoundPath";
import type { InteriorSession } from "./InteriorSession";
import type {
    CommandResult,
    InteriorCommand,
    InteriorElement,
    MicrophoneElement,
    MicrophoneSetElement,
    SourceElement,
    SpaceOrientation,
    SpacePoint,
} from "./InteriorTypes";
import { Planar } from "./Planar";
import type { ToolValues } from "./tools/BuildTool";

/**
The sources, the microphones and their sets of the environment that is open, as a `Room` shows them.

The environment has them: an edit is a command of the backend, and the room is made again from its answer. So what is
refused goes back to where it was.
*/
export class InteriorDevices implements RoomEdits {
    private static readonly SMALLEST_MOVE = 1.0e-9;
    private static readonly SMALLEST_TURN = 1.0e-9;

    private environment: string | null = null;
    /** What was told of the sounds that are not in their folder */
    private told = "";

    /** @param report tells something to the user */
    public constructor(
        private readonly room: Room,
        private readonly session: InteriorSession,
        private readonly values: ToolValues,
        private readonly report: (message: string) => void,
    ) {
        this.update();
    }

    public getRoom(): Room {
        return this.room;
    }

    /** The element that is selected in the room, or null */
    public getSelected(): InteriorElement | null {
        const id = this.room.getSelected()?.getId();
        return this.session.getState()?.environment.elements.find((element) => element.id === id) ?? null;
    }

    /** Takes the room to what the environment has. What is selected goes on, if it exists */
    public update(): void {
        const state = this.session.getState();
        if (state === null || state.name !== this.environment) {
            this.room.setContent([], []);
            this.environment = state?.name ?? null;
            this.told = "";
        }
        const elements = state?.environment.elements ?? [];
        const old = new Map([...this.room.getDevices(), ...this.room.getSets()].map((each) => [each.getId(), each]));
        const devices = new Map<string, Device>();
        for (const element of elements) {
            if (element.type === "source" || element.type === "microphone") {
                const known = old.get(element.id);
                devices.set(element.id, this.updateDevice(known instanceof Device ? known : null, element));
            }
        }
        const sets = elements
            .filter((element) => element.type === "microphoneSet")
            .map((element) => {
                const known = old.get(element.id);
                const members = element.members.map((id) => devices.get(id)!);
                return InteriorDevices.updateSet(known instanceof MicrophoneSet ? known : null, element, members);
            });
        this.room.setContent([...devices.values()], sets);
        this.tellLostSounds();
    }

    public add(kind: PlacedKind, floorPoint: Vector3Dd): void {
        const { values } = this;
        const [x, y] = [floorPoint.x(), floorPoint.y()].map((value) => Planar.snapped(value, Planar.FINEST_STEP));
        const orientation = { yaw: values.soundYaw, pitch: 0.0, roll: 0.0 };
        const command: InteriorCommand =
            kind === "head"
                ? { command: "head_add", position: { x, y, z: values.headHeight }, yaw: values.soundYaw }
                : kind === "virtualSource"
                  ? { command: "source_add", position: { x, y, z: values.sourceHeight }, orientation }
                  : { command: "microphone_add", position: { x, y, z: values.microphoneHeight }, orientation };
        void this.execute(command, true);
    }

    public place(target: Device | MicrophoneSet, before: PlacedPose): void {
        const element = target.getId();
        const offset = target.getPosition().subtract(before.position);
        if (offset.length() > InteriorDevices.SMALLEST_MOVE) {
            const [offsetX, offsetY, offsetZ] = [offset.x(), offset.y(), offset.z()].map(InteriorDevices.cleaned);
            void this.execute({ command: "element_move", element, offsetX, offsetY, offsetZ, snap: false });
            return;
        }
        const turn = InteriorDevices.turnOf(target.getRotation().multiply(before.rotation.invert()));
        if (turn !== null) {
            void this.execute({ command: "element_turn", element, ...turn });
        }
    }

    public remove(target: Device | MicrophoneSet): void {
        void this.execute({ command: "element_remove", element: target.getId() });
    }

    public setSound(device: Device, sound: SoundEntry): void {
        void this.execute({ command: "source_set_sound", element: device.getId(), sound: sound.path });
    }

    public getHeading(): number {
        return (this.values.soundYaw * Math.PI) / 180.0;
    }

    /** Turns what is selected around a vertical axis, in degrees. @returns false when nothing that turns is selected */
    public turnSelected(angle: number): boolean {
        const selected = this.room.getSelected();
        if (selected === null || (selected instanceof MicrophoneSet && !selected.canBePlaced())) {
            return false;
        }
        void this.execute({ command: "element_turn", element: selected.getId(), angle });
        return true;
    }

    public rename(target: Device | MicrophoneSet, name: string): Promise<void> {
        const text = name.trim();
        return text === "" || text === target.getName()
            ? Promise.resolve()
            : this.execute({ command: "element_update", element: target.getId(), properties: { name: text } });
    }

    /** Makes a set, which begins with a microphone or with none, and selects it */
    public addSet(first: Device | null): void {
        void this.execute({ command: "microphone_set_add", members: first === null ? [] : [first.getId()] }, true);
    }

    /** Takes a microphone to a set, or out of the one that it has when it is null */
    public assign(microphone: Device, set: MicrophoneSet | null): Promise<void> {
        const before = this.room.setOf(microphone);
        const id = microphone.getId();
        if (before === set) {
            return Promise.resolve();
        }
        const commandFor = (changed: MicrophoneSet, members: readonly string[]): InteriorCommand => ({
            command: "element_update",
            element: changed.getId(),
            properties: { members },
        });
        const idsOf = (changed: MicrophoneSet): string[] => changed.getMembers().map((member) => member.getId());
        const commands: InteriorCommand[] = [];
        if (before !== null) {
            commands.push(
                commandFor(
                    before,
                    idsOf(before).filter((each) => each !== id),
                ),
            );
        }
        if (set !== null) {
            commands.push(commandFor(set, [...idsOf(set), id]));
        }
        return this.execute(commands.length === 1 ? commands[0] : { command: "batch", commands });
    }

    /** Takes a set away and leaves its microphones */
    public ungroup(set: MicrophoneSet): void {
        void this.execute({ command: "microphone_set_ungroup", element: set.getId() });
    }

    private async execute(command: InteriorCommand, isSelected = false): Promise<void> {
        const result = await this.session.execute(command);
        if (result !== null && isSelected) {
            this.selectAdded(result);
        }
        // Also when it was refused: the room has what the user did
        this.session.notifyChange();
    }

    /** A head comes with its ears, and the head is what was put */
    private selectAdded({ added }: CommandResult): void {
        const candidates = [...this.room.getSets(), ...this.room.getDevices()];
        this.room.select(candidates.find((each) => added.includes(each.getId())) ?? null);
    }

    private updateDevice(known: Device | null, element: SourceElement | MicrophoneElement): Device {
        const position = InteriorDevices.pointOf(element.position);
        const kind = element.type === "source" ? "virtualSource" : "virtualMicrophone";
        const device = known ?? new Device(kind, element.name, position, element.id);
        device.setName(element.name);
        device.setPosition(position);
        device.setRotation(InteriorDevices.rotationOf(element.orientation));
        if (element.type === "source") {
            const file = this.session.getSound(element.id);
            // Until the backend says it, a sound is taken as there
            const size = file === null || file.sound !== element.sound ? 0 : file.isFound ? file.size! : null;
            device.setSound(element.sound === undefined ? null : SoundPath.entryOf(element.sound, size));
        }
        return device;
    }

    private static updateSet(
        known: MicrophoneSet | null,
        element: MicrophoneSetElement,
        members: readonly Device[],
    ): MicrophoneSet {
        const { head } = element;
        const place = head === undefined ? new Vector3Dd() : InteriorDevices.pointOf(head.position);
        const set = known ?? new MicrophoneSet(element.name, place, head !== undefined, element.id);
        set.setName(element.name);
        // Its microphones are already in their places
        set.setMembers([]);
        if (head !== undefined) {
            set.setPosition(place);
            set.setRotation(InteriorDevices.rotationOf(head.orientation));
        }
        set.setMembers(members);
        return set;
    }

    /** Tells once which sources have a sound that is not there */
    private tellLostSounds(): void {
        const lost = this.room.getDevices().filter((device) => device.getSound()?.isLost === true);
        const describe = (device: Device): string =>
            `${device.getName()} has no file: ${SoundPath.textOf(device.getSound()!.path)}`;
        const text = lost.map((device) => describe(device) + " is not in the folder of sounds").join(". ");
        if (text !== this.told) {
            this.told = text;
            if (text !== "") {
                this.report(text);
            }
        }
    }

    private static pointOf({ x, y, z }: SpacePoint): Vector3Dd {
        return new Vector3Dd(x, y, z);
    }

    private static rotationOf(orientation: SpaceOrientation): Matrix4x4d {
        const [yaw, pitch, roll] = [orientation.yaw, orientation.pitch, orientation.roll].map(
            (angle) => (angle * Math.PI) / 180.0,
        );
        return new Matrix4x4d().eulerAnglesRotation(yaw, pitch, roll);
    }

    /** @returns the angle of a turn in degrees, and its axis when it is not vertical, or null when nothing turns */
    private static turnOf(rotation: Matrix4x4d): { angle: number; axis?: SpacePoint } | null {
        const turn = rotation.exportToQuaternion().normalized();
        const direction = turn.direction();
        const sine = direction.length();
        const angle = InteriorDevices.cleaned((2.0 * Math.atan2(sine, turn.magnitude()) * 180.0) / Math.PI);
        if (sine < InteriorDevices.SMALLEST_TURN || angle === 0.0) {
            return null;
        }
        const axis = direction.multiply(1.0 / sine);
        return Math.hypot(axis.x(), axis.y()) < 1.0e-7
            ? { angle: axis.z() > 0.0 ? angle : -angle }
            : { angle, axis: { x: axis.x(), y: axis.y(), z: axis.z() } };
    }

    /** The number without the noise of its last digits, which the gizmos leave */
    private static cleaned(value: number): number {
        return Number(value.toFixed(6));
    }
}
