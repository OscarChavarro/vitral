import type { Ray, Vector3Dd } from "@vitral/base";
import type { BuildingScene, PickedSurface } from "../BuildingScene";
import type { FurnitureCatalog, FurnitureSizes } from "../FurnitureCatalog";
import type { CommandPreview } from "../CommandPreview";
import type { FeedbackHighlight, FeedbackLabel, FeedbackShape } from "../EditorFeedback";
import type { CommandResult, InteriorCommand, InteriorElement, PlanPoint } from "../InteriorTypes";
import { Planar } from "../Planar";

/** The pointer over the building, with the keys that are held */
export class ToolPointer {
    public constructor(
        public readonly ray: Ray,
        /** What is under it, or null out of the building */
        public readonly picked: PickedSurface | null,
        public readonly isShift: boolean,
        public readonly isControl: boolean,
        /** With Alt the places are not the ones of the grid */
        public readonly isFree: boolean,
        private readonly step: number,
    ) {}

    public getFloorPoint(): PlanPoint | null {
        return Planar.crossPlane(this.ray, 0.0);
    }

    /** The point of the floor in the grid of the gestures, which is finer when the view is nearer */
    public getGridPoint(): PlanPoint | null {
        const point = this.getFloorPoint();
        return point === null ? null : { x: this.snap(point.x), y: this.snap(point.y) };
    }

    public snap(value: number): number {
        return this.isFree ? Number(value.toFixed(3)) : Planar.snapped(value, this.step);
    }
}

/** What a tool shows by itself, without the answers of the backend */
export interface ToolFeedback {
    readonly shapes: readonly FeedbackShape[];
    readonly highlights: readonly FeedbackHighlight[];
    readonly labels: readonly FeedbackLabel[];
}

/** The values of a tool, which are typed in the bar. The sizes are in meters */
export interface ToolValues {
    sizeX: number;
    sizeY: number;
    roomHeight: number;
    corridorWidth: number;
    corridorHeight: number;
    partitionThickness: number;
    /** 0 for the height of the room */
    partitionHeight: number;
    doorWidth: number;
    doorHeight: number;
    isDoorOpen: boolean;
    windowWidth: number;
    windowHeight: number;
    windowSill: number;
    passageWidth: number;
    passageHeight: number;
    /** Id of the material that is painted */
    material: string;
    panelSizeX: number;
    panelSizeY: number;
    lampSizeX: number;
    lampSizeY: number;
    /** Over the floor */
    lampHeight: number;
    /** Degrees */
    lightYaw: number;
    /** W / m^2 */
    lightEmittance: number;
    /** As `#rrggbb` */
    lightColor: string;
    hangingLampHeight: number;
    deskLampSizeX: number;
    deskLampSizeY: number;
    deskLampEmittance: number;
    daylightEmittance: number;
    daylightColor: string;
    /** Of the catalog */
    furnitureKind: string;
    furnitureSizes: FurnitureSizes;
    /** Degrees */
    furnitureYaw: number;
    /** Height over the floor of a piece of a wall */
    furnitureElevation: number;
    /** Over the floor */
    sourceHeight: number;
    microphoneHeight: number;
    headHeight: number;
    /** Degrees: where the next source, microphone or head looks to */
    soundYaw: number;
}

/** What is edited in a mode: the rest stays as it is */
export type EditSubject = "building" | "furniture" | "lights";

/** What the tools use of the editor */
export interface ToolContext {
    readonly values: ToolValues;
    readonly preview: CommandPreview;
    getScene(): BuildingScene | null;
    getSubject(): EditSubject;
    getCatalog(): FurnitureCatalog;
    getSelected(): InteriorElement | null;
    select(id: string | null): void;
    execute(command: InteriorCommand): Promise<CommandResult | null>;
}

/** What the pointer does in the building. The editor calls it only while there is an environment */
export abstract class BuildTool {
    protected static readonly NO_FEEDBACK: ToolFeedback = { shapes: [], highlights: [], labels: [] };

    public constructor(protected readonly context: ToolContext) {}

    /** The pointer moves without a button */
    public abstract move(pointer: ToolPointer): void;

    /** @returns whether the drag that begins is for the tool; otherwise, it is for the camera */
    public press(_pointer: ToolPointer): boolean {
        return false;
    }

    public drag(_pointer: ToolPointer): void {}

    /** Ends what `press` began */
    public release(_pointer: ToolPointer): void {}

    /** The button was pressed and released in the same place, and `press` did not take it */
    public click(_pointer: ToolPointer): void {}

    /** @returns whether the key was for the tool */
    public pressKey(_key: string): boolean {
        return false;
    }

    /** Forgets what is half done. @returns whether there was something */
    public cancel(): boolean {
        this.context.preview.clear();
        return false;
    }

    public getFeedback(): ToolFeedback {
        return BuildTool.NO_FEEDBACK;
    }

    /** What is under the pointer and can be edited in this mode: a window is taken by its light */
    protected findTarget(pointer: ToolPointer): InteriorElement | null {
        const scene = this.context.getScene();
        const id = pointer.picked?.element;
        const element = scene?.getInterior().elements.find((each) => each.id === id) ?? null;
        const subject = this.context.getSubject();
        if (subject === "building" || element?.type === "light") {
            return element;
        }
        if (subject === "furniture") {
            return element?.type === "furniture" ? element : null;
        }
        return element === null ? null : scene!.findDaylight(element.id);
    }

    /** What the user can do now */
    public abstract getHint(): string;

    /** Sends a command; its preview ends */
    protected commit(command: InteriorCommand): Promise<CommandResult | null> {
        this.context.preview.clear();
        return this.context.execute(command);
    }

    /** @returns the degrees that a key turns: a quarter of a turn, and less with Shift; or null */
    public static turnOf(key: string): number | null {
        const sign = { q: 1.0, e: -1.0 }[key.toLowerCase()];
        return sign === undefined ? null : sign * (key === key.toLowerCase() ? 90.0 : 15.0);
    }

    protected static label(place: Vector3Dd, text: string): FeedbackLabel {
        return { place, text };
    }

    protected static meters(value: number): string {
        return value.toFixed(2).replace(/0$/, "") + " m";
    }
}
