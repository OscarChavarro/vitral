import { describe, expect, it } from "vitest";
import { Widget } from "vsdk/toolkit/gui/widget/Widget.js";
import type { WidgetCatalog } from "vsdk/toolkit/gui/widget/WidgetCatalog.js";
import type { WidgetModePanel } from "vsdk/toolkit/gui/widget/WidgetModePanel.js";
import { GuiPersistence, type GuiPersistenceImageReader } from "vsdk/toolkit/io/gui/GuiPersistence.js";

const reader: GuiPersistenceImageReader = {
    importRGBA: () => Promise.reject(new Error("no images")),
    importRGB: () => Promise.reject(new Error("no images")),
};

const DEFINITION = {
    commands: [
        { id: "build", name: "Build", iconOutline: "M0 0h24", shortcut: "1" },
        { id: "sound", name: "Sound" },
        { id: "light", name: "Light", disabledReason: "There are no lights" },
        ...["a", "b", "c", "d", "e"].map((id) => ({ id, name: id.toUpperCase() })),
    ],
    buttonGroups: [{ name: "TOOLS", commands: ["a"] }],
    catalogs: [
        {
            name: "PIECES",
            pageSize: 2,
            categories: [
                { id: "first", name: "First", commands: ["a", "b", "c"] },
                { id: "second", commands: ["d", "missing", "e"] },
            ],
        },
    ],
    modePanels: [
        {
            name: "MODES",
            modes: [
                { command: "light" },
                { command: "build", buttonGroups: ["TOOLS"], catalog: "PIECES" },
                { command: "sound" },
                { command: "missing" },
            ],
        },
    ],
};

const load = (): Promise<Widget> => GuiPersistence.importAquynzaGui(JSON.stringify(DEFINITION), "", reader);
const idsOf = (catalog: WidgetCatalog): (string | null)[] => catalog.getPageItems().map((item) => item.getId());

describe("WidgetCatalogTest", () => {
    it("given_aDefinition_when_imported_then_commandsHaveTheirState", async () => {
        const gui = await load();

        const build = gui.getCommandByName("build")!;
        const light = gui.getCommandByName("light")!;
        expect([build.getIconOutline(), build.getShortcut(), build.isEnabled()]).toEqual(["M0 0h24", "1", true]);
        expect([light.getShortcut(), light.isEnabled()]).toEqual([null, false]);
        expect(light.getDisabledReason()).toBe("There are no lights");
    });

    it("given_aCatalog_when_pagesTurn_then_theyStayInsideTheCategory", async () => {
        const catalog = (await load()).getCatalog("PIECES")!;

        expect([catalog.getPageCount(), idsOf(catalog)]).toEqual([2, ["a", "b"]]);
        catalog.turnPage(5);
        expect([catalog.getPage(), idsOf(catalog)]).toEqual([1, ["c"]]);
        catalog.setPageSize(1);
        expect([catalog.getPage(), idsOf(catalog)]).toEqual([2, ["c"]]);
        catalog.turnPage(-9);
        expect(catalog.getPage()).toBe(0);
        expect(catalog.setCurrentCategory("second")).toBe(true);
        expect(idsOf(catalog)).toEqual(["d"]);
        expect(catalog.setCurrentCategory("third")).toBe(false);
        expect(catalog.getCurrentCategory()!.getName()).toBe("second");
    });

    it("given_aCatalog_when_anItemIsChosen_then_itIsTheOnlyActiveOneAndIsShown", async () => {
        const gui = await load();
        const catalog = gui.getCatalog("PIECES")!;
        catalog.chooseItem("a");

        expect(catalog.chooseItem("c")).toBe(true);
        expect(catalog.getChosenItem()!.getId()).toBe("c");
        expect(gui.getCommandByName("a")!.isActive()).toBe(false);
        expect(catalog.getPage()).toBe(1);
        gui.getCommandByName("d")!.setDisabledReason("Not now");
        expect([catalog.chooseItem("d"), catalog.chooseItem("missing")]).toEqual([false, false]);
        expect(catalog.getChosenItem()!.getId()).toBe("c");
        catalog.chooseItem(null);
        expect(catalog.getChosenItem()).toBeNull();
    });

    it("given_aModePanel_when_theModeChanges_then_oneIsActiveAndNoneIsDisabled", async () => {
        const gui = await load();
        const panel: WidgetModePanel = gui.getModePanel("MODES")!;
        const active = (): string | null => panel.getActiveMode()!.getCommand().getId();

        expect(panel.getModes()).toHaveLength(3);
        expect(active()).toBe("build");
        expect(panel.getActiveMode()!.getButtonGroupNames()).toEqual(["TOOLS"]);
        expect(panel.getActiveMode()!.getCatalogName()).toBe("PIECES");
        expect(panel.setActiveMode("light")).toBe(false);
        expect(panel.setActiveMode("sound")).toBe(true);
        expect([active(), gui.getCommandByName("build")!.isActive()]).toEqual(["sound", false]);
    });

    it("given_noDefinition_when_asked_then_thereAreNone", () => {
        const gui = new Widget();

        expect([gui.getCatalog("PIECES"), gui.getModePanel("MODES")]).toEqual([null, null]);
    });
});
