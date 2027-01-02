import { TestBed, type ComponentFixture } from "@angular/core/testing";
import { beforeEach, describe, expect, it } from "vitest";
import type { InteriorDevices } from "../../interiors/InteriorDevices";
import { InteriorEditor } from "../../interiors/InteriorEditor";
import { InteriorSession } from "../../interiors/InteriorSession";
import { FakeEventSource, FakeInteriorClient, SOUNDING_INTERIOR } from "../../interiors/testBuilding";
import { DeviceModels } from "../../room/DeviceModels";
import { Room } from "../../room/Room";
import { MicrophoneSets } from "./microphone-sets";

describe("MicrophoneSets", () => {
    let fixture: ComponentFixture<MicrophoneSets>;
    let client: FakeInteriorClient;
    let editor: InteriorEditor;
    let room: Room;
    let revision = 0;

    const all = <T extends HTMLElement>(selector: string): T[] => [...fixture.nativeElement.querySelectorAll(selector)];
    const names = (): string[] => all<HTMLInputElement>("input").map((field) => field.value);
    const update = async (): Promise<void> => {
        await editor.session.settle();
        fixture.componentRef.setInput("revision", ++revision);
        await fixture.whenStable();
    };
    const change = (field: HTMLInputElement | HTMLSelectElement, value: string): void => {
        field.value = value;
        field.dispatchEvent(new Event("change"));
    };

    beforeEach(async () => {
        client = new FakeInteriorClient();
        client.interior = SOUNDING_INTERIOR;
        editor = new InteriorEditor(
            (self) => new InteriorSession(self, client, () => new FakeEventSource() as unknown as EventSource),
        );
        room = new Room(new DeviceModels());
        const devices = editor.connectRoom(room) as InteriorDevices;
        await editor.session.open("Test");
        fixture = TestBed.createComponent(MicrophoneSets);
        fixture.componentRef.setInput("devices", devices);
        fixture.componentInstance.chosen.subscribe((target) => room.select(target));
        await update();
    });

    it("shows the sets with their microphones, and the ears only in their head", () => {
        expect(names()).toEqual(["Head 1", "Left ear", "Right ear", "Array", "Near", "Far"]);
        expect(all("select")).toHaveLength(2);
        expect(all("select:first-of-type option").map((option) => option.textContent)).not.toContain("Head 1");
    });

    it("changes a name, and a name that is empty goes back", async () => {
        change(all<HTMLInputElement>("input")[0], " cabeza ");
        await update();
        expect(client.commands.at(-1)).toEqual({
            command: "element_update",
            element: "set-4",
            properties: { name: "cabeza" },
        });
        change(all<HTMLInputElement>("input")[0], "");
        await update();
        expect(names()[0]).toBe("Head 1");
        expect(client.commands).toHaveLength(1);
    });

    it("makes a set with the selected microphone, moves others and ungroups", async () => {
        all<HTMLInputElement>("input")[5].dispatchEvent(new Event("focus"));
        await update();
        expect(room.getSelected()?.getName()).toBe("Far");
        all("header button")[0].click();
        await update();
        expect(client.commands.at(-1)).toEqual({ command: "microphone_set_add", members: ["microphone-8"] });

        change(all<HTMLSelectElement>("select")[1], "set-9");
        await update();
        expect(client.commands.at(-1)).toEqual({
            command: "element_update",
            element: "set-9",
            properties: { members: ["microphone-7", "microphone-8"] },
        });
        change(all<HTMLSelectElement>("select")[0], "");
        await update();
        expect(client.commands.at(-1)).toMatchObject({ element: "set-9", properties: { members: [] } });
        all(".set button")[1].click();
        await update();
        expect(client.commands.at(-1)).toEqual({ command: "microphone_set_ungroup", element: "set-9" });
    });
});
