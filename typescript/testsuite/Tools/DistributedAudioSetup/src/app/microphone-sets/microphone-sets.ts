import { Component, computed, input, output } from "@angular/core";
import type { InteriorDevices } from "../../interiors/InteriorDevices";
import type { Device } from "../../room/Device";
import type { MicrophoneSet } from "../../room/MicrophoneSet";

/** A set with its microphones, or the microphones that are in none */
interface SetGroup {
    readonly set: MicrophoneSet | null;
    readonly microphones: readonly Device[];
}

/**
The sets of virtual microphones: their names, which are edited here, and which microphones each one has. The field of
a name selects its set or its microphone in the world. The ears of a head are always its own.
*/
@Component({
    selector: "app-microphone-sets",
    templateUrl: "./microphone-sets.html",
    styleUrl: "./microphone-sets.sass",
})
export class MicrophoneSets {
    readonly devices = input.required<InteriorDevices>();
    /** A number that changes when they do */
    readonly revision = input.required<number>();
    /** The head of who walks, which is only shown, or null */
    readonly listener = input<MicrophoneSet | null>(null);
    readonly chosen = output<Device | MicrophoneSet>();

    protected readonly groups = computed<readonly SetGroup[]>(() => {
        this.revision();
        const room = this.devices().getRoom();
        const loose = room
            .getDevices()
            .filter((device) => device.getKind() === "virtualMicrophone" && room.setOf(device) === null);
        const groups: SetGroup[] = room.getSets().map((set) => ({ set, microphones: [...set.getMembers()] }));
        return loose.length > 0 ? [...groups, { set: null, microphones: loose }] : groups;
    });
    protected readonly sets = computed(() => {
        this.revision();
        return this.devices()
            .getRoom()
            .getSets()
            .filter((set) => !set.isHead());
    });
    protected readonly selected = computed(() => {
        this.revision();
        return this.devices().getRoom().getSelected();
    });

    protected choose(target: Device | MicrophoneSet): void {
        if (target !== this.selected()) {
            this.chosen.emit(target);
        }
    }

    /** Makes a set; when a microphone without one is selected, it is the first of the new set */
    protected addSet(): void {
        const loose = this.groups().find((group) => group.set === null)?.microphones ?? [];
        this.devices().addSet(loose.find((microphone) => microphone === this.selected()) ?? null);
    }

    protected ungroup(set: MicrophoneSet): void {
        this.devices().ungroup(set);
    }

    /** A name that can not be used goes back to the one before */
    protected async rename(target: Device | MicrophoneSet, field: HTMLInputElement): Promise<void> {
        await this.devices().rename(target, field.value);
        field.value = target.getName();
    }

    /** @param id the one of the set, or nothing for none */
    protected async assign(microphone: Device, field: HTMLSelectElement): Promise<void> {
        const set = this.sets().find((each) => each.getId() === field.value) ?? null;
        await this.devices().assign(microphone, set);
        field.value = this.devices().getRoom().setOf(microphone)?.getId() ?? "";
    }
}
