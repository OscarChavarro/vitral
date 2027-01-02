import { InteriorClient, InteriorProblem } from "./InteriorClient";
import type {
    CatalogPiece,
    CheckAnswer,
    CommandResult,
    DerivedFile,
    DivisionAnswer,
    DivisionFile,
    DivisionSettings,
    Interior,
    InteriorCommand,
    InteriorElement,
    InteriorMesh,
    InteriorState,
    ExportAnswer,
    MeshSurface,
    OpeningElement,
    RadiosityDevice,
    RadiosityJob,
    RadiosityQuality,
    SourceSound,
} from "./InteriorTypes";

/** A room of 4 m x 5 m, with a door in its wall of Y = 0, for the tests */
const SIZE_X = 4.0;
const SIZE_Y = 5.0;
const HEIGHT = 2.7;
const WALL = 0.15;

const CORNERS = [
    { id: 1, x: 0.0, y: 0.0 },
    { id: 2, x: SIZE_X, y: 0.0 },
    { id: 3, x: SIZE_X, y: SIZE_Y },
    { id: 4, x: 0.0, y: SIZE_Y },
];

const ELEMENTS: readonly InteriorElement[] = [
    { type: "room", id: "room-1", name: "Office", height: HEIGHT, corners: CORNERS, materials: {} },
    {
        type: "opening",
        id: "opening-2",
        name: "Door 1",
        kind: "door",
        host: "room-1",
        surface: "wall-1",
        distance: 1.0,
        width: 0.9,
        height: 2.1,
        sill: 0.0,
        open: true,
        materials: {},
    },
];

export const INTERIOR: Interior = {
    name: "Test",
    wallThickness: WALL,
    defaultHeight: HEIGHT,
    materials: [
        { id: "plaster", name: "Plaster", reflectance: { red: 0.8, green: 0.8, blue: 0.8 }, acoustic: "plaster" },
        { id: "wood", name: "Wood", reflectance: { red: 0.5, green: 0.3, blue: 0.2 }, acoustic: "wood" },
    ],
    defaultMaterials: { floor: "plaster", wall: "plaster", ceiling: "plaster" },
    elements: ELEMENTS,
};

function createMesh(): InteriorMesh {
    const points: number[] = [];
    const surfaces: MeshSurface[] = [];
    const add = (element: string | undefined, surface: string, corners: readonly (readonly number[])[]): void => {
        const first = points.length / 3;
        corners.forEach((corner) => points.push(...corner));
        surfaces.push({ element, surface, material: "plaster", patches: [corners.map((_corner, i) => first + i)] });
    };
    add(
        "room-1",
        "floor",
        CORNERS.map(({ x, y }) => [x, y, 0.0]),
    );
    add(
        "room-1",
        "ceiling",
        [...CORNERS].reverse().map(({ x, y }) => [x, y, HEIGHT]),
    );
    const outer = CORNERS.map(({ x, y }) => [x === 0.0 ? -WALL : x + WALL, y === 0.0 ? -WALL : y + WALL]);
    CORNERS.forEach((start, i) => {
        const end = CORNERS[(i + 1) % 4];
        add("room-1", "wall-" + start.id, [
            [end.x, end.y, 0.0],
            [start.x, start.y, 0.0],
            [start.x, start.y, HEIGHT],
            [end.x, end.y, HEIGHT],
        ]);
        const [from, to] = [outer[i], outer[(i + 1) % 4]];
        add(undefined, "outside", [
            [...from, 0.0],
            [...to, 0.0],
            [...to, HEIGHT],
            [...from, HEIGHT],
        ]);
    });
    return {
        name: "Test",
        revision: 1,
        points,
        surfaces,
        walls: CORNERS.map((start, i) => ({
            element: "room-1",
            surface: "wall-" + start.id,
            start,
            end: CORNERS[(i + 1) % 4],
            height: HEIGHT,
        })),
        openings: [
            {
                element: "opening-2",
                outline: [
                    { x: 1.0, y: 0.0 },
                    { x: 1.0, y: -WALL },
                    { x: 1.9, y: -WALL },
                    { x: 1.9, y: 0.0 },
                ],
                bottom: 0.0,
                top: 2.1,
            },
        ],
    };
}

export const MESH: InteriorMesh = createMesh();

const LAMP_BOTTOM = 2.0;
const LAMP_TOP = 2.05;
/** The wall of this mesh has no holes: the pane is before it */
const PANE_Y = 0.05;

/** The same room with a lamp over its center, a window in its wall of Y = 0, and the light of the day by it */
export const LIT_INTERIOR: Interior = {
    ...INTERIOR,
    elements: [
        ...ELEMENTS,
        {
            ...(ELEMENTS[1] as OpeningElement),
            id: "opening-3",
            name: "Window 1",
            kind: "window",
            distance: 2.5,
            width: 1.0,
            height: 1.0,
            sill: 1.0,
            open: undefined,
        },
        {
            type: "light",
            id: "light-4",
            name: "Lamp 1",
            kind: "lamp",
            position: { x: 2.0, y: 2.5, z: LAMP_BOTTOM },
            yaw: 0.0,
            sizeX: 0.4,
            sizeY: 0.4,
            color: { red: 1.0, green: 1.0, blue: 1.0 },
            emittance: 100.0,
        },
        {
            type: "light",
            id: "light-5",
            name: "Daylight 1",
            kind: "daylight",
            window: "opening-3",
            yaw: 0.0,
            color: { red: 0.5, green: 0.5, blue: 1.0 },
            emittance: 20.0,
        },
    ],
};

export const LIT_MESH: InteriorMesh = (() => {
    const mesh = createMesh();
    const first = mesh.points.length / 3;
    const lamp = [LAMP_BOTTOM, LAMP_TOP].flatMap((z) => [1.8, 2.3, z, 2.2, 2.3, z, 2.2, 2.7, z, 1.8, 2.7, z]);
    const pane = [3.5, PANE_Y, 1.0, 2.5, PANE_Y, 1.0, 2.5, PANE_Y, 2.0, 3.5, PANE_Y, 2.0];
    const patch = (...corners: number[]): number[] => corners.map((corner) => first + corner);
    return {
        ...mesh,
        points: [...mesh.points, ...lamp, ...pane],
        surfaces: [
            ...mesh.surfaces,
            { element: "light-4", surface: "emission", patches: [patch(0, 3, 2, 1)] },
            { element: "light-4", surface: "top", patches: [patch(4, 5, 6, 7)] },
            { element: "opening-3", surface: "leaf-inner", material: "plaster", patches: [patch(8, 9, 10, 11)] },
        ],
        openings: [
            ...mesh.openings,
            {
                element: "opening-3",
                outline: [
                    { x: 2.5, y: 0.0 },
                    { x: 2.5, y: -WALL },
                    { x: 3.5, y: -WALL },
                    { x: 3.5, y: 0.0 },
                ],
                bottom: 1.0,
                top: 2.0,
            },
        ],
    };
})();

/** A box of 0.4 m, and a board of a wall */
export const FURNITURE: readonly CatalogPiece[] = [
    { kind: "stool", name: "Stool", category: "seats", place: "floor", elevation: 0.0 },
    { kind: "board", name: "Board", category: "walls", place: "wall", elevation: 0.9 },
].map((piece) => ({
    ...piece,
    place: piece.place as CatalogPiece["place"],
    parameters: [
        { name: "width", value: 0.4, minimum: 0.2, maximum: 2.0 },
        { name: "height", value: 0.4, minimum: 0.2, maximum: 1.0 },
    ],
    slots: [
        { name: "top", material: "wood", reflectance: { red: 0.5, green: 0.3, blue: 0.2 } },
        { name: "legs", material: "plaster", reflectance: { red: 0.8, green: 0.8, blue: 0.8 } },
    ],
    faces: [
        {
            slot: "top",
            corners: [
                [-0.2, -0.2, 0.4],
                [0.2, -0.2, 0.4],
                [0.2, 0.2, 0.4],
                [-0.2, 0.2, 0.4],
            ],
        },
        {
            slot: "legs",
            corners: [
                [-0.2, -0.2, 0.0],
                [0.2, -0.2, 0.0],
                [0.2, -0.2, 0.4],
                [-0.2, -0.2, 0.4],
            ],
        },
    ],
}));

/** The room with a lamp, and a stool under it */
export const FURNISHED_INTERIOR: Interior = {
    ...LIT_INTERIOR,
    elements: [
        ...LIT_INTERIOR.elements,
        {
            type: "furniture",
            id: "furniture-6",
            name: "Stool 1",
            kind: "stool",
            position: { x: 2.0, y: 2.5, z: 0.0 },
            yaw: 0.0,
            parameters: { height: 0.5 },
            materials: { legs: "wood" },
            acoustic: true,
        },
    ],
};

export const FURNISHED_MESH: InteriorMesh = (() => {
    const first = LIT_MESH.points.length / 3;
    const top = [1.8, 2.3, 0.5, 2.2, 2.3, 0.5, 2.2, 2.7, 0.5, 1.8, 2.7, 0.5];
    const front = [1.8, 2.3, 0.0, 2.2, 2.3, 0.0];
    return {
        ...LIT_MESH,
        points: [...LIT_MESH.points, ...top, ...front],
        surfaces: [
            ...LIT_MESH.surfaces,
            {
                element: "furniture-6",
                surface: "top",
                material: "wood",
                patches: [[0, 1, 2, 3].map((corner) => first + corner)],
            },
            {
                element: "furniture-6",
                surface: "legs",
                material: "wood",
                patches: [[4, 5, 1, 0].map((corner) => first + corner)],
            },
        ],
    };
})();

const FRONT = { yaw: 0.0, pitch: 0.0, roll: 0.0 };

/** The room with a source that has a sound, a head, a set with a microphone, and a microphone without one */
export const SOUNDING_INTERIOR: Interior = {
    ...INTERIOR,
    elements: [
        ...ELEMENTS,
        {
            type: "source",
            id: "source-3",
            name: "Piano",
            position: { x: 1.0, y: 2.0, z: 1.5 },
            orientation: { yaw: 90.0, pitch: 0.0, roll: 0.0 },
            sound: "music/\u00c3\u00b1u.wav",
        },
        {
            type: "microphoneSet",
            id: "set-4",
            name: "Head 1",
            members: ["microphone-5", "microphone-6"],
            head: { position: { x: 3.0, y: 3.0, z: 1.6 }, orientation: FRONT },
        },
        ...[3.0875, 2.9125].map((y, i) => ({
            type: "microphone" as const,
            id: "microphone-" + (5 + i),
            name: i === 0 ? "Left ear" : "Right ear",
            position: { x: 3.0, y, z: 1.6 },
            orientation: { ...FRONT, yaw: i === 0 ? 90.0 : 270.0 },
        })),
        {
            type: "microphone",
            id: "microphone-7",
            name: "Near",
            position: { x: 1.0, y: 1.0, z: 1.6 },
            orientation: FRONT,
        },
        {
            type: "microphone",
            id: "microphone-8",
            name: "Far",
            position: { x: 2.0, y: 1.0, z: 1.6 },
            orientation: FRONT,
        },
        { type: "microphoneSet", id: "set-9", name: "Array", members: ["microphone-7"] },
    ],
};

/** A space with a polygon in the plane x = 2, whose front is where x is larger. Its other side is cut by y = 3 */
export const DIVISION: DivisionFile = {
    version: "1",
    tolerance: 1.0e-4,
    settings: { walls: false, furniture: true },
    counts: { polygons: 1, planes: 2, nodes: 2, leaves: 3, cells: { air: 2, outside: 1 }, depth: 2 },
    planes: [
        [1, 0, 0, -2],
        [0, 1, 0, -3],
    ],
    nodes: [
        [0, -1, 1],
        [1, -2, -3],
    ],
    leaves: [
        { kind: "air", bounds: [2, 0, 0, 6, 5, 4], polygons: [0] },
        { kind: "outside", bounds: [0, 3, 0, 2, 5, 4], polygons: [0] },
        { kind: "air", bounds: [0, 0, 0, 2, 3, 4], polygons: [0] },
    ],
    polygons: [
        {
            plane: 0,
            acoustic: "brick",
            surfaces: [{ element: "room-1", surface: "wall-1" }],
            corners: [
                [2, 1, 0],
                [2, 4, 0],
                [2, 4, 2],
                [2, 1, 2],
            ],
        },
    ],
};

/** A backend that accepts all and changes nothing, but for the commands that `refusal` names */
export class FakeInteriorClient extends InteriorClient {
    public readonly commands: InteriorCommand[] = [];
    public readonly actions: string[] = [];
    public refusal: string | null = null;
    public interior = INTERIOR;
    public mesh = MESH;
    public files: readonly DerivedFile[] = [];
    public jobs: readonly RadiosityJob[] = [];
    public readonly readFiles: string[] = [];
    public readonly divisions: DivisionSettings[] = [];
    public division: unknown = DIVISION;
    public sounds: readonly SourceSound[] = [];
    /** What the next commands say that they add */
    public added: readonly string[] = [];
    private revision = 1;

    public override list(): Promise<readonly string[]> {
        return Promise.resolve(["Test"]);
    }

    public override listFurniture(): Promise<readonly CatalogPiece[]> {
        return Promise.resolve(FURNITURE);
    }

    public override create(name: string): Promise<InteriorState> {
        return this.getState(name);
    }

    public override getState(name: string): Promise<InteriorState> {
        const { revision } = this;
        return Promise.resolve({ name, revision, canUndo: revision > 1, canRedo: false, environment: this.interior });
    }

    public override getMesh(): Promise<InteriorMesh> {
        return Promise.resolve({ ...this.mesh, revision: this.revision });
    }

    public override execute(_name: string, _revision: number, command: InteriorCommand): Promise<CommandResult> {
        if (command.command === this.refusal) {
            return Promise.reject(new InteriorProblem("overlap", "room-1 and room-3 overlap"));
        }
        this.commands.push(command);
        return Promise.resolve(this.advance());
    }

    public override repeat(_name: string, _revision: number, action: "undo" | "redo"): Promise<CommandResult> {
        this.actions.push(action);
        return Promise.resolve(this.advance());
    }

    public override check(_name: string, _revision: number, command: InteriorCommand): Promise<CheckAnswer> {
        return command.command === this.refusal
            ? Promise.reject(new InteriorProblem("overlap", "room-1 and room-3 overlap"))
            : Promise.resolve({ result: this.resultOf(this.revision), outlines: [] });
    }

    public override exportMgf(name: string): Promise<ExportAnswer> {
        return this.refusal === "export"
            ? Promise.reject(new InteriorProblem("noModel", "There are no rooms nor corridors to export"))
            : Promise.resolve({
                  name,
                  file: { file: "scene.mgf", hash: "0", isStale: false },
                  content: { faces: 12, materials: 3, lights: 1 },
              });
    }

    public override divideSpace(name: string, settings: DivisionSettings): Promise<DivisionAnswer> {
        this.divisions.push(settings);
        return this.refusal === "bsp"
            ? Promise.reject(new InteriorProblem("noModel", "There are no rooms to divide"))
            : Promise.resolve({
                  name,
                  file: { file: "bsp.json", hash: "b" + this.divisions.length, isStale: false },
                  content: DIVISION.counts,
                  milliseconds: 4,
              });
    }

    public override listSounds(): Promise<readonly SourceSound[]> {
        return Promise.resolve(this.sounds);
    }

    public override listFiles(): Promise<readonly DerivedFile[]> {
        return Promise.resolve(this.files);
    }

    public override readFile(_name: string, file: string): Promise<Uint8Array> {
        this.readFiles.push(file);
        return Promise.resolve(
            file === "bsp.json" ? new TextEncoder().encode(JSON.stringify(this.division)) : new Uint8Array(1),
        );
    }

    public override listJobs(): Promise<readonly RadiosityJob[]> {
        return Promise.resolve(this.jobs);
    }

    public override computeRadiosity(
        name: string,
        quality: RadiosityQuality,
        device: RadiosityDevice,
    ): Promise<RadiosityJob> {
        if (this.refusal === "radiosity") {
            return Promise.reject(new InteriorProblem("noLights", "There is no light in the rooms of " + name));
        }
        const id = "radiosity-" + (this.jobs.length + 1);
        const job: RadiosityJob = { id, name, quality, device, state: "queued", iteration: 0, iterations: 6 };
        this.jobs = [...this.jobs, job];
        return Promise.resolve(job);
    }

    public override cancelJob(id: string): Promise<RadiosityJob> {
        this.jobs = this.jobs.map((job) => (job.id === id ? { ...job, state: "canceled" } : job));
        return Promise.resolve(this.jobs.find((job) => job.id === id)!);
    }

    private advance(): CommandResult {
        this.revision++;
        return this.resultOf(this.revision);
    }

    private resultOf(revision: number): CommandResult {
        return { revision, added: this.added, updated: [], removed: [], settings: false, notices: [] };
    }
}

/** The events of the backend, that the tests send */
export class FakeEventSource extends EventTarget {
    public isClosed = false;

    public close(): void {
        this.isClosed = true;
    }

    public send(type: string, data: object = {}): void {
        this.dispatchEvent(new MessageEvent(type, { data: JSON.stringify(data) }));
    }
}
