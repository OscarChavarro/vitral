import { FeedbackShapes } from "../EditorFeedback";
import type { InteriorCommand, LightKind } from "../InteriorTypes";
import { LightColor } from "../LightColor";
import { Planar } from "../Planar";
import { BuildTool, type ToolContext, type ToolPointer } from "./BuildTool";

/** Puts a lamp over the point of the floor that is under the pointer, or on the furniture that is there */
export class LightTool extends BuildTool {
    /** From what a desk lamp stands on to its light, as in the backend */
    private static readonly DESK_LAMP_HEIGHT = 0.35;
    private static readonly THICKNESS = 0.05;

    private command: InteriorCommand | null = null;
    private pointer: ToolPointer | null = null;

    public constructor(
        context: ToolContext,
        private readonly kind: Exclude<LightKind, "daylight">,
    ) {
        super(context);
    }

    public override move(pointer: ToolPointer): void {
        this.pointer = pointer;
        const isOnDesk = this.kind === "deskLamp";
        const place = isOnDesk ? pointer.picked?.point : undefined;
        const point = place ? { x: pointer.snap(place.x()), y: pointer.snap(place.y()) } : pointer.getGridPoint();
        if (point === null) {
            this.command = null;
            this.context.preview.clear();
            return;
        }
        const { values } = this.context;
        const isPanel = this.kind === "ceilingPanel";
        // The backend puts the panels at the height of their ceiling, and the desk lamps on what is under them
        const height = {
            ceilingPanel: 0.0,
            deskLamp: 0.0,
            lamp: values.lampHeight,
            hangingLamp: values.hangingLampHeight,
        }[this.kind];
        const sizeX = isPanel ? values.panelSizeX : isOnDesk ? values.deskLampSizeX : values.lampSizeX;
        const sizeY = isPanel ? values.panelSizeY : isOnDesk ? values.deskLampSizeY : values.lampSizeY;
        this.command = {
            command: "light_add",
            kind: this.kind,
            position: { ...point, z: height },
            yaw: values.lightYaw,
            sizeX,
            sizeY,
            color: LightColor.fromHex(values.lightColor),
            emittance: isOnDesk ? values.deskLampEmittance : values.lightEmittance,
        };
        const angle = (values.lightYaw * Math.PI) / 180.0;
        const outline = [
            [-sizeX, -sizeY],
            [sizeX, -sizeY],
            [sizeX, sizeY],
            [-sizeX, sizeY],
        ].map(([x, y]) => ({
            x: point.x + (x * Math.cos(angle) - y * Math.sin(angle)) / 2.0,
            y: point.y + (x * Math.sin(angle) + y * Math.cos(angle)) / 2.0,
        }));
        const bottom = isPanel
            ? (this.context.getScene()?.getInterior().defaultHeight ?? 0.0) - LightTool.THICKNESS
            : isOnDesk
              ? (place?.z() ?? 0.0) + LightTool.DESK_LAMP_HEIGHT
              : height;
        const volume = { element: "", outline, bottom, top: bottom + LightTool.THICKNESS };
        this.context.preview.show(this.command, [
            FeedbackShapes.ofOutline(volume, "pending"),
            FeedbackShapes.ofLoop(
                outline.map((corner) => Planar.lifted(corner, 0.0)),
                "pending",
            ),
        ]);
    }

    public override click(pointer: ToolPointer): void {
        this.move(pointer);
        if (this.command !== null) {
            void this.commit(this.command);
            this.command = null;
        }
    }

    public override pressKey(key: string): boolean {
        const turn = BuildTool.turnOf(key);
        if (turn === null) {
            return false;
        }
        const { values } = this.context;
        values.lightYaw = (values.lightYaw + turn + 360.0) % 360.0;
        if (this.pointer !== null) {
            this.move(this.pointer);
        }
        return true;
    }

    public override getHint(): string {
        const { place, name } = {
            ceilingPanel: { place: "over the floor", name: "panel in the ceiling" },
            lamp: { place: "over the floor", name: "lamp" },
            hangingLamp: { place: "over the floor", name: "lamp that hangs from the ceiling" },
            deskLamp: { place: "a table, or the floor,", name: "desk lamp" },
        }[this.kind];
        return `Click ${place} to put a ${name}. Q and E turn it; with Shift, a little.`;
    }
}
