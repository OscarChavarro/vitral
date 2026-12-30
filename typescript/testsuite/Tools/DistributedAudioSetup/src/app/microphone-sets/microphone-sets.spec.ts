import { TestBed, type ComponentFixture } from "@angular/core/testing";
import { Vector3Dd } from "@vitral/base";
import { beforeEach, describe, expect, it } from "vitest";
import { DeviceModels } from "../../room/DeviceModels";
import { Room } from "../../room/Room";
import { MicrophoneSets } from "./microphone-sets";

describe("MicrophoneSets", () => {
    let fixture: ComponentFixture<MicrophoneSets>;
    let room: Room;
    let revision = 0;

    const all = <T extends HTMLElement>(selector: string): T[] => [...fixture.nativeElement.querySelectorAll(selector)];
    const names = (): string[] => all<HTMLInputElement>("input").map((field) => field.value);
    const update = async (): Promise<void> => {
        fixture.componentRef.setInput("revision", ++revision);
        await fixture.whenStable();
    };
    const change = (field: HTMLInputElement | HTMLSelectElement, value: string): void => {
        field.value = value;
        field.dispatchEvent(new Event("change"));
    };

    beforeEach(async () => {
        room = new Room(new DeviceModels());
        fixture = TestBed.createComponent(MicrophoneSets);
        fixture.componentRef.setInput("room", room);
        fixture.componentInstance.changed.subscribe(() => void update());
        fixture.componentInstance.chosen.subscribe((target) => {
            room.select(target);
            void update();
        });
        await update();
    });

    it("shows a head with its ears, and changes its name", async () => {
        const head = room.addHead(new Vector3Dd(1.0, 0.0, 0.0));
        await update();
        expect(names()).toEqual(["Head 1", "Left ear", "Right ear"]);
        change(all<HTMLInputElement>("input")[0], "cabeza");
        await update();
        expect(head.getName()).toBe("cabeza");
        change(all<HTMLInputElement>("input")[0], "");
        await update();
        expect(names()[0]).toBe("cabeza");
    });

    it("makes a set with the selected microphone, and takes other to it", async () => {
        const first = room.addDevice("virtualMicrophone", new Vector3Dd(1.0, 0.0, 0.0));
        const second = room.addDevice("virtualMicrophone", new Vector3Dd(2.0, 0.0, 0.0));
        room.addDevice("virtualSource", new Vector3Dd(2.0, 0.0, 0.0));
        await update();
        expect(names()).toEqual(["Microphone 1", "Microphone 2"]);
        all<HTMLInputElement>("input")[0].dispatchEvent(new Event("focus"));
        expect(room.getSelected()).toBe(first);
        all("header button")[0].click();
        await update();
        expect(names()).toEqual(["Set 1", "Microphone 1", "Microphone 2"]);
        change(all<HTMLSelectElement>("select")[1], "0");
        await update();
        expect(room.getSets()[0].getMembers()).toEqual([first, second]);
        all(".set button")[0].click();
        await update();
        expect(names()).toEqual(["Microphone 1", "Microphone 2"]);
    });
});
