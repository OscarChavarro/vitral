import {
    Camera,
    ColorRgb,
    GuiPersistence,
    RGBAImageUncompressed,
    WidgetCommand,
    type CameraController,
    type Ray,
    type Widget,
} from "@vitral/base";
import type { MicrophoneSet } from "../room/MicrophoneSet";
import type { Room } from "../room/Room";
import type { RoomEdits } from "../room/RoomEdits";
import type { WorldLayer, WorldLayerLabel } from "../room/WorldLayer";
import { BuildingCameraController, type BuildingCameraMode } from "./BuildingCameraController";
import { BuildingScene, type PickedKinds, type SurfaceColor, type WallView } from "./BuildingScene";
import { CellView } from "./CellView";
import { CommandPreview } from "./CommandPreview";
import { ElementFields, type PropertyField, type SoundPlacingTool, type ValuedTool } from "./ElementFields";
import interiorBar from "./interiorBar.json";
import type { CommandResult, InteriorCommand, InteriorElement, InteriorMaterial, RadiosityJob } from "./InteriorTypes";
import { FurnitureCatalog } from "./FurnitureCatalog";
import { FurnitureIcon } from "./FurnitureIcon";
import { InteriorClient } from "./InteriorClient";
import { WalkingHead } from "./WalkingHead";
import { InteriorDevices } from "./InteriorDevices";
import { InteriorSession } from "./InteriorSession";
import { RadiosityView, type RadiosityReader } from "./RadiosityView";
import { BuildTool, ToolPointer, type EditSubject, type ToolContext, type ToolValues } from "./tools/BuildTool";
import { DaylightTool } from "./tools/DaylightTool";
import { FurnitureTool } from "./tools/FurnitureTool";
import { HandTool } from "./tools/HandTool";
import { LightTool } from "./tools/LightTool";
import { OpeningTool } from "./tools/OpeningTool";
import { PaintTool } from "./tools/PaintTool";
import { PartitionTool } from "./tools/PartitionTool";
import { PathTool } from "./tools/PathTool";
import { RemoveTool } from "./tools/RemoveTool";
import { RoomTool } from "./tools/RoomTool";
import { WebGLBuildingRenderer } from "./WebGLBuildingRenderer";

/** What the views show: the building with some colors, or the cells of its space */
type ViewName = SurfaceColor | "cells";

export type BuildToolName = ValuedTool | "furniture" | "hand" | "remove" | "paint";

/** What the bar changes out of the building */
export interface InteriorEditorHost {
    /** The id of a tool of sound, without its prefix */
    chooseSoundTool(tool: string): void;
    removeSelectedDevice(): void;
    /** Gives a file to the user */
    download(address: string, fileName: string): void;
}

export interface EditorNotice {
    readonly text: string;
    readonly isError: boolean;
}

/**
The building of the virtual world while it is edited: the environment that is open, the tool in use, the camera and the
view, and the bar with its commands (`interiorBar.json`).

It is a layer of `RoomView`, which gives it the pointer while its tools are in use. Each change calls the listeners of
`addListener`.
*/
export class InteriorEditor implements WorldLayer {
    private static readonly RED_BACKGROUND = new ColorRgb(0.5, 0.5, 0.5);
    private static readonly RED_SOURCE = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly MATERIAL_PREFIX = "material:";
    private static readonly LIGHT_TOOLS: readonly BuildToolName[] = [
        "ceilingPanel",
        "lamp",
        "hangingLamp",
        "deskLamp",
        "daylight",
    ];
    /** The tools of sound that put something */
    private static readonly PLACING_TOOLS: readonly SoundPlacingTool[] = ["virtualSource", "virtualMicrophone", "head"];
    private static readonly FURNITURE_PREFIX = "furniture:";
    /** What each mode edits */
    private static readonly SUBJECTS: Readonly<Record<string, EditSubject>> = {
        "mode-build": "building",
        "mode-furnish": "furniture",
        "mode-light": "lights",
    };
    private static readonly SWATCH_SIZE = 20;
    private static readonly NO_ENVIRONMENT = "Open an environment first";
    private static readonly NO_RADIOSITY = "There is no radiosity of this environment yet: compute it";
    private static readonly NO_CELLS = "The space of this environment is not divided yet: divide it";
    private static readonly WALKING = "Leave the walk to build";
    /** The step of the gestures in each zoom: the largest half height of the view where it is used */
    private static readonly STEPS: readonly (readonly [number, number])[] = [
        [4.0, 0.05],
        [8.0, 0.1],
        [20.0, 0.25],
        [Number.POSITIVE_INFINITY, 0.5],
    ];

    public readonly session: InteriorSession;
    private readonly cameraController = new BuildingCameraController(new Camera());
    private readonly walkingHead = new WalkingHead();
    private readonly radiosity: RadiosityView;
    private readonly cells: CellView;
    private readonly renderer = new WebGLBuildingRenderer();
    private readonly listeners: (() => void)[] = [];
    private readonly preview: CommandPreview;
    private readonly tools: Readonly<Record<BuildToolName, BuildTool>>;
    private readonly values: ToolValues = {
        sizeX: 4.0,
        sizeY: 5.0,
        roomHeight: 2.7,
        corridorWidth: 1.6,
        corridorHeight: 2.7,
        partitionThickness: 0.1,
        partitionHeight: 0.0,
        doorWidth: 0.9,
        doorHeight: 2.1,
        isDoorOpen: true,
        windowWidth: 1.2,
        windowHeight: 1.2,
        windowSill: 0.9,
        passageWidth: 1.2,
        passageHeight: 2.1,
        material: "",
        panelSizeX: 1.2,
        panelSizeY: 0.6,
        lampSizeX: 0.4,
        lampSizeY: 0.4,
        lampHeight: 2.0,
        lightYaw: 0.0,
        lightEmittance: 100.0,
        lightColor: "#ffffff",
        hangingLampHeight: 1.8,
        deskLampSizeX: 0.2,
        deskLampSizeY: 0.2,
        deskLampEmittance: 300.0,
        daylightEmittance: 50.0,
        daylightColor: "#e6f0ff",
        furnitureKind: "",
        furnitureSizes: {},
        furnitureYaw: 0.0,
        furnitureElevation: 0.0,
        sourceHeight: 1.5,
        microphoneHeight: 1.6,
        headHeight: 1.6,
        soundYaw: 0.0,
    };
    private gui: Widget | null = null;
    private host: InteriorEditorHost | null = null;
    private scene: BuildingScene | null = null;
    private sceneName: string | null = null;
    /** The tool in use of each mode */
    private readonly toolNames: Record<EditSubject, BuildToolName> = {
        building: "room",
        furniture: "furniture",
        lights: "ceilingPanel",
    };
    private shownCatalog: FurnitureCatalog | null = null;
    private soundTool = "select";
    /** Null until the view has a room for them */
    private devices: InteriorDevices | null = null;
    private selectedId: string | null = null;
    private walls: WallView = "cutaway";
    private coloring: ViewName = "materials";
    private notice: EditorNotice | null = null;
    /** The press was for the tool, and so is the drag */
    private isDragging = false;

    public constructor(
        createSession: (listener: InteriorEditor) => InteriorSession = (self) => new InteriorSession(self),
        readRadiosity?: RadiosityReader,
    ) {
        this.session = createSession(this);
        this.radiosity = new RadiosityView(
            this.session,
            () => this.changed(),
            (message) => this.reportNotice(message, true),
            readRadiosity,
        );
        this.cells = new CellView(
            this.session,
            () => this.changed(),
            (message, isError) => this.reportNotice(message, isError),
            () => (this.notice = null),
        );
        this.preview = new CommandPreview(
            (command) => this.session.check(command),
            () => this.changed(),
        );
        const context: ToolContext = {
            values: this.values,
            preview: this.preview,
            getScene: () => this.scene,
            getSubject: () => this.getSubject() ?? "building",
            getCatalog: () => this.session.getCatalog(),
            getSelected: () => this.getSelected(),
            select: (id) => this.select(id),
            execute: (command) => this.execute(command),
        };
        this.tools = {
            hand: new HandTool(context),
            remove: new RemoveTool(context),
            paint: new PaintTool(context),
            room: new RoomTool(context),
            polygon: new PathTool(context, true),
            corridor: new PathTool(context, false),
            partition: new PartitionTool(context),
            door: new OpeningTool(context, "door"),
            window: new OpeningTool(context, "window"),
            passage: new OpeningTool(context, "passage"),
            ceilingPanel: new LightTool(context, "ceilingPanel"),
            lamp: new LightTool(context, "lamp"),
            hangingLamp: new LightTool(context, "hangingLamp"),
            deskLamp: new LightTool(context, "deskLamp"),
            daylight: new DaylightTool(context),
            furniture: new FurnitureTool(context),
        };
    }

    public addListener(listener: () => void): void {
        this.listeners.push(listener);
    }

    public setHost(newHost: InteriorEditorHost): void {
        this.host = newHost;
    }

    /** Reads the definition of the bar */
    public async loadGui(): Promise<Widget> {
        const noImages = (): Promise<never> => Promise.reject(new Error("The bar has no image files"));
        const gui = await GuiPersistence.importAquynzaGui(JSON.stringify(interiorBar), "", {
            importRGBA: noImages,
            importRGB: noImages,
        });
        this.gui = gui;
        this.shownCatalog = null;
        this.updateCommands();
        return gui;
    }

    // What the session tells

    public sessionChanged(): void {
        const state = this.session.getState();
        if (state !== null && !state.environment.elements.some((element) => element.id === this.selectedId)) {
            this.selectedId = null;
        }
        if (state !== null && !state.environment.materials.some(({ id }) => id === this.values.material)) {
            this.values.material = state.environment.materials[0]?.id ?? "";
        }
        if (this.coloring === "radiosity" && this.radiosity.getFile() === null) {
            this.coloring = "materials";
        }
        if (this.coloring === "cells" && this.cells.getFile() === null) {
            this.coloring = "materials";
        }
        this.devices?.update();
        this.radiosity.update(this.coloring === "radiosity");
        this.cells.update(this.coloring === "cells");
        this.updateCatalog(state?.environment.materials ?? []);
        this.updateFurniture();
        this.updateCommands();
        this.changed();
    }

    public meshChanged(): void {
        const state = this.session.getState();
        const mesh = this.session.getMesh();
        if (state === null || mesh === null) {
            this.scene = null;
            this.radiosity.setScene(null);
            this.getTool().cancel();
        } else {
            this.scene = new BuildingScene(state.environment, mesh);
            this.cameraController.setScene(this.scene);
            this.radiosity.setScene(this.scene);
            this.radiosity.update(this.coloring === "radiosity");
            if (this.sceneName !== state.name) {
                this.sceneName = state.name;
                this.cameraController.fit();
            }
        }
        this.changed();
    }

    public jobChanged(job: RadiosityJob): void {
        if (this.radiosity.endJob(job)) {
            this.coloring = "radiosity";
            this.radiosity.update(true);
        }
        this.updateCommands();
        this.changed();
    }

    public reportNotice(text: string, isError: boolean): void {
        this.notice = { text: this.withNames(text), isError };
        this.changed();
    }

    // What the bar shows

    public getMode(): string {
        return this.gui?.getModePanel("MODES")?.getActiveMode()?.getCommand().getId() ?? "mode-build";
    }

    /** The tool of the mode; out of the modes that edit, the one to build */
    public getToolName(): BuildToolName {
        return this.toolNames[this.getSubject() ?? "building"];
    }

    /** The command in use, whose name and description are shown */
    public getActiveCommand(): WidgetCommand | null {
        const id = this.isEditing()
            ? this.commandOf(this.getToolName())
            : this.isInSound()
              ? "sound-" + this.soundTool
              : "view-" + this.coloring;
        return this.gui?.getCommandByName(id) ?? null;
    }

    public getHint(): string {
        if (this.cameraController.getMode() === "walk") {
            return "W, A, S, D and the arrows walk; Shift runs. Click the view first.";
        }
        if (this.isAnalyzing() && this.session.getState() !== null) {
            return this.isInCells() || this.cells.isBusy()
                ? this.cells.getHint()
                : this.radiosity.getHint(this.coloring === "radiosity");
        }
        if (this.session.getState() === null && !this.isAnalyzing()) {
            return this.session.isReady() ? "Open an environment, or make a new one, to build in it." : "";
        }
        if (!this.isEditing()) {
            return "";
        }
        const message = this.preview.getMessage();
        return message !== null ? this.withNames(message) : this.getTool().getHint();
    }

    /** Whether the hint tells why something can not be done */
    public isHintAProblem(): boolean {
        if (this.isInCells()) {
            return this.cells.isStale() && !this.cells.isBusy();
        }
        return this.isAnalyzing()
            ? this.coloring === "radiosity" && this.radiosity.isStale() && !this.radiosity.isComputing()
            : this.preview.getShapes().some((shape) => shape.kind === "invalid");
    }

    /** The last thing that the user has to know, or null */
    public getNotice(): EditorNotice | null {
        return this.notice;
    }

    public getFieldsTitle(): string {
        if (this.isAnalyzing()) {
            return this.isInCells() ? "Cells" : "Radiosity";
        }
        const selected = this.getShownElement();
        return selected !== null ? selected.name : (this.getActiveCommand()?.getName() ?? "");
    }

    /** The values of what is selected, or the ones of the tool */
    public getFields(): readonly PropertyField[] {
        if (this.isAnalyzing() && this.session.getState() !== null) {
            return this.isInCells() ? this.cells.getFields() : this.radiosity.getFields();
        }
        if (this.session.getState() === null || !(this.isEditing() || this.isInSound())) {
            return [];
        }
        const element = this.getShownElement();
        if (element !== null) {
            return ElementFields.ofElement(element, this.session.getState()!.environment, this.session.getCatalog());
        }
        if (this.isInSound()) {
            const placing = this.getPlacingTool();
            return placing === null ? [] : ElementFields.ofTool(placing, this.values);
        }
        const tool = this.getToolName();
        if (tool === "furniture") {
            const piece = this.session.getCatalog().find(this.values.furnitureKind);
            return piece === null ? [] : ElementFields.ofPiece(piece, this.values);
        }
        return tool === "hand" || tool === "remove" || tool === "paint" ? [] : ElementFields.ofTool(tool, this.values);
    }

    public setField(id: string, value: string | number | boolean): void {
        const element = this.getShownElement();
        const state = this.session.getState();
        if (this.isAnalyzing()) {
            if (this.isInCells()) {
                this.cells.setField(id, value);
            } else {
                this.radiosity.setField(id, value);
            }
            this.changed();
        } else if (element === null && id.startsWith(ElementFields.SIZE_PREFIX)) {
            const size = id.substring(ElementFields.SIZE_PREFIX.length);
            this.values.furnitureSizes = { ...this.values.furnitureSizes, [size]: Number(value) };
            this.changed();
        } else if (element === null) {
            (this.values as unknown as Record<string, unknown>)[id] = value;
            this.changed();
        } else if (state !== null) {
            const command = ElementFields.commandFor(element, state.environment, id, value, this.session.getCatalog());
            if (command !== null) {
                void this.execute(command);
            }
        }
    }

    // What the user does

    /** @returns whether there is such a command and it could be executed */
    public executeCommand(id: string): boolean {
        if (this.gui?.getCommandByName(id)?.isEnabled() === false) {
            this.reportNotice(this.gui.getCommandByName(id)!.getDisabledReason()!, true);
            return false;
        }
        const [kind, ...rest] = id.split("-");
        const name = rest.join("-");
        this.notice = null;
        if (id.startsWith(InteriorEditor.MATERIAL_PREFIX)) {
            this.values.material = id.substring(InteriorEditor.MATERIAL_PREFIX.length);
            this.setTool("paint");
        } else if (id.startsWith(InteriorEditor.FURNITURE_PREFIX)) {
            this.choosePiece(id.substring(InteriorEditor.FURNITURE_PREFIX.length));
            this.setTool("furniture");
        } else if (kind === "zoom") {
            if (name === "fit") {
                this.cameraController.fit();
            } else {
                this.cameraController.zoom(name === "in" ? 1 : -1);
            }
        } else if (kind === "turn") {
            this.cameraController.turn(name === "left" ? 1 : -1);
        } else if (kind === "camera") {
            this.getTool().cancel();
            this.cameraController.setMode(name as BuildingCameraMode);
        } else if (kind === "walls") {
            this.walls = name as WallView;
        } else if (kind === "view") {
            this.coloring = name as ViewName;
            this.radiosity.update(name === "radiosity");
            this.cells.update(name === "cells");
        } else if (kind === "mode") {
            this.getTool().cancel();
            this.selectedId = null;
            this.devices?.getRoom().select(null);
            this.gui?.getModePanel("MODES")?.setActiveMode(id);
            this.chooseSoundTool("select");
        } else if (kind === "sound") {
            this.chooseSoundTool(name);
        } else if (kind === "tool" || kind === "light") {
            this.setTool(name as BuildToolName);
        } else if (id === "radiosity-compute") {
            void this.radiosity.compute();
        } else if (id === "radiosity-cancel") {
            this.radiosity.cancel();
        } else if (id === "cells-divide") {
            void this.divideSpace();
        } else if (id === "export-mgf") {
            void this.exportMgf();
        } else if (id === "hand" || id === "remove") {
            this.useEditTool(id);
        } else if (id === "undo") {
            this.getTool().cancel();
            void this.session.undo();
        } else if (id === "redo") {
            this.getTool().cancel();
            void this.session.redo();
        } else {
            return false;
        }
        this.updateCommands();
        this.changed();
        return true;
    }

    /** The tool of sound changed out of the bar, as with Escape */
    public soundToolChanged(tool: string): void {
        this.soundTool = tool;
        this.updateCommands();
        this.changed();
    }

    /** What is selected with the tools of sound is other */
    public deviceSelected(): void {
        this.changed();
    }

    /** The sources and the microphones, or null before there is a view */
    public getDevices(): InteriorDevices | null {
        return this.devices;
    }

    /** The head that hears in first person, where the camera is now, or null when nobody walks in an environment */
    public getListener(): MicrophoneSet | null {
        return this.session.getState() !== null && this.cameraController.getMode() === "walk"
            ? this.walkingHead.follow(this.cameraController.getCamera())
            : null;
    }

    public select(id: string | null): void {
        this.selectedId = id;
        this.changed();
    }

    public getSelected(): InteriorElement | null {
        const elements = this.session.getState()?.environment.elements ?? [];
        return elements.find((element) => element.id === this.selectedId) ?? null;
    }

    /** The keys of the bar and of the tool, wherever the focus is. @returns whether the key was for them */
    public processKey(event: KeyboardEvent): boolean {
        const isBuilding = this.isBuilding();
        if (this.isPickingCells() && event.key === "Escape") {
            this.cells.select(null);
            return true;
        }
        if (isBuilding && !event.ctrlKey && !event.metaKey) {
            const tool = this.getTool();
            if (event.key === "Escape") {
                if (!tool.cancel()) {
                    this.setTool("hand");
                    this.select(null);
                }
                this.changed();
                return true;
            }
            if (event.key === "Delete" && this.selectedId !== null) {
                void this.execute({ command: "element_remove", element: this.selectedId });
                return true;
            }
            if (tool.pressKey(event.key)) {
                this.changed();
                return true;
            }
        }
        if (this.isInSound() && !event.ctrlKey && !event.metaKey && this.processSoundKey(event.key)) {
            return true;
        }
        const command = this.findByShortcut(event);
        return command !== null && this.executeCommand(command);
    }

    // The layer of the view

    public connectRoom(room: Room): RoomEdits {
        this.devices = new InteriorDevices(room, this.session, this.values, (message) =>
            this.reportNotice(message, true),
        );
        return this.devices;
    }

    public getCameraController(): CameraController {
        return this.cameraController;
    }

    public isAnimated(): boolean {
        return this.cameraController.isAnimated();
    }

    /** With the tools of sound, or for who walks, the pointer is not for the building */
    public isActive(): boolean {
        return this.isBuilding() || this.isPickingCells();
    }

    /** The cells, while they are shown, or null */
    public getCells(): CellView | null {
        return this.isInCells() && this.session.getState() !== null ? this.cells : null;
    }

    public movePointer(event: MouseEvent, ray: Ray): void {
        if (this.isPickingCells()) {
            this.cells.hover(ray);
        } else {
            this.getTool().move(this.pointerOf(event, ray));
        }
        this.changed();
    }

    public leavePointer(): void {
        if (!this.isDragging) {
            this.preview.clear();
            this.cells.leave();
            this.changed();
        }
    }

    public pressPointer(event: MouseEvent, ray: Ray): boolean {
        this.notice = null;
        this.isDragging = this.isBuilding() && this.getTool().press(this.pointerOf(event, ray));
        this.changed();
        return this.isDragging;
    }

    public dragPointer(event: MouseEvent, ray: Ray): void {
        this.getTool().drag(this.pointerOf(event, ray));
        this.changed();
    }

    public releasePointer(event: MouseEvent, ray: Ray): void {
        this.isDragging = false;
        this.getTool().release(this.pointerOf(event, ray));
        this.changed();
    }

    public clickPointer(event: MouseEvent, ray: Ray): void {
        if (this.isPickingCells()) {
            this.cells.click(ray);
        } else {
            this.getTool().click(this.pointerOf(event, ray));
        }
        this.changed();
    }

    /** The browser took the pointer away in the middle of a gesture */
    public cancelPointer(): void {
        this.isDragging = false;
        this.getTool().cancel();
        this.changed();
    }

    public getBackground(): ColorRgb | null {
        return this.coloring === "red" ? InteriorEditor.RED_BACKGROUND : null;
    }

    public getSourceColor(): ColorRgb | null {
        return this.coloring === "red" ? InteriorEditor.RED_SOURCE : null;
    }

    public prepare(gl: WebGL2RenderingContext): Promise<void> {
        return WebGLBuildingRenderer.prepare(gl);
    }

    public async draw(gl: WebGL2RenderingContext, camera: Camera): Promise<void> {
        if (this.scene === null) {
            return;
        }
        if (this.isInCells() && this.cells.hidesBuilding()) {
            await this.cells.drawCells(gl, camera);
            return;
        }
        const highlights = this.isBuilding() ? [...this.getTool().getFeedback().highlights] : [];
        if (this.selectedId !== null && this.isEditing()) {
            highlights.push({ element: this.selectedId, surface: null, kind: "selected" });
        }
        const coloring = this.getColoring();
        const radiosity = coloring === "radiosity" ? this.radiosity.getMesh() : null;
        await this.renderer.draw(gl, camera, this.scene, this.getWallView(), coloring, highlights, radiosity);
    }

    public async drawFeedback(gl: WebGL2RenderingContext, camera: Camera, pixelRatio: number): Promise<void> {
        if (this.isInCells()) {
            await this.cells.drawMarks(gl, camera, pixelRatio);
        } else if (this.isBuilding()) {
            const feedback = this.getTool().getFeedback();
            const shapes = [...this.preview.getShapes(), ...feedback.shapes];
            await this.renderer.drawFeedback(gl, camera, { ...feedback, shapes }, pixelRatio);
        }
    }

    public listLabels(): readonly WorldLayerLabel[] {
        if (!this.isBuilding()) {
            return [];
        }
        return this.getTool().getFeedback().labels;
    }

    /** The radiosity has the building that was computed, so it is not used to edit, nor before it was read */
    private getColoring(): SurfaceColor {
        if (this.coloring === "cells") {
            return "materials";
        }
        const isRadiosity = this.coloring === "radiosity" && !this.isEditing() && this.radiosity.getMesh() !== null;
        return this.coloring !== "radiosity" || isRadiosity ? this.coloring : "materials";
    }

    /** The backend names the elements by their ids, and the user sees their names */
    private withNames(text: string): string {
        const elements = this.session.getState()?.environment.elements ?? [];
        const named = text.replace(
            /\b(room|corridor|partition|opening|paint|furniture|light|source|microphone|set)-\d+\b/g,
            (id, type) =>
                elements.find((element) => element.id === id)?.name ??
                "the new " + (type === "furniture" ? "piece" : type),
        );
        return named.charAt(0).toUpperCase() + named.substring(1);
    }

    private execute(command: InteriorCommand): Promise<CommandResult | null> {
        this.notice = null;
        return this.session.execute(command);
    }

    private setTool(name: BuildToolName): void {
        this.getTool().cancel();
        const isEdit = name === "hand" || name === "remove";
        const own = InteriorEditor.LIGHT_TOOLS.includes(name)
            ? "lights"
            : name === "furniture"
              ? "furniture"
              : "building";
        const subject = isEdit ? (this.getSubject() ?? "building") : own;
        this.toolNames[subject] = name;
        if (name !== "hand") {
            this.selectedId = null;
        }
        this.gui?.getModePanel("MODES")?.setActiveMode(InteriorEditor.modeOf(subject));
        this.updateCommands();
    }

    private useEditTool(name: "hand" | "remove"): void {
        if (!this.isInSound()) {
            this.setTool(name);
        } else if (name === "hand") {
            this.chooseSoundTool("select");
        } else {
            this.host?.removeSelectedDevice();
        }
    }

    private chooseSoundTool(tool: string): void {
        this.soundTool = tool;
        this.host?.chooseSoundTool(tool);
    }

    private getShownElement(): InteriorElement | null {
        if (this.isInSound()) {
            return this.getPlacingTool() === null ? (this.devices?.getSelected() ?? null) : null;
        }
        return this.isEditing() && this.getToolName() === "hand" ? this.getSelected() : null;
    }

    private getWallView(): WallView {
        return this.cameraController.getMode() === "walk" ? "inside" : this.walls;
    }

    private pointerOf(event: MouseEvent, ray: Ray): ToolPointer {
        const halfHeight = this.cameraController.getHalfHeight();
        const step = InteriorEditor.STEPS.find(([largest]) => halfHeight <= largest)![1];
        const picked = this.scene?.pick(ray, this.getWallView(), this.getPickedKinds()) ?? null;
        return new ToolPointer(ray, picked, event.shiftKey, event.ctrlKey || event.metaKey, event.altKey, step);
    }

    private findByShortcut(event: KeyboardEvent): string | null {
        const isControl = event.ctrlKey || event.metaKey;
        // Who walks uses these to go sideways
        if (event.altKey || (this.cameraController.getMode() === "walk" && (event.key === "," || event.key === "."))) {
            return null;
        }
        if (isControl && event.shiftKey && event.key.toLowerCase() === "z") {
            return "redo";
        }
        const key = event.key.length === 1 ? event.key.toUpperCase() : event.key;
        const shortcut = (isControl ? "Ctrl+" : "") + key;
        return (
            this.gui
                ?.getCommandList()
                .find((command) => command.getShortcut() === shortcut)
                ?.getId() ?? null
        );
    }

    private static modeOf(subject: EditSubject): string {
        return Object.entries(InteriorEditor.SUBJECTS).find(([, each]) => each === subject)![0];
    }

    /** Each tool finds only what it can change: the building is edited through the furniture, as through the lamps */
    private getPickedKinds(): PickedKinds {
        const subject = this.getSubject();
        return {
            lamps: subject === "lights",
            furniture: subject === "furniture" || subject === "lights" || this.getToolName() === "paint",
        };
    }

    private choosePiece(kind: string): void {
        const piece = this.session.getCatalog().find(kind);
        if (piece !== null && this.values.furnitureKind !== kind) {
            this.values.furnitureKind = kind;
            this.values.furnitureSizes = {};
            this.values.furnitureElevation = piece.elevation;
        }
    }

    private commandOf(tool: BuildToolName): string {
        if (tool === "furniture") {
            return InteriorEditor.FURNITURE_PREFIX + this.values.furnitureKind;
        }
        if (tool === "hand" || tool === "remove") {
            return tool;
        }
        return (InteriorEditor.LIGHT_TOOLS.includes(tool) ? "light-" : "tool-") + tool;
    }

    private getTool(): BuildTool {
        return this.tools[this.getToolName()];
    }

    /** What the mode edits, or null in the ones that do not edit */
    private getSubject(): EditSubject | null {
        return InteriorEditor.SUBJECTS[this.getMode()] ?? null;
    }

    private isInSound(): boolean {
        return this.getMode() === "mode-sound";
    }

    /** The tool of sound in use when it puts something, or null */
    private getPlacingTool(): SoundPlacingTool | null {
        return InteriorEditor.PLACING_TOOLS.find((tool) => tool === this.soundTool) ?? null;
    }

    /** Turns what is going to be put, or what is selected, and removes it */
    private processSoundKey(key: string): boolean {
        if (key === "Delete" && this.devices?.getSelected()) {
            this.host?.removeSelectedDevice();
            return true;
        }
        const turn = BuildTool.turnOf(key);
        if (turn === null || this.session.getState() === null) {
            return false;
        }
        if (this.getPlacingTool() === null) {
            return this.devices?.turnSelected(turn) ?? false;
        }
        this.values.soundYaw = (this.values.soundYaw + turn + 360.0) % 360.0;
        this.changed();
        return true;
    }

    private isAnalyzing(): boolean {
        return this.getMode() === "mode-analyze";
    }

    /** Whether the pointer changes the environment */
    private isEditing(): boolean {
        return this.getSubject() !== null;
    }

    /** Whether the tools of the mode have the pointer */
    private isBuilding(): boolean {
        return this.isEditing() && this.session.getState() !== null && this.cameraController.getMode() !== "walk";
    }

    private isInCells(): boolean {
        return this.isAnalyzing() && this.coloring === "cells";
    }

    private isPickingCells(): boolean {
        return this.isInCells() && this.cells.getSpace() !== null && this.cameraController.getMode() !== "walk";
    }

    /** Divides the space, and shows it */
    private async divideSpace(): Promise<void> {
        if (await this.cells.divide()) {
            this.coloring = "cells";
            this.cells.update(true);
        }
        this.updateCommands();
        this.changed();
    }

    /** Makes the model of the environment and gives it to the user */
    private async exportMgf(): Promise<void> {
        const answer = await this.session.exportMgf();
        if (answer === null) {
            return;
        }
        const { faces, lights } = answer.content;
        const end = lights === 0 ? "no lights yet: nothing is seen in it" : `${lights} light${lights === 1 ? "" : "s"}`;
        this.reportNotice(`${answer.name}.mgf has ${faces} faces and ${end}`, false);
        this.host?.download(InteriorClient.addressOf(answer.name, answer.file.file), answer.name + ".mgf");
    }

    private updateCommands(): void {
        const { gui } = this;
        if (gui === null) {
            return;
        }
        const state = this.session.getState();
        const isSound = this.isInSound();
        const active = new Set([
            "camera-" + this.cameraController.getMode(),
            "walls-" + this.walls,
            "view-" + this.coloring,
            "sound-" + this.soundTool,
            InteriorEditor.MATERIAL_PREFIX + this.values.material,
            ...(this.isEditing() ? [this.commandOf(this.getToolName())] : []),
            ...(isSound && this.soundTool === "select" ? ["hand"] : []),
        ]);
        const isWalking = this.cameraController.getMode() === "walk";
        const buildProblem = state === null ? InteriorEditor.NO_ENVIRONMENT : isWalking ? InteriorEditor.WALKING : null;
        for (const command of gui.getCommandList()) {
            const id = command.getId() ?? "";
            if (!id.startsWith("mode-")) {
                command.setActive(active.has(id));
            }
            if (id === "export-mgf") {
                command.setDisabledReason(state === null ? InteriorEditor.NO_ENVIRONMENT : null);
            } else if (id === "view-radiosity") {
                command.setDisabledReason(
                    state === null
                        ? InteriorEditor.NO_ENVIRONMENT
                        : this.radiosity.getFile() === null
                          ? InteriorEditor.NO_RADIOSITY
                          : null,
                );
            } else if (id === "view-cells") {
                command.setDisabledReason(
                    state === null
                        ? InteriorEditor.NO_ENVIRONMENT
                        : this.cells.getFile() === null
                          ? InteriorEditor.NO_CELLS
                          : null,
                );
            } else if (id === "cells-divide") {
                command.setDisabledReason(
                    state === null
                        ? InteriorEditor.NO_ENVIRONMENT
                        : this.cells.isBusy()
                          ? "The space is being divided"
                          : null,
                );
            } else if (id === "radiosity-compute") {
                command.setDisabledReason(
                    state === null
                        ? InteriorEditor.NO_ENVIRONMENT
                        : this.radiosity.isComputing()
                          ? "The radiosity is being computed"
                          : null,
                );
            } else if (id === "radiosity-cancel") {
                command.setDisabledReason(this.radiosity.isComputing() ? null : "Nothing is being computed");
            } else if (
                id.startsWith("tool-") ||
                id.startsWith("light-") ||
                id.startsWith(InteriorEditor.FURNITURE_PREFIX) ||
                id.startsWith(InteriorEditor.MATERIAL_PREFIX)
            ) {
                command.setDisabledReason(buildProblem);
            } else if (id.startsWith("sound-")) {
                command.setDisabledReason(state === null ? InteriorEditor.NO_ENVIRONMENT : null);
            } else if (id === "hand" || id === "remove") {
                command.setDisabledReason(isSound && state !== null ? null : buildProblem);
            } else if (id === "undo") {
                command.setDisabledReason(state?.canUndo === true ? null : "There is nothing to undo");
            } else if (id === "redo") {
                command.setDisabledReason(state?.canRedo === true ? null : "There is nothing to redo");
            } else if (id.startsWith("walls-")) {
                command.setDisabledReason(isWalking ? "From inside, the walls are whole" : null);
            } else if (id.startsWith("zoom-") || id.startsWith("turn-")) {
                command.setDisabledReason(isWalking ? "Walk to look at other place" : null);
            }
        }
    }

    /** Makes an item for each material, with its color; the ones that exist stay */
    private updateCatalog(materials: readonly InteriorMaterial[]): void {
        const category = this.gui?.getCatalog("MATERIALS")?.getCategoryById("all") ?? null;
        if (this.gui === null || category === null) {
            return;
        }
        category.clear();
        for (const material of materials) {
            const id = InteriorEditor.MATERIAL_PREFIX + material.id;
            let command = this.gui.getCommandByName(id);
            if (command === null) {
                command = new WidgetCommand();
                command.setId(id);
                this.gui.addCommand(command);
            }
            command.setName(material.name);
            command.setBrief("Sounds as " + material.acoustic);
            command.setIcon(InteriorEditor.createSwatch(material));
            category.addItem(command);
        }
    }

    /** Makes an item for each piece of furniture, once: the backend does not change them */
    private updateFurniture(): void {
        const pieces = this.session.getCatalog();
        const catalog = this.gui?.getCatalog("FURNITURE") ?? null;
        if (this.gui === null || catalog === null || this.shownCatalog === pieces) {
            return;
        }
        this.shownCatalog = pieces;
        catalog.getCategories().forEach((category) => category.clear());
        for (const piece of pieces.getPieces()) {
            const id = InteriorEditor.FURNITURE_PREFIX + piece.kind;
            let command = this.gui.getCommandByName(id);
            if (command === null) {
                command = new WidgetCommand();
                command.setId(id);
                this.gui.addCommand(command);
            }
            command.setName(piece.name);
            command.setBrief(piece.parameters.map(({ value }) => value.toFixed(2)).join(" x ") + " m");
            command.setIcon(FurnitureIcon.draw(piece));
            catalog.getCategoryById(piece.category)?.addItem(command);
        }
        if (pieces.find(this.values.furnitureKind) === null) {
            this.choosePiece(pieces.getPieces()[0]?.kind ?? "");
        }
    }

    private static createSwatch({ reflectance }: InteriorMaterial): RGBAImageUncompressed {
        const image = new RGBAImageUncompressed();
        const size = InteriorEditor.SWATCH_SIZE;
        image.init(size, size);
        const [red, green, blue] = [reflectance.red, reflectance.green, reflectance.blue].map((value) =>
            Math.round(255.0 * Math.pow(value, 1.0 / 2.2)),
        );
        for (let y = 0; y < size; y++) {
            for (let x = 0; x < size; x++) {
                image.putPixel(x, y, red, green, blue, 255);
            }
        }
        return image;
    }

    private changed(): void {
        this.listeners.forEach((listener) => listener());
    }
}
