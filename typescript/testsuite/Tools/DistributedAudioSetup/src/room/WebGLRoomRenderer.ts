import {
    ArrayList,
    ColorRgb,
    Gizmo2DDrawList,
    PointLight,
    RendererConfiguration,
    Vector3Dd,
    type Camera,
    type LabelImageProvider,
    type Matrix4x4d,
    type SimpleMaterial,
} from "@vitral/base";
import {
    WebGLGizmo2DDrawListRenderer,
    WebGLGizmo3DDrawListRenderer,
    WebGLLineRenderer,
    WebGLRendererConfigurationShaderSelector,
    WebGLTriangleMeshRenderer,
} from "@vitral/webgl";
import type { SoundEntry } from "../sounds/SoundEntry";
import type { Device } from "./Device";
import type { DeviceGizmos } from "./DeviceGizmos";
import type { DeviceModelPart } from "./DeviceModels";
import { MicrophoneSet } from "./MicrophoneSet";
import type { PlacedModel } from "./PlacedModel";
import type { Room } from "./Room";
import type { WorldLayer } from "./WorldLayer";

/** The copy of the room of the user, or the world whose sounds are computed */
export type WorldName = "real" | "virtual";

/** What is shown over the room while the user works on it */
export interface RoomFeedback {
    /** The device that would take the sound that is being dragged, or null */
    readonly dropTarget: Device | null;
    /** The circle on the floor of what a click would put, with a line to where it would look to, in radians; or null */
    readonly placing: { readonly radius: number; readonly point: Vector3Dd; readonly heading: number | null } | null;
}

/**
Draws a world: a grid of a meter in its floor with the X axis in red and the Y axis in green, its devices with their
names, and a circle on the floor under the selected device, the one that would take a sound and the place of a new
one.
*/
export class WebGLRoomRenderer {
    /** Each world has its own, to know in which one the user is */
    private static readonly BACKGROUNDS: Readonly<Record<WorldName, ColorRgb>> = {
        real: new ColorRgb(0.36, 0.38, 0.42),
        virtual: new ColorRgb(0.29, 0.34, 0.47),
    };
    private static readonly GRID = new ColorRgb(0.5, 0.53, 0.58);
    private static readonly AXIS_X = new ColorRgb(0.8, 0.25, 0.25);
    private static readonly AXIS_Y = new ColorRgb(0.3, 0.7, 0.3);
    private static readonly SELECTED = new ColorRgb(1.0, 0.8, 0.2);
    private static readonly DROP_TARGET = new ColorRgb(0.3, 1.0, 0.45);
    private static readonly LINK = new ColorRgb(0.75, 0.8, 0.88);
    private static readonly PLACING = new ColorRgb(0.45, 0.8, 1.0);
    private static readonly NAME = new ColorRgb(1.0, 1.0, 1.0);
    private static readonly SOUND = new ColorRgb(0.7, 0.88, 1.0);
    private static readonly SHADOW = new ColorRgb(0.0, 0.0, 0.0);
    private static readonly FONT_SIZE = 14;
    private static readonly LINE_HEIGHT = 18;
    private static readonly LONGEST_LABEL = 40;
    private static readonly CIRCLE_SIDES = 48;
    /** What is higher than this has a vertical line to the floor, in meters */
    private static readonly LOWEST_LINK = 0.02;
    /** The circles are a little over the grid, in meters */
    private static readonly CIRCLE_HEIGHT = 0.004;
    /** In radius of the circle */
    private static readonly HEADING_LENGTH = 1.8;

    private readonly quality = new RendererConfiguration();
    private readonly lights = new ArrayList<PointLight>();
    private readonly labels = new Gizmo2DDrawList();
    private readonly labelRenderer: WebGLGizmo2DDrawListRenderer;
    /** The one of each floor that was drawn, by half its side */
    private readonly grids = new Map<number, { readonly positions: Float32Array; readonly colors: Float32Array }>();

    public constructor(provider: LabelImageProvider) {
        this.labelRenderer = new WebGLGizmo2DDrawListRenderer(provider);
        this.quality.setShadingType(RendererConfiguration.SHADING_TYPE_PHONG);
        this.quality.setSurfaces(true);
        this.quality.setWires(false);
        this.quality.setTexture(false);
        this.lights.add(new PointLight(new Vector3Dd(-5.0, -9.0, 7.0), new ColorRgb(1.0, 1.0, 1.0)));
        this.lights.add(new PointLight(new Vector3Dd(8.0, 6.0, 7.0), new ColorRgb(0.7, 0.7, 0.75)));
    }

    /** Compiles the programs, so that a frame does not wait for the network */
    public async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await Promise.all([
            WebGLLineRenderer.prepare(gl),
            WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(gl, this.quality, false, false),
        ]);
    }

    /**
    @param pixelRatio pixels of the surface for each pixel of the page, for the size of the texts
    @param bottom height, in pixels of the surface, that is free over the bar of the player
    @param layer what the world has under its devices, or null
    */
    public async draw(
        gl: WebGL2RenderingContext,
        world: WorldName,
        room: Room,
        camera: Camera,
        feedback: RoomFeedback,
        gizmos: DeviceGizmos,
        pixelRatio: number,
        bottom: number,
        layer: WorldLayer | null,
    ): Promise<void> {
        const width = camera.getViewportXSize();
        const height = camera.getViewportYSize();
        const background = layer?.getBackground() ?? WebGLRoomRenderer.BACKGROUNDS[world];
        gl.viewport(0, 0, width, height);
        gl.enable(gl.DEPTH_TEST);
        gl.depthMask(true);
        gl.depthFunc(gl.LESS);
        gl.disable(gl.CULL_FACE);
        gl.clearColor(background.r(), background.g(), background.b(), 1.0);
        gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

        const projection = camera.calculateProjectionMatrix();
        const grid = this.gridOf(room.getHalfSide());
        // The floors of a layer are in the same plane, and hide it
        gl.depthMask(layer === null);
        await WebGLLineRenderer.drawLines(gl, projection, grid.positions, grid.colors, 1.0);
        gl.depthMask(true);
        await layer?.draw(gl, camera);
        for (const device of room.getDevices()) {
            const color = device.getKind() === "virtualSource" ? (layer?.getSourceColor() ?? null) : null;
            await this.drawModel(gl, camera, device, device === feedback.dropTarget, color);
        }
        for (const set of room.getSets()) {
            await this.drawModel(gl, camera, set, false, null);
        }
        await this.drawLinks(gl, projection, room, pixelRatio);
        await this.drawCircles(gl, projection, room, feedback, gizmos.isVisible(), pixelRatio);
        await layer?.drawFeedback(gl, camera, pixelRatio);
        this.labels.clear();
        for (const { place, text } of layer?.listLabels() ?? []) {
            const point = camera.projectPoint(place);
            if (point !== null) {
                this.addText(point.x(), point.y(), text, WebGLRoomRenderer.NAME, pixelRatio);
            }
        }
        for (const device of room.getDevices()) {
            // The microphones of a set are near one another: the name of the set is enough
            if (room.setOf(device) === null || device === room.getSelected()) {
                this.addLabel(camera, device, WebGLRoomRenderer.labelOf(device.getSound()), pixelRatio);
            }
        }
        for (const set of room.getSets()) {
            if (set.canBePlaced() && !set.getMembers().some((member) => member === room.getSelected())) {
                this.addLabel(camera, set, null, pixelRatio);
            }
        }
        await this.labelRenderer.draw(gl, this.labels, 0, 0, width, height, width, height);
        await gizmos.draw(gl, this.labelRenderer, pixelRatio, bottom);
    }

    public dispose(gl: WebGL2RenderingContext): void {
        this.labelRenderer.disposeGlResources(gl);
        WebGLLineRenderer.release(gl);
        WebGLGizmo3DDrawListRenderer.dispose(gl);
        WebGLRendererConfigurationShaderSelector.dispose(gl);
    }

    /** Draws the pieces of a model that are in a place */
    private async drawModel(
        gl: WebGL2RenderingContext,
        camera: Camera,
        model: PlacedModel,
        isDropTarget: boolean,
        color: ColorRgb | null,
    ): Promise<void> {
        for (const body of model.getBodies()) {
            const mesh = body.getGeometry() as DeviceModelPart["mesh"];
            const own = body.getMaterial()!;
            const material = color === null ? own : WebGLRoomRenderer.painted(own, color);
            await WebGLTriangleMeshRenderer.draw(
                gl,
                mesh,
                camera,
                this.lights,
                isDropTarget ? WebGLRoomRenderer.lighted(material) : material,
                this.quality,
                null,
                null,
                body.getTransformationMatrix(),
            );
        }
    }

    /** The same material with other color */
    private static painted(material: SimpleMaterial, color: ColorRgb): SimpleMaterial {
        return material.withAmbient(color).withDiffuse(color);
    }

    /** The material of the device that would take a sound */
    private static lighted(material: SimpleMaterial): SimpleMaterial {
        const color = WebGLRoomRenderer.DROP_TARGET;
        const ambient = material.getAmbient();
        return material.withAmbient(
            new ColorRgb(ambient.r() + 0.2 * color.r(), ambient.g() + 0.2 * color.g(), ambient.b() + 0.2 * color.b()),
        );
    }

    /** The vertical lines from what is in the air to the floor, and the ones from a set to its microphones */
    private async drawLinks(
        gl: WebGL2RenderingContext,
        projection: Matrix4x4d,
        room: Room,
        pixelRatio: number,
    ): Promise<void> {
        const positions: number[] = [];
        const colors: number[] = [];
        const color = WebGLRoomRenderer.LINK;
        const add = (from: Vector3Dd, to: Vector3Dd): void => {
            positions.push(from.x(), from.y(), from.z(), to.x(), to.y(), to.z());
            colors.push(color.r(), color.g(), color.b(), color.r(), color.g(), color.b());
        };
        const heads = room.getSets().filter((set) => set.isHead());
        const alone = room.getDevices().filter((device) => !room.setOf(device)?.isHead());
        for (const model of [...alone, ...heads]) {
            const position = model.getPosition();
            if (Math.abs(position.z()) > WebGLRoomRenderer.LOWEST_LINK) {
                add(position, new Vector3Dd(position.x(), position.y(), 0.0));
            }
        }
        for (const set of room.getSets()) {
            set.getMembers().forEach((member) => add(set.getPosition(), member.getPosition()));
        }
        await WebGLLineRenderer.drawLines(
            gl,
            projection,
            new Float32Array(positions),
            new Float32Array(colors),
            pixelRatio,
        );
    }

    private static hasPlace(target: Device | MicrophoneSet): boolean {
        return !(target instanceof MicrophoneSet) || target.canBePlaced();
    }

    private async drawCircles(
        gl: WebGL2RenderingContext,
        projection: Matrix4x4d,
        room: Room,
        feedback: RoomFeedback,
        isGizmoShown: boolean,
        pixelRatio: number,
    ): Promise<void> {
        const positions: number[] = [];
        const colors: number[] = [];
        const add = (center: Vector3Dd, radius: number, color: ColorRgb): void =>
            WebGLRoomRenderer.addCircle(positions, colors, center, radius, color);
        const target = feedback.dropTarget;
        const selected = room.getSelected();
        if (selected !== null && selected !== target && !isGizmoShown && WebGLRoomRenderer.hasPlace(selected)) {
            add(selected.getPosition(), selected.getRadius(), WebGLRoomRenderer.SELECTED);
        }
        if (target !== null) {
            add(target.getPosition(), target.getRadius(), WebGLRoomRenderer.DROP_TARGET);
        }
        if (feedback.placing !== null) {
            const { point, radius, heading } = feedback.placing;
            add(point, radius, WebGLRoomRenderer.PLACING);
            if (heading !== null) {
                const length = WebGLRoomRenderer.HEADING_LENGTH * radius;
                const end = [point.x() + length * Math.cos(heading), point.y() + length * Math.sin(heading)] as const;
                const height = WebGLRoomRenderer.CIRCLE_HEIGHT;
                const color = WebGLRoomRenderer.PLACING;
                WebGLRoomRenderer.addSegment(positions, colors, [point.x(), point.y()], [...end], color, height);
            }
        }
        await WebGLLineRenderer.drawLines(
            gl,
            projection,
            new Float32Array(positions),
            new Float32Array(colors),
            2.0 * pixelRatio,
        );
    }

    private static labelOf(sound: SoundEntry | null): string | null {
        return sound === null ? null : sound.isLost === true ? "Not found: " + sound.name : sound.name;
    }

    /** Writes over a device or a set its name and the one of its sound */
    private addLabel(camera: Camera, model: PlacedModel, sound: string | null, pixelRatio: number): void {
        const point = camera.projectPoint(model.getTop());
        if (point === null) {
            return;
        }
        if (sound !== null) {
            this.addText(point.x(), point.y(), sound, WebGLRoomRenderer.SOUND, pixelRatio);
        }
        const nameLine = sound === null ? 0 : WebGLRoomRenderer.LINE_HEIGHT * pixelRatio;
        this.addText(point.x(), point.y() - nameLine, model.getName(), WebGLRoomRenderer.NAME, pixelRatio);
    }

    private addText(x: number, y: number, text: string, color: ColorRgb, pixelRatio: number): void {
        const longest = WebGLRoomRenderer.LONGEST_LABEL;
        const shown = text.length > longest ? text.substring(0, longest - 1) + "…" : text;
        const fontSize = Math.round(WebGLRoomRenderer.FONT_SIZE * pixelRatio);
        const center = Gizmo2DDrawList.Alignment.CENTER;
        this.labels.addOverlayLabel(x + pixelRatio, y + pixelRatio, shown, WebGLRoomRenderer.SHADOW, fontSize, center);
        this.labels.addOverlayLabel(x, y, shown, color, fontSize, center);
    }

    private gridOf(half: number): { readonly positions: Float32Array; readonly colors: Float32Array } {
        let grid = this.grids.get(half);
        if (grid === undefined) {
            const positions: number[] = [];
            const colors: number[] = [];
            WebGLRoomRenderer.addGrid(positions, colors, half);
            grid = { positions: new Float32Array(positions), colors: new Float32Array(colors) };
            this.grids.set(half, grid);
        }
        return grid;
    }

    /** Each line is made of segments of a meter: some drivers lose a line that starts behind the camera */
    private static addGrid(positions: number[], colors: number[], half: number): void {
        const renderer = WebGLRoomRenderer;
        for (let i = -half; i <= half; i++) {
            const alongX = i === 0 ? renderer.AXIS_X : renderer.GRID;
            const alongY = i === 0 ? renderer.AXIS_Y : renderer.GRID;
            for (let j = -half; j < half; j++) {
                renderer.addSegment(positions, colors, [j, i], [j + 1, i], alongX);
                renderer.addSegment(positions, colors, [i, j], [i, j + 1], alongY);
            }
        }
    }

    private static addCircle(
        positions: number[],
        colors: number[],
        center: Vector3Dd,
        radius: number,
        color: ColorRgb,
    ): void {
        const sides = WebGLRoomRenderer.CIRCLE_SIDES;
        const pointAt = (i: number): [number, number] => {
            const angle = (2.0 * Math.PI * i) / sides;
            return [center.x() + radius * Math.cos(angle), center.y() + radius * Math.sin(angle)];
        };
        for (let i = 0; i < sides; i++) {
            const height = WebGLRoomRenderer.CIRCLE_HEIGHT;
            WebGLRoomRenderer.addSegment(positions, colors, pointAt(i), pointAt(i + 1), color, height);
        }
    }

    private static addSegment(
        positions: number[],
        colors: number[],
        from: [number, number],
        to: [number, number],
        color: ColorRgb,
        height = 0.0,
    ): void {
        positions.push(from[0], from[1], height, to[0], to[1], height);
        colors.push(color.r(), color.g(), color.b(), color.r(), color.g(), color.b());
    }
}
