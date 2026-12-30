import { TestBed, type ComponentFixture } from "@angular/core/testing";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";
import type { SoundEntry } from "../../sounds/SoundEntry";
import { SetupState } from "../setup-state";
import { SoundTree } from "./sound-tree";

const FOLDERS: Record<string, SoundEntry[]> = {
    "": [
        { name: "effects", path: "effects", isFolder: true, size: 0 },
        { name: "empty", path: "empty", isFolder: true, size: 0 },
        { name: "tone.wav", path: "tone.wav", isFolder: false, size: 10 },
    ],
    effects: [{ name: "bell.mp3", path: "effects/bell.mp3", isFolder: false, size: 20 }],
    empty: [],
};

describe("SoundTree", () => {
    let fixture: ComponentFixture<SoundTree>;
    let state: SetupState;
    const fetchFolder = vi.fn((url: string) => {
        const path = new URL(url, "http://localhost").searchParams.get("path")!;
        return Promise.resolve(new Response(JSON.stringify(FOLDERS[path])));
    });

    const rows = (): HTMLElement[] => [...fixture.nativeElement.querySelectorAll(".row")];
    const names = (): string[] => rows().map((row) => row.querySelector(".name")!.textContent!);
    const settle = async (): Promise<void> => {
        await new Promise((resolve) => setTimeout(resolve));
        await fixture.whenStable();
    };

    beforeEach(async () => {
        fetchFolder.mockClear();
        vi.stubGlobal("fetch", fetchFolder);
        state = TestBed.inject(SetupState);
        fixture = TestBed.createComponent(SoundTree);
        await settle();
    });

    afterEach(() => vi.unstubAllGlobals());

    it("reads a folder the first time that it is opened", async () => {
        expect(names()).toEqual(["/", "effects", "empty", "tone.wav"]);
        rows()[1].click();
        await settle();
        expect(names()).toEqual(["/", "effects", "bell.mp3", "empty", "tone.wav"]);
        rows()[1].click();
        await settle();
        expect(names()).toEqual(["/", "effects", "empty", "tone.wav"]);
        rows()[1].click();
        await settle();
        expect(fetchFolder).toHaveBeenCalledTimes(2);
        expect(state.soundRequest()).toBeNull();
    });

    it("shows the root as a folder that can be closed", async () => {
        rows()[0].click();
        await settle();
        expect(names()).toEqual(["/"]);
    });

    it("says that a folder has no sounds", async () => {
        rows()[2].click();
        await settle();
        expect(fixture.nativeElement.textContent).toContain("No sounds");
    });

    it("asks for the sound of a click, and only sounds can be dragged", async () => {
        rows()[3].click();
        await settle();
        expect(state.soundRequest()).toEqual({ sound: FOLDERS[""][2], deviceName: null });
        expect(rows()[3].classList).toContain("selected");
        expect(rows().map((row) => row.getAttribute("draggable"))).toEqual([null, null, null, "true"]);
    });
});
