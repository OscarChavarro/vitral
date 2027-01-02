import { FurnitureCatalog, type FurnitureSizes } from "./FurnitureCatalog";
import type {
    CatalogPiece,
    FurnitureElement,
    Interior,
    InteriorCommand,
    InteriorElement,
    LightElement,
    RoomElement,
    SpaceOrientation,
    SpacePoint,
} from "./InteriorTypes";
import { LightColor } from "./LightColor";
import { SoundPath } from "../sounds/SoundPath";
import type { ToolValues } from "./tools/BuildTool";

/** A value that is shown in the bar and can be changed there */
export interface PropertyField {
    readonly id: string;
    readonly label: string;
    readonly kind: "number" | "text" | "flag" | "choice" | "color";
    readonly value: string | number | boolean;
    /** Of a number */
    readonly smallest?: number;
    readonly largest?: number;
    readonly step?: number;
    /** Of a choice: the value and the text of each one */
    readonly options?: readonly (readonly [string, string])[];
}

/** The tools that have values of their own */
export type ValuedTool =
    | "room"
    | "polygon"
    | "corridor"
    | "partition"
    | "door"
    | "window"
    | "passage"
    | "ceilingPanel"
    | "lamp"
    | "hangingLamp"
    | "deskLamp"
    | "daylight";

/** The tools of sound that put something, which have values too */
export type SoundPlacingTool = "virtualSource" | "virtualMicrophone" | "head";

/** The fields of the tools and of the elements, and the commands that change an element with them */
export class ElementFields {
    /** Before the name of a size of a piece of furniture */
    public static readonly SIZE_PREFIX = "size:";
    private static readonly INHERITED = "";
    private static readonly STEP = 0.05;
    private static readonly NO_SOUND = "";
    private static readonly CAN_BE_ZERO: readonly (keyof ToolValues)[] = [
        "partitionHeight",
        "windowSill",
        "sourceHeight",
        "microphoneHeight",
        "headHeight",
    ];
    private static readonly TOOL_FIELDS: Readonly<
        Record<ValuedTool | SoundPlacingTool, readonly (readonly [keyof ToolValues, string])[]>
    > = {
        room: [
            ["sizeX", "Size X"],
            ["sizeY", "Size Y"],
            ["roomHeight", "Height"],
        ],
        polygon: [["roomHeight", "Height"]],
        corridor: [
            ["corridorWidth", "Width"],
            ["corridorHeight", "Height"],
        ],
        partition: [
            ["partitionThickness", "Thickness"],
            ["partitionHeight", "Height (0: the room)"],
        ],
        door: [
            ["doorWidth", "Width"],
            ["doorHeight", "Height"],
            ["isDoorOpen", "Open"],
        ],
        window: [
            ["windowWidth", "Width"],
            ["windowHeight", "Height"],
            ["windowSill", "Sill"],
        ],
        passage: [
            ["passageWidth", "Width"],
            ["passageHeight", "Height"],
        ],
        ceilingPanel: [
            ["panelSizeX", "Size X"],
            ["panelSizeY", "Size Y"],
            ["lightYaw", "Angle"],
            ["lightEmittance", "W/m²"],
            ["lightColor", "Color"],
        ],
        lamp: [
            ["lampSizeX", "Size X"],
            ["lampSizeY", "Size Y"],
            ["lampHeight", "Height"],
            ["lightYaw", "Angle"],
            ["lightEmittance", "W/m²"],
            ["lightColor", "Color"],
        ],
        hangingLamp: [
            ["lampSizeX", "Size X"],
            ["lampSizeY", "Size Y"],
            ["hangingLampHeight", "Height"],
            ["lightYaw", "Angle"],
            ["lightEmittance", "W/m²"],
            ["lightColor", "Color"],
        ],
        deskLamp: [
            ["deskLampSizeX", "Size X"],
            ["deskLampSizeY", "Size Y"],
            ["lightYaw", "Angle"],
            ["deskLampEmittance", "W/m²"],
            ["lightColor", "Color"],
        ],
        daylight: [
            ["daylightEmittance", "W/m²"],
            ["daylightColor", "Color"],
        ],
        virtualSource: [
            ["sourceHeight", "Height"],
            ["soundYaw", "Angle"],
        ],
        virtualMicrophone: [
            ["microphoneHeight", "Height"],
            ["soundYaw", "Angle"],
        ],
        head: [
            ["headHeight", "Height"],
            ["soundYaw", "Angle"],
        ],
    };

    private constructor() {}

    public static ofTool(tool: ValuedTool | SoundPlacingTool, values: ToolValues): readonly PropertyField[] {
        return ElementFields.TOOL_FIELDS[tool].map(([id, label]) => {
            const value = values[id];
            if (typeof value === "string") {
                return { id, label, kind: "color", value };
            }
            if (id === "lightYaw" || id === "soundYaw") {
                return ElementFields.angle(id, label, value as number);
            }
            if (id.endsWith("Emittance")) {
                return ElementFields.emittance(id, label, value as number);
            }
            return typeof value === "boolean"
                ? { id, label, kind: "flag", value }
                : ElementFields.measure(id, label, value as number, ElementFields.CAN_BE_ZERO.includes(id));
        });
    }

    /** The fields of the piece that is going to be put */
    public static ofPiece(piece: CatalogPiece, values: ToolValues): readonly PropertyField[] {
        return [
            ...ElementFields.sizesOfPiece(piece, values.furnitureSizes),
            piece.place === "wall"
                ? ElementFields.measure("furnitureElevation", "Over the floor", values.furnitureElevation, true)
                : ElementFields.angle("furnitureYaw", "Angle", values.furnitureYaw),
        ];
    }

    public static ofElement(
        element: InteriorElement,
        interior: Interior,
        catalog = new FurnitureCatalog(),
    ): readonly PropertyField[] {
        const { measure } = ElementFields;
        const name: PropertyField = { id: "name", label: "Name", kind: "text", value: element.name };
        switch (element.type) {
            case "room": {
                const sizes = ElementFields.sizesOf(element);
                return [
                    name,
                    ...(sizes === null
                        ? []
                        : [measure("sizeX", "Size X", sizes.x), measure("sizeY", "Size Y", sizes.y)]),
                    measure("height", "Height", element.height),
                    ...ElementFields.materialsOf(element.materials, interior),
                ];
            }
            case "corridor":
                return [
                    name,
                    measure("width", "Width", element.width),
                    measure("height", "Height", element.height),
                    ...ElementFields.materialsOf(element.materials, interior),
                ];
            case "partition":
                return [
                    name,
                    measure("thickness", "Thickness", element.thickness),
                    measure("height", "Height", element.height),
                ];
            case "opening":
                return [
                    name,
                    measure("distance", "From the corner", element.distance),
                    measure("width", "Width", element.width),
                    measure("height", "Height", element.height),
                    ...(element.kind === "window" ? [measure("sill", "Sill", element.sill, true)] : []),
                    ...(element.kind === "door"
                        ? [{ id: "open", label: "Open", kind: "flag", value: element.open === true } as const]
                        : []),
                ];
            case "furniture":
                return [name, ...ElementFields.ofFurniture(element, interior, catalog.find(element.kind))];
            case "light":
                return [name, ...ElementFields.ofLight(element)];
            case "paint":
                return [
                    name,
                    {
                        id: "material",
                        label: "Material",
                        kind: "choice",
                        value: element.material,
                        options: interior.materials.map((material) => [material.id, material.name] as const),
                    },
                ];
            case "source": {
                const sound: PropertyField = {
                    id: "sound",
                    label: "Sound",
                    kind: "choice",
                    value: element.sound ?? ElementFields.NO_SOUND,
                    options: [
                        [ElementFields.NO_SOUND, "None"],
                        ...(element.sound === undefined
                            ? []
                            : [[element.sound, SoundPath.nameOf(element.sound)] as const]),
                    ],
                };
                return [name, ...ElementFields.ofPose(element), sound];
            }
            case "microphone":
                return [name, ...ElementFields.ofPose(element)];
            case "microphoneSet":
                return [name, ...(element.head === undefined ? [] : ElementFields.ofPose(element.head))];
        }
    }

    /** @returns the command that gives a value to a field of an element, or null when nothing changes */
    public static commandFor(
        element: InteriorElement,
        interior: Interior,
        id: string,
        value: string | number | boolean,
        catalog = new FurnitureCatalog(),
    ): InteriorCommand | null {
        const before = ElementFields.ofElement(element, interior, catalog).find((field) => field.id === id);
        if (before === undefined || before.value === value) {
            return null;
        }
        if (element.type === "room" && (id === "sizeX" || id === "sizeY")) {
            return ElementFields.resize(element, id, Number(value) - Number(before.value));
        }
        if (element.type === "light" && id === "color") {
            return ElementFields.update(element, { color: LightColor.fromHex(String(value)) });
        }
        if (element.type === "furniture" && id.startsWith(ElementFields.SIZE_PREFIX)) {
            const size = id.substring(ElementFields.SIZE_PREFIX.length);
            return ElementFields.update(element, { parameters: { ...element.parameters, [size]: value } });
        }
        if (id === "height" && (element.type === "light" || element.type === "furniture")) {
            return ElementFields.update(element, { position: { ...element.position, z: value } });
        }
        if (element.type === "source" && id === "sound") {
            const sound = value === ElementFields.NO_SOUND ? null : value;
            return { command: "source_set_sound", element: element.id, sound };
        }
        if (element.type === "source" || element.type === "microphone" || element.type === "microphoneSet") {
            const change = Number((Number(value) - Number(before.value)).toFixed(6));
            if (id === "height") {
                const offset = { offsetX: 0.0, offsetY: 0.0, offsetZ: change };
                return { command: "element_move", element: element.id, ...offset, snap: false };
            }
            if (id === "yaw") {
                return { command: "element_turn", element: element.id, angle: change };
            }
        }
        if (id.startsWith("material:")) {
            const surface = id.substring("material:".length);
            return value === ElementFields.INHERITED
                ? { command: "surface_clear", element: element.id, surface }
                : { command: "surface_set_material", element: element.id, surface, material: value };
        }
        return ElementFields.update(element, { [id]: value });
    }

    private static update(element: InteriorElement, properties: Readonly<Record<string, unknown>>): InteriorCommand {
        return { command: "element_update", element: element.id, properties };
    }

    private static ofPose(pose: {
        readonly position: SpacePoint;
        readonly orientation: SpaceOrientation;
    }): readonly PropertyField[] {
        return [
            ElementFields.measure("height", "Height", pose.position.z, true),
            ElementFields.angle("yaw", "Angle", pose.orientation.yaw),
        ];
    }

    private static ofFurniture(
        element: FurnitureElement,
        interior: Interior,
        piece: CatalogPiece | null,
    ): readonly PropertyField[] {
        if (piece === null) {
            return [];
        }
        return [
            ...ElementFields.sizesOfPiece(piece, element.parameters),
            piece.place === "wall"
                ? ElementFields.measure("height", "Over the floor", element.position.z, true)
                : ElementFields.angle("yaw", "Angle", element.yaw),
            ...piece.slots.map(({ name, material }) =>
                ElementFields.materialField(name, ElementFields.titled(name), material, element.materials, interior),
            ),
            { id: "acoustic", label: "In the sound", kind: "flag", value: element.acoustic },
        ];
    }

    private static sizesOfPiece(piece: CatalogPiece, sizes: FurnitureSizes): readonly PropertyField[] {
        return piece.parameters.map(({ name, minimum, maximum }) => ({
            ...ElementFields.measure(
                ElementFields.SIZE_PREFIX + name,
                ElementFields.titled(name),
                FurnitureCatalog.sizeOf(piece, sizes, name),
            ),
            smallest: minimum,
            largest: maximum,
        }));
    }

    private static titled(name: string): string {
        return name.charAt(0).toUpperCase() + name.substring(1);
    }

    private static ofLight(light: LightElement): readonly PropertyField[] {
        const { kind, sizeX, sizeY, position } = light;
        const { measure, angle, emittance } = ElementFields;
        return [
            ...(sizeX === undefined || sizeY === undefined
                ? []
                : [measure("sizeX", "Size X", sizeX), measure("sizeY", "Size Y", sizeY)]),
            ...((kind === "lamp" || kind === "hangingLamp") && position !== undefined
                ? [measure("height", "Height", position.z, true)]
                : []),
            ...(kind === "daylight" ? [] : [angle("yaw", "Angle", light.yaw)]),
            emittance("emittance", "W/m²", light.emittance),
            { id: "color", label: "Color", kind: "color", value: LightColor.toHex(light.color) },
        ];
    }

    private static angle(id: string, label: string, value: number): PropertyField {
        return { id, label, kind: "number", value, smallest: -360.0, step: 15.0 };
    }

    private static emittance(id: string, label: string, value: number): PropertyField {
        return { id, label, kind: "number", value, smallest: 0.0, step: 10.0 };
    }

    /** The sizes of a room that is a rectangle along the axes, or null */
    private static sizesOf(room: RoomElement): { readonly x: number; readonly y: number } | null {
        const { corners } = room;
        const isRectangle =
            corners.length === 4 &&
            corners.every((corner, i) => {
                const next = corners[(i + 1) % 4];
                const afterNext = corners[(i + 2) % 4];
                return corner.x === next.x ? next.y === afterNext.y : corner.y === next.y && next.x === afterNext.x;
            });
        const sizeOf = (values: number[]): number => Number((Math.max(...values) - Math.min(...values)).toFixed(6));
        return isRectangle
            ? { x: sizeOf(corners.map((corner) => corner.x)), y: sizeOf(corners.map((corner) => corner.y)) }
            : null;
    }

    /** Moves the wall of the largest X or Y */
    private static resize(room: RoomElement, id: "sizeX" | "sizeY", distance: number): InteriorCommand {
        const axis = id === "sizeX" ? "x" : "y";
        const largest = Math.max(...room.corners.map((corner) => corner[axis]));
        const first = room.corners.find(
            (corner, i) => corner[axis] === largest && room.corners[(i + 1) % 4][axis] === largest,
        )!;
        // A size that is typed is the one that is wanted, also out of the grid
        return {
            command: "wall_move",
            element: room.id,
            surface: "wall-" + first.id,
            distance: Number(distance.toFixed(6)),
            snap: false,
        };
    }

    private static materialsOf(given: Readonly<Record<string, string>>, interior: Interior): readonly PropertyField[] {
        return [
            ["floor", "Floor", "floor"],
            ["walls", "Walls", "wall"],
            ["ceiling", "Ceiling", "ceiling"],
        ].map(([surface, label, kind]) =>
            ElementFields.materialField(surface, label, interior.defaultMaterials[kind], given, interior),
        );
    }

    /** @param usual the material of who does not say another */
    private static materialField(
        surface: string,
        label: string,
        usual: string,
        given: Readonly<Record<string, string>>,
        interior: Interior,
    ): PropertyField {
        const name = interior.materials.find((material) => material.id === usual)?.name ?? "";
        return {
            id: "material:" + surface,
            label,
            kind: "choice",
            value: given[surface] ?? ElementFields.INHERITED,
            options: [
                [ElementFields.INHERITED, "Usual: " + name] as const,
                ...interior.materials.map((material) => [material.id, material.name] as const),
            ],
        };
    }

    private static measure(id: string, label: string, value: number, canBeZero = false): PropertyField {
        return {
            id,
            label,
            kind: "number",
            value,
            smallest: canBeZero ? 0.0 : ElementFields.STEP,
            step: ElementFields.STEP,
        };
    }
}
