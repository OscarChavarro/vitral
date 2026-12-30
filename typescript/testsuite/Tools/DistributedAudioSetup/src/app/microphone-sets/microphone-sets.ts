import { Component, computed, input, output } from "@angular/core";
import type { Device } from "../../room/Device";
import type { MicrophoneSet } from "../../room/MicrophoneSet";
import type { Room } from "../../room/Room";

/** A set with its microphones, or the microphones that are in none */
interface SetGroup {
    readonly set: MicrophoneSet | null;
    readonly microphones: readonly Device[];
}

/**
The sets of virtual microphones: their names, which are edited here, and which microphones each one has. The field of
a name selects its set or its microphone in the world.
*/
@Component({
    selector: "app-microphone-sets",
    templateUrl: "./microphone-sets.html",
    styleUrl: "./microphone-sets.sass",
})
export class MicrophoneSets {
    readonly room = input.required<Room>();
    /** A number that changes when the room does */
    readonly revision = input.required<number>();
    readonly chosen = output<Device | MicrophoneSet>();
    readonly changed = output();

    protected readonly groups = computed<readonly SetGroup[]>(() => {
        this.revision();
        const room = this.room();
        const loose = room
            .getDevices()
            .filter((device) => device.getKind() === "virtualMicrophone" && room.setOf(device) === null);
        const groups: SetGroup[] = room.getSets().map((set) => ({ set, microphones: [...set.getMembers()] }));
        return loose.length > 0 ? [...groups, { set: null, microphones: loose }] : groups;
    });
    protected readonly sets = computed(() => {
        this.revision();
        return this.room().getSets().slice();
    });
    protected readonly selected = computed(() => {
        this.revision();
        return this.room().getSelected();
    });

    protected choose(target: Device | MicrophoneSet): void {
        if (target !== this.selected()) {
            this.chosen.emit(target);
        }
    }

    /** Makes a set; when a microphone without one is selected, it is the first of the new set */
    protected addSet(): void {
        const room = this.room();
        const loose = this.groups().find((group) => group.set === null)?.microphones ?? [];
        const first = loose.find((microphone) => microphone === room.getSelected());
        const set = room.addSet();
        if (first !== undefined) {
            room.assign(first, set);
        }
        this.changed.emit();
    }

    protected dissolve(set: MicrophoneSet): void {
        this.room().dissolve(set);
        this.changed.emit();
    }

    /** A name that can not be used goes back to the one before */
    protected renameSet(set: MicrophoneSet, field: HTMLInputElement): void {
        this.room().renameSet(set, field.value);
        field.value = set.getName();
        this.changed.emit();
    }

    protected renameMicrophone(microphone: Device, field: HTMLInputElement): void {
        const name = field.value.trim();
        if (name !== "") {
            microphone.setName(name);
        }
        field.value = microphone.getName();
        this.changed.emit();
    }

    /** @param index the one of the set in the room, or -1 for none */
    protected assign(microphone: Device, index: string): void {
        this.room().assign(microphone, this.sets()[Number(index)] ?? null);
        this.changed.emit();
    }
}
