/** What the backend of interiors gives and receives. Its names and its rules are in its README. */

export interface PlanPoint {
    readonly x: number;
    readonly y: number;
}

export interface Corner extends PlanPoint {
    readonly id: number;
}

/** Parts of the light, from 0 to 1 */
export interface Reflectance {
    readonly red: number;
    readonly green: number;
    readonly blue: number;
}

export interface InteriorMaterial {
    readonly id: string;
    readonly name: string;
    readonly reflectance: Reflectance;
    readonly acoustic: string;
}

interface SurfacedElement {
    readonly id: string;
    readonly name: string;
    /** The materials that were given to its surfaces, or to groups of them */
    readonly materials: Readonly<Record<string, string>>;
}

export interface RoomElement extends SurfacedElement {
    readonly type: "room";
    readonly height: number;
    readonly corners: readonly Corner[];
}

export interface CorridorElement extends SurfacedElement {
    readonly type: "corridor";
    readonly height: number;
    readonly width: number;
    /** The points of its axis */
    readonly corners: readonly Corner[];
}

export interface PartitionElement extends SurfacedElement {
    readonly type: "partition";
    readonly space: string;
    readonly start: PlanPoint;
    readonly end: PlanPoint;
    readonly thickness: number;
    readonly height: number;
}

export type OpeningKind = "door" | "window" | "passage";

export interface OpeningElement extends SurfacedElement {
    readonly type: "opening";
    readonly kind: OpeningKind;
    readonly host: string;
    readonly surface: string;
    readonly distance: number;
    readonly width: number;
    readonly height: number;
    readonly sill: number;
    /** Only of a door */
    readonly open?: boolean;
}

export interface PaintElement {
    readonly type: "paint";
    readonly id: string;
    readonly name: string;
    readonly element: string;
    readonly surface: string;
    readonly material: string;
}

export type LightKind = "ceilingPanel" | "lamp" | "hangingLamp" | "deskLamp" | "daylight";

export interface LightElement {
    readonly type: "light";
    readonly id: string;
    readonly name: string;
    readonly kind: LightKind;
    /** Only of the light of the day, which has no position nor sizes */
    readonly window?: string;
    readonly position?: SpacePoint;
    /** Degrees */
    readonly yaw: number;
    readonly sizeX?: number;
    readonly sizeY?: number;
    readonly color: Reflectance;
    /** W / m^2 */
    readonly emittance: number;
}

export interface FurnitureElement extends SurfacedElement {
    readonly type: "furniture";
    /** Of the catalog */
    readonly kind: string;
    readonly position: SpacePoint;
    /** Degrees; the front of a piece looks to -Y in 0 */
    readonly yaw: number;
    /** The sizes that are not the ones of the catalog */
    readonly parameters: Readonly<Record<string, number>>;
    /** Whether the model of the sound has it */
    readonly acoustic: boolean;
}

/** A size of a piece of the catalog, in meters */
export interface CatalogParameter {
    readonly name: string;
    readonly value: number;
    readonly minimum: number;
    readonly maximum: number;
}

/** A kind of furniture, with the model of its usual piece around its origin */
export interface CatalogPiece {
    readonly kind: string;
    readonly name: string;
    readonly category: string;
    readonly place: "floor" | "wall";
    /** Usual height over the floor of a piece of a wall */
    readonly elevation: number;
    readonly parameters: readonly CatalogParameter[];
    /** The parts that take a material, with the usual one */
    readonly slots: readonly { readonly name: string; readonly material: string; readonly reflectance: Reflectance }[];
    readonly faces: readonly { readonly slot: string; readonly corners: readonly (readonly number[])[] }[];
}

export interface SpacePoint extends PlanPoint {
    readonly z: number;
}

/** Degrees. With all at zero the front looks to +X */
export interface SpaceOrientation {
    readonly yaw: number;
    readonly pitch: number;
    readonly roll: number;
}

export interface SourceElement {
    readonly type: "source";
    readonly id: string;
    readonly name: string;
    readonly position: SpacePoint;
    readonly orientation: SpaceOrientation;
    /** The path of its file in the folder of sounds */
    readonly sound?: string;
}

export interface MicrophoneElement {
    readonly type: "microphone";
    readonly id: string;
    readonly name: string;
    readonly position: SpacePoint;
    readonly orientation: SpaceOrientation;
}

export interface MicrophoneSetElement {
    readonly type: "microphoneSet";
    readonly id: string;
    readonly name: string;
    /** Ids of its microphones */
    readonly members: readonly string[];
    /** Only of a head, whose microphones are its ears */
    readonly head?: { readonly position: SpacePoint; readonly orientation: SpaceOrientation };
}

/** The file of a source */
export interface SourceSound {
    readonly element: string;
    readonly sound: string;
    readonly isFound: boolean;
    /** Bytes, when it was found */
    readonly size?: number;
}

export type InteriorElement =
    | RoomElement
    | CorridorElement
    | PartitionElement
    | OpeningElement
    | PaintElement
    | FurnitureElement
    | LightElement
    | SourceElement
    | MicrophoneElement
    | MicrophoneSetElement;

export interface Interior {
    readonly name: string;
    readonly wallThickness: number;
    readonly defaultHeight: number;
    readonly materials: readonly InteriorMaterial[];
    readonly defaultMaterials: Readonly<Record<string, string>>;
    readonly elements: readonly InteriorElement[];
}

export interface InteriorState {
    readonly name: string;
    readonly revision: number;
    readonly canUndo: boolean;
    readonly canRedo: boolean;
    readonly environment: Interior;
}

export interface CommandResult {
    readonly revision: number;
    readonly added: readonly string[];
    readonly updated: readonly string[];
    readonly removed: readonly string[];
    readonly settings: boolean;
    readonly notices: readonly string[];
}

/** A command of the backend: its name, and the values that it takes */
export type InteriorCommand = { readonly command: string } & Readonly<Record<string, unknown>>;

/** The volume that an element takes, or would take */
export interface PlanOutline {
    readonly element: string;
    readonly outline: readonly PlanPoint[];
    readonly bottom: number;
    readonly top: number;
}

/** The side of a wall where its openings are measured. The air is at its left */
export interface PlanWall {
    readonly element: string;
    readonly surface: string;
    readonly start: PlanPoint;
    readonly end: PlanPoint;
    readonly height: number;
}

export interface MeshSurface {
    /** It has none when it is of the outside of the building */
    readonly element?: string;
    readonly surface: string;
    /** A light has none: its color is its own */
    readonly material?: string;
    /** Numbers of the points of each patch, counterclockwise from the air */
    readonly patches: readonly (readonly number[])[];
}

export interface InteriorMesh {
    readonly name: string;
    readonly revision: number;
    readonly points: readonly number[];
    readonly surfaces: readonly MeshSurface[];
    readonly walls: readonly PlanWall[];
    readonly openings: readonly PlanOutline[];
}

export interface CheckAnswer {
    readonly result: CommandResult;
    readonly outlines: readonly PlanOutline[];
}

/** A file that the backend made from an environment */
export interface DerivedFile {
    readonly file: string;
    readonly hash: string;
    /** The environment changed after it was made */
    readonly isStale: boolean;
}

export type RadiosityQuality = "draft" | "final";
export type RadiosityDevice = "gpu" | "cpu";

/** A calculation of the light of an environment */
export interface RadiosityJob {
    readonly id: string;
    /** Of the environment */
    readonly name: string;
    readonly quality: RadiosityQuality;
    readonly device: RadiosityDevice;
    readonly state: "queued" | "running" | "done" | "failed" | "canceled";
    /** The last one that began, from 1; 0 before the first one */
    readonly iteration: number;
    readonly iterations: number;
    /** Why it failed */
    readonly message?: string;
}

/** A model that the backend made from an environment */
export interface ExportAnswer {
    readonly name: string;
    readonly file: DerivedFile;
    readonly content: { readonly faces: number; readonly materials: number; readonly lights: number };
}

/** What is in the middle of a cell of the space */
export type CellKind = "air" | "furniture" | "wall" | "outside";

/** What enters when the space is divided: the outside of the walls, and the furniture as boxes */
export interface DivisionSettings {
    readonly walls: boolean;
    readonly furniture: boolean;
}

export interface DivisionCounts {
    readonly polygons: number;
    readonly planes: number;
    readonly nodes: number;
    readonly leaves: number;
    readonly cells: Partial<Readonly<Record<CellKind, number>>>;
    readonly depth: number;
}

/** The content of `bsp.json`: what is named by a number is in the list of its kind */
export interface DivisionFile {
    readonly version: string;
    readonly tolerance: number;
    readonly settings: DivisionSettings;
    readonly counts: DivisionCounts;
    /** a, b, c and d of ax + by + cz + d = 0 */
    readonly planes: readonly (readonly [number, number, number, number])[];
    /** Plane, front and back. A node is its number, and a leaf -1 less its number */
    readonly nodes: readonly (readonly [number, number, number])[];
    /** The bounds are the lowest corner and then the highest one */
    readonly leaves: readonly {
        readonly kind: CellKind;
        readonly bounds: readonly number[];
        readonly polygons: readonly number[];
    }[];
    readonly polygons: readonly {
        readonly plane: number;
        readonly acoustic: string;
        readonly surfaces: readonly { readonly element: string; readonly surface: string }[];
        readonly corners: readonly (readonly [number, number, number])[];
    }[];
}

/** A space that the backend divided */
export interface DivisionAnswer {
    readonly name: string;
    readonly file: DerivedFile;
    readonly content: DivisionCounts;
    readonly milliseconds: number;
}
