import { Ray, Vector3Dd } from "@vitral/base";
import { beforeEach, describe, expect, it, vi } from "vitest";
import { InteriorEditor } from "./InteriorEditor";
import type { RadiosityJob } from "./InteriorTypes";
import type { RadiosityReader } from "./RadiosityView";
import { InteriorSession } from "./InteriorSession";
import {
    FakeEventSource,
    FakeInteriorClient,
    FURNISHED_INTERIOR,
    FURNISHED_MESH,
    LIT_INTERIOR,
    LIT_MESH,
    SOUNDING_INTERIOR,
} from "./testBuilding";

const mouse = new MouseEvent("pointermove");
const over = (x: number, y: number): Ray => new Ray(new Vector3Dd(x, y, 20.0), new Vector3Dd(0.0, 0.0, -1.0));
const keyOf = (key: string, options: KeyboardEventInit = {}): KeyboardEvent =>
    new KeyboardEvent("keydown", { key, ...options });

describe("InteriorEditor", () => {
    let client: FakeInteriorClient;
    let events: FakeEventSource;
    let editor: InteriorEditor;
    const nameOf = (id: string): string =>
        editor.session.getState()!.environment.elements.find((element) => element.id === id)!.name;
    const last = (): object | undefined => client.commands[client.commands.length - 1];
    const settle = async (): Promise<void> => {
        await editor.session.settle();
        await new Promise((resolve) => setTimeout(resolve));
    };
    const drag = async (from: [number, number], to: [number, number]): Promise<void> => {
        editor.movePointer(mouse, over(...from));
        expect(editor.pressPointer(mouse, over(...from))).toBe(true);
        editor.dragPointer(mouse, over(...to));
        editor.releasePointer(mouse, over(...to));
        await settle();
    };
    const click = async (x: number, y: number): Promise<void> => {
        editor.movePointer(mouse, over(x, y));
        if (editor.pressPointer(mouse, over(x, y))) {
            editor.releasePointer(mouse, over(x, y));
        } else {
            editor.clickPointer(mouse, over(x, y));
        }
        await settle();
    };

    beforeEach(async () => {
        client = new FakeInteriorClient();
        events = new FakeEventSource();
        editor = new InteriorEditor(
            (self) => new InteriorSession(self, client, () => events as unknown as EventSource),
        );
        await editor.loadGui();
        editor.session.connect();
        events.send("connected");
        await editor.session.open("Test");
        await settle();
    });

    it("has a name, a picture and its own key for each button", async () => {
        const commands = (await editor.loadGui()).getCommandList();
        const keys = commands.map((command) => command.getShortcut()).filter((key) => key !== null);
        expect(new Set(keys).size).toBe(keys.length);
        for (const command of commands) {
            expect(command.getName()).not.toBe("");
            const hasKey =
                /^(sound|view|material|furniture)[-:]/.test(command.getId()!) || command.getShortcut() !== null;
            expect(hasKey, command.getId()!).toBe(true);
            expect(command.getIconOutline() !== null || command.getIcon() !== null, command.getId()!).toBe(true);
        }
    });

    it("has no tools without an environment", async () => {
        const empty = new InteriorEditor(
            (self) => new InteriorSession(self, client, () => new FakeEventSource() as unknown as EventSource),
        );
        await empty.loadGui();
        expect(empty.isActive()).toBe(false);
        expect(empty.executeCommand("tool-room")).toBe(false);
        expect(empty.getNotice()?.isError).toBe(true);
    });

    it("puts a room with a drag, and with a click one of the typed size", async () => {
        await drag([6.0, 1.0], [9.0, 5.0]);
        expect(last()).toMatchObject({ command: "room_add", x: 6.0, y: 1.0, sizeX: 3.0, sizeY: 4.0, snap: true });
        editor.setField("sizeX", 2.0);
        await click(10.0, 2.5);
        expect(last()).toMatchObject({ command: "room_add", x: 9.0, sizeX: 2.0, sizeY: 5.0 });
    });

    it("tells with names why a place is not possible", async () => {
        client.refusal = "room_add";
        editor.movePointer(mouse, over(2.0, 2.0));
        await settle();
        expect(editor.isHintAProblem()).toBe(true);
        expect(editor.getHint()).toBe("Office and the new room overlap");
    });

    it("makes a corridor with clicks, and keeps its points when it is refused", async () => {
        editor.processKey(keyOf("c"));
        expect(editor.getToolName()).toBe("corridor");
        client.refusal = "corridor_add";
        await click(6.0, 1.0);
        await click(6.0, 4.0);
        editor.processKey(keyOf("Enter"));
        await settle();
        expect(client.commands).toHaveLength(0);
        client.refusal = null;
        editor.processKey(keyOf("Enter"));
        await settle();
        expect(last()).toMatchObject({
            command: "corridor_add",
            axis: [
                { x: 6.0, y: 1.0 },
                { x: 6.0, y: 4.0 },
            ],
        });
    });

    it("puts a window in the wall that is near", async () => {
        editor.executeCommand("tool-window");
        await click(3.8, 2.5);
        expect(last()).toMatchObject({ command: "opening_add", kind: "window", host: "room-1", surface: "wall-2" });
    });

    it("moves a wall that is cut, selects a door and removes it", async () => {
        editor.executeCommand("camera-plan");
        editor.executeCommand("hand");
        await drag([4.07, 2.5], [5.07, 2.5]);
        expect(last()).toMatchObject({ command: "wall_move", element: "room-1", surface: "wall-2" });
        await click(1.5, -0.07);
        expect(editor.getSelected()?.id).toBe("opening-2");
        expect(editor.getFields().map(({ id }) => id)).toEqual(["name", "distance", "width", "height", "open"]);
        editor.setField("open", false);
        await settle();
        expect(last()).toMatchObject({ command: "element_update", properties: { open: false } });
        editor.processKey(keyOf("Delete"));
        await settle();
        expect(last()).toEqual({ command: "element_remove", element: "opening-2" });
    });

    it("paints with the material that is chosen", async () => {
        expect(editor.executeCommand("material:wood")).toBe(true);
        expect(editor.getToolName()).toBe("paint");
        await click(2.0, 2.5);
        expect(last()).toMatchObject({ command: "surface_set_material", surface: "floor", material: "wood" });
    });

    it("undoes and redoes only when there is something", async () => {
        expect(editor.processKey(keyOf("z", { ctrlKey: true }))).toBe(false);
        await drag([6.0, 1.0], [9.0, 5.0]);
        expect(editor.processKey(keyOf("z", { ctrlKey: true }))).toBe(true);
        await settle();
        expect(client.actions).toEqual(["undo"]);
    });

    it("leaves the gesture first and then the tool", async () => {
        editor.executeCommand("tool-polygon");
        await click(6.0, 1.0);
        editor.processKey(keyOf("Escape"));
        expect(editor.getToolName()).toBe("polygon");
        editor.processKey(keyOf("Escape"));
        expect(editor.getToolName()).toBe("hand");
    });

    it("gives the pointer to the devices in the mode of sound", () => {
        const host = { chooseSoundTool: vi.fn(), removeSelectedDevice: vi.fn(), download: vi.fn() };
        editor.setHost(host);
        editor.executeCommand("mode-sound");
        expect(editor.isActive()).toBe(false);
        editor.executeCommand("sound-head");
        expect(host.chooseSoundTool).toHaveBeenLastCalledWith("head");
        editor.executeCommand("remove");
        expect(host.removeSelectedDevice).toHaveBeenCalledOnce();
    });

    it("knows when the backend is lost", async () => {
        expect(editor.session.isReady()).toBe(true);
        events.send("error");
        expect(editor.session.isReady()).toBe(false);
        events.send("connected");
        await settle();
        expect(editor.session.isReady()).toBe(true);
        editor.session.close();
        expect(events.isClosed).toBe(true);
    });

    describe("with the lights", () => {
        const downloads: string[] = [];

        beforeEach(async () => {
            client.interior = LIT_INTERIOR;
            client.mesh = LIT_MESH;
            await editor.session.open("Test");
            await settle();
            downloads.length = 0;
            editor.setHost({
                chooseSoundTool: () => undefined,
                removeSelectedDevice: () => undefined,
                download: (address, fileName) => downloads.push(address, fileName),
            });
            expect(editor.executeCommand("mode-light")).toBe(true);
        });

        it("puts a ceiling panel and a lamp with the typed values", async () => {
            expect(editor.getToolName()).toBe("ceilingPanel");
            editor.setField("panelSizeX", 0.6);
            editor.setField("lightColor", "#ff0000");
            expect(editor.processKey(keyOf("q"))).toBe(true);
            await click(1.0, 4.0);
            expect(last()).toMatchObject({
                command: "light_add",
                kind: "ceilingPanel",
                position: { x: 1.0, y: 4.0, z: 0.0 },
                yaw: 90.0,
                sizeX: 0.6,
                sizeY: 0.6,
                color: { red: 1.0, green: 0.0, blue: 0.0 },
                emittance: 100.0,
            });
            editor.executeCommand("light-lamp");
            await click(1.0, 4.0);
            expect(last()).toMatchObject({ kind: "lamp", position: { x: 1.0, y: 4.0, z: 2.0 } });
        });

        it("gives the light of the day to a window once", async () => {
            editor.executeCommand("light-daylight");
            await click(3.0, -0.05);
            expect(client.commands).toHaveLength(0);
            expect(editor.getHint()).toContain("already has");

            client.interior = {
                ...LIT_INTERIOR,
                elements: LIT_INTERIOR.elements.filter((element) => element.id !== "light-5"),
            };
            await editor.session.open("Test");
            await settle();
            await click(3.0, -0.05);
            expect(last()).toMatchObject({ kind: "daylight", window: "opening-3", emittance: 50.0 });
            await click(1.5, -0.05);
            expect(client.commands).toHaveLength(1);
        });

        it("selects, moves and removes only the lights", async () => {
            editor.executeCommand("hand");
            await click(1.0, 1.0);
            expect(editor.getSelected()).toBeNull();
            await click(3.0, -0.05);
            expect(editor.getSelected()?.id).toBe("light-5");
            expect(editor.getFields().map((field) => field.id)).toEqual(["name", "emittance", "color"]);
            await drag([2.0, 2.5], [3.0, 3.0]);
            expect(last()).toMatchObject({ command: "element_move", element: "light-4", offsetX: 1.0, offsetY: 0.5 });
            editor.setField("height", 1.5);
            await settle();
            expect(last()).toMatchObject({ properties: { position: { x: 2.0, y: 2.5, z: 1.5 } } });

            const { length } = client.commands;
            editor.executeCommand("remove");
            await click(1.0, 1.0);
            expect(client.commands).toHaveLength(length);
            await click(2.0, 2.5);
            expect(last()).toEqual({ command: "element_remove", element: "light-4" });
        });

        it("builds under the lamps, and goes back to the tool of each mode", async () => {
            editor.executeCommand("light-lamp");
            editor.executeCommand("mode-build");
            expect(editor.getToolName()).toBe("room");
            editor.executeCommand("hand");
            await click(2.0, 2.5);
            expect(editor.getSelected()?.id).toBe("room-1");
            editor.executeCommand("mode-light");
            expect(editor.getToolName()).toBe("lamp");
            expect(editor.getSelected()).toBeNull();
        });

        it("gives the model to the user, or says why there is none", async () => {
            editor.executeCommand("export-mgf");
            await settle();
            expect(downloads).toEqual(["/interiors/environments/Test/files/scene.mgf", "Test.mgf"]);
            expect(editor.getNotice()).toEqual({ text: "Test.mgf has 12 faces and 1 light", isError: false });
            client.refusal = "export";
            editor.executeCommand("export-mgf");
            await settle();
            expect(downloads).toHaveLength(2);
            expect(editor.getNotice()?.isError).toBe(true);
        });
    });

    describe("with the furniture", () => {
        beforeEach(async () => {
            client.interior = FURNISHED_INTERIOR;
            client.mesh = FURNISHED_MESH;
            await editor.session.open("Test");
            await settle();
            expect(editor.executeCommand("mode-furnish")).toBe(true);
        });

        it("puts a piece with its sizes and its turn", async () => {
            expect(editor.executeCommand("furniture:stool")).toBe(true);
            expect(editor.getFields().map(({ id }) => id)).toEqual(["size:width", "size:height", "furnitureYaw"]);
            editor.setField("size:width", 0.6);
            editor.setField("size:height", 0.4);
            editor.processKey(keyOf("q"));
            editor.processKey(keyOf("Q", { shiftKey: true }));
            await click(1.0, 4.0);
            expect(last()).toEqual({
                command: "furniture_add",
                kind: "stool",
                position: { x: 1.0, y: 4.0, z: 0.0 },
                yaw: 105.0,
                parameters: { width: 0.6 },
                snap: true,
            });
        });

        it("hangs a piece from a wall at its usual height, without a turn", async () => {
            editor.executeCommand("furniture:board");
            expect(editor.getFields().map(({ id }) => id)).toContain("furnitureElevation");
            await click(3.8, 2.5);
            expect(last()).toMatchObject({ kind: "board", position: { x: 3.8, y: 2.5, z: 0.9 } });
            expect(last()).not.toHaveProperty("yaw");
        });

        it("draws the piece and says why when it can not be there", async () => {
            client.refusal = "furniture_add";
            editor.movePointer(mouse, over(2.0, 2.5));
            await settle();
            expect(editor.isHintAProblem()).toBe(true);
        });

        it("selects, moves, turns and changes only the furniture", async () => {
            editor.executeCommand("hand");
            await click(1.0, 1.0);
            expect(editor.getSelected()).toBeNull();
            await drag([2.0, 2.5], [3.0, 3.0]);
            expect(last()).toMatchObject({ command: "element_move", element: "furniture-6", offsetX: 1.0 });
            expect(editor.getSelected()?.id).toBe("furniture-6");
            editor.processKey(keyOf("e"));
            await settle();
            expect(last()).toEqual({ command: "element_turn", element: "furniture-6", angle: -90.0 });

            const fields = editor.getFields();
            expect(fields.map(({ id }) => id)).toEqual([
                "name",
                "size:width",
                "size:height",
                "yaw",
                "material:top",
                "material:legs",
                "acoustic",
            ]);
            expect(fields[2]).toMatchObject({ value: 0.5, smallest: 0.2, largest: 1.0 });
            expect(fields[4].options![0]).toEqual(["", "Usual: Wood"]);
            expect(fields[5].value).toBe("wood");
            editor.setField("size:width", 0.8);
            await settle();
            expect(last()).toMatchObject({ properties: { parameters: { width: 0.8, height: 0.5 } } });
            editor.setField("material:legs", "");
            await settle();
            expect(last()).toEqual({ command: "surface_clear", element: "furniture-6", surface: "legs" });
        });

        it("is not in the way of who builds, but it can be painted", async () => {
            editor.executeCommand("mode-build");
            editor.executeCommand("hand");
            await click(2.0, 2.5);
            expect(editor.getSelected()?.id).toBe("room-1");
            editor.executeCommand("material:plaster");
            await click(2.0, 2.5);
            expect(last()).toMatchObject({ command: "surface_set_material", element: "furniture-6", surface: "top" });
        });

        it("puts a desk lamp on what is under the pointer", async () => {
            editor.executeCommand("light-deskLamp");
            editor.executeCommand("walls-up");
            const slanted = new Ray(new Vector3Dd(2.0, 1.0, 2.0), new Vector3Dd(0.0, 1.5, -1.5).normalized());
            editor.movePointer(mouse, slanted);
            editor.clickPointer(mouse, slanted);
            await settle();
            expect(last()).toMatchObject({ kind: "deskLamp", position: { x: 2.0, y: 2.5, z: 0.0 }, emittance: 300.0 });
        });
    });

    describe("with the space divided in cells", () => {
        const divide = async (): Promise<void> => {
            editor.executeCommand("mode-analyze");
            editor.executeCommand("cells-divide");
            await settle();
        };

        it("divides it with what was chosen, says what it has, and shows it", async () => {
            editor.executeCommand("mode-analyze");
            expect(editor.executeCommand("view-cells")).toBe(false);
            expect(editor.getCells()).toBeNull();

            await divide();
            expect(client.divisions).toEqual([{ walls: false, furniture: true }]);
            expect(editor.getActiveCommand()!.getId()).toBe("view-cells");
            expect(editor.getNotice()).toEqual({ text: "1 polygons gave 3 cells in 4 ms", isError: false });
            expect(editor.getCells()!.getSummary()).toBe("1 polygons, 2 nodes, 2 levels, 3 cells: air 2, outside 1");
            expect(editor.getCells()!.getLayout()!.getNumberOfBoxes()).toBe(5);

            editor.setField("walls", true);
            await divide();
            expect(client.divisions[1]).toEqual({ walls: true, furniture: true });
        });

        it("selects the cell of a click on the floor, and forgets it with Escape", async () => {
            await divide();
            expect(editor.isActive()).toBe(true);
            await click(1.0, 1.0);
            expect(editor.getCells()!.getSelected()).toEqual({ isLeaf: true, index: 2 });
            expect(editor.getHint()).toBe("Cell 2: air, 24.00 m³, with surfaces of " + nameOf("room-1"));
            await click(50.0, 1.0);
            expect(editor.getCells()!.getSelected()).toBeNull();
            await click(5.0, 1.0);
            expect(editor.getCells()!.getSelected()).toEqual({ isLeaf: true, index: 0 });
            expect(editor.processKey(keyOf("Escape"))).toBe(true);
            expect(editor.getCells()!.getSelected()).toBeNull();
            // The pointer changes nothing of the building
            expect(client.commands).toEqual([]);
        });

        it("finds the cell of a source, and tells the plane of a node", async () => {
            client.interior = SOUNDING_INTERIOR;
            await editor.session.open("Test");
            await divide();
            editor.setField("place", "microphone-7");
            expect(editor.getCells()!.getSelected()).toEqual({ isLeaf: true, index: 2 });
            expect(editor.getFields().find(({ id }) => id === "place")!.value).toBe("microphone-7");

            editor.getCells()!.select({ isLeaf: false, index: 1 });
            expect(editor.getHint()).toBe("Node 1: the plane y = 3");
            expect(editor.getFields().find(({ id }) => id === "place")!.value).toBe("");
        });

        it("shows all the cells in place of the building until one is selected", async () => {
            await divide();
            const cells = editor.getCells()!;
            expect(cells.hidesBuilding()).toBe(false);
            editor.setField("cells", "all");
            expect(cells.hidesBuilding()).toBe(true);
            expect(editor.getFields().map(({ id }) => id)).toEqual(["cells", "kind", "gap", "walls", "furniture"]);
            cells.select({ isLeaf: false, index: 0 });
            expect(cells.hidesBuilding()).toBe(false);
        });

        it("says that they are old after a change, and reads the next ones", async () => {
            await divide();
            client.files = [{ file: "bsp.json", hash: "b1", isStale: true }];
            await editor.session.execute({ command: "room_add" });
            await settle();
            expect(editor.isHintAProblem()).toBe(true);
            expect(editor.getHint()).toContain("before its last changes");
            expect(client.readFiles).toEqual(["bsp.json"]);

            client.files = [{ file: "bsp.json", hash: "b2", isStale: false }];
            events.send("file", { name: "Test", file: client.files[0] });
            await settle();
            expect(client.readFiles).toEqual(["bsp.json", "bsp.json"]);
            expect(editor.isHintAProblem()).toBe(false);
        });

        it("tells why there are none", async () => {
            client.refusal = "bsp";
            await divide();
            expect(editor.getNotice()).toMatchObject({ isError: true });
            expect(editor.getCells()).toBeNull();

            client.refusal = null;
            client.division = {};
            await divide();
            expect(editor.getNotice()!.text).toContain("The cells were not read");
            expect(editor.getCells()!.getSpace()).toBeNull();
        });
    });

    describe("with the radiosity", () => {
        const FILE = { file: "radiosity.wrl", hash: "1", isStale: false };
        const read = vi.fn<RadiosityReader>();

        beforeEach(async () => {
            read.mockReset();
            read.mockResolvedValue({
                positions: new Float32Array([1.0, 1.0, 0.0, 2.0, 1.0, 0.0, 2.0, 2.0, 0.0]),
                colors: new Uint8Array(12),
                indexes: new Uint32Array([0, 1, 2]),
            });
            editor = new InteriorEditor(
                (self) => new InteriorSession(self, client, () => events as unknown as EventSource),
                read,
            );
            await editor.loadGui();
            editor.session.connect();
            await editor.session.open("Test");
            await settle();
            editor.executeCommand("mode-analyze");
        });

        const sendJob = (change: Partial<RadiosityJob>): void => events.send("job", { ...client.jobs[0], ...change });

        it("computes it with what was chosen, tells how it goes, and shows it at the end", async () => {
            expect(editor.executeCommand("view-radiosity")).toBe(false);
            editor.setField("quality", "final");
            editor.setField("device", "cpu");
            editor.executeCommand("radiosity-compute");
            await settle();
            expect(client.jobs[0]).toMatchObject({ name: "Test", quality: "final", device: "cpu" });
            expect(editor.getHint()).toContain("waits");
            expect(editor.executeCommand("radiosity-compute")).toBe(false);

            sendJob({ state: "running", iteration: 3 });
            expect(editor.getHint()).toBe("Computing the radiosity: step 3 of 6");

            events.send("file", { name: "Test", file: FILE });
            sendJob({ state: "done", iteration: 6 });
            expect(editor.getHint()).toBe("Reading the radiosity");
            await settle();
            expect(editor.getActiveCommand()!.getId()).toBe("view-radiosity");
            expect(editor.getHint()).toContain("as it is now");
            expect(client.readFiles).toEqual(["radiosity.wrl"]);
        });

        it("says that it is old after a change, and does not read it again", async () => {
            client.files = [FILE];
            await editor.session.open("Test");
            await settle();
            editor.executeCommand("view-radiosity");
            await settle();
            expect(editor.isHintAProblem()).toBe(false);

            client.files = [{ ...FILE, isStale: true }];
            await editor.session.execute({ command: "room_add" });
            await settle();
            expect(editor.isHintAProblem()).toBe(true);
            expect(editor.getHint()).toContain("before its last changes");
            expect(read).toHaveBeenCalledTimes(1);

            client.files = [{ ...FILE, hash: "2" }];
            events.send("file", { name: "Test", file: client.files[0] });
            await settle();
            expect(read).toHaveBeenCalledTimes(2);
            expect(editor.isHintAProblem()).toBe(false);
        });

        it("stops it", async () => {
            expect(editor.executeCommand("radiosity-cancel")).toBe(false);
            editor.executeCommand("radiosity-compute");
            await settle();
            expect(editor.executeCommand("radiosity-cancel")).toBe(true);
            await settle();
            expect(client.jobs[0].state).toBe("canceled");
            expect(editor.executeCommand("radiosity-compute")).toBe(true);
        });

        it("tells why there is none", async () => {
            client.refusal = "radiosity";
            editor.executeCommand("radiosity-compute");
            await settle();
            expect(editor.getNotice()).toMatchObject({ isError: true });
            expect(editor.getNotice()!.text).toContain("no light");

            client.refusal = null;
            editor.executeCommand("radiosity-compute");
            await settle();
            sendJob({ state: "failed", message: "rpk failed: --gpu: there is no usable Vulkan 1.4 device" });
            expect(editor.getNotice()!.text).toContain("no usable Vulkan 1.4 device. The CPU can compute it");
            expect(editor.getActiveCommand()!.getId()).toBe("view-materials");
        });

        it("finds the calculation that runs when the page is opened", async () => {
            client.jobs = [
                {
                    id: "radiosity-9",
                    name: "Test",
                    quality: "draft",
                    device: "gpu",
                    state: "running",
                    iteration: 2,
                    iterations: 6,
                },
            ];
            await editor.session.open("Test");
            expect(editor.getHint()).toContain("step 2 of 6");
            sendJob({ state: "done" });
            expect(editor.getActiveCommand()!.getId()).toBe("view-materials");
        });
    });
});
