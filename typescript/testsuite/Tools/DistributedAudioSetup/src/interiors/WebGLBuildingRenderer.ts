import { Vector3Dd, type Camera } from "@vitral/base";
import { WebGLColoredPrimitiveRenderer, WebGLLineRenderer } from "@vitral/webgl";
import { BuildingScene, type ScenePolygon, type SurfaceColor, type WallView } from "./BuildingScene";
import { LampShading } from "./LampShading";
import type { RadiosityMesh } from "./RadiosityMesh";
import { WebGLRadiosityRenderer } from "./WebGLRadiosityRenderer";
import type { EditorFeedback, FeedbackHighlight, FeedbackKind } from "./EditorFeedback";

type Color = readonly [number, number, number];

/** The triangles of some pieces, as `WebGLColoredPrimitiveRenderer` takes them */
interface TriangleBatch {
    readonly positions: Float32Array;
    readonly colors: Float32Array;
}

/**
Draws a `BuildingScene` with flat colors: each piece has the light of its direction. With lamps in the building, the view
of the materials has also their light (`LampShading`); the one of the radiosity has the light that was
computed. The red view is the one of the figures of [FUNK1998].
*/
export class WebGLBuildingRenderer {
    private static readonly RED: Color = [0.62, 0.1, 0.09];
    /** What is seen where a wall is cut */
    private static readonly CUT: Readonly<Record<SurfaceColor, Color>> = {
        materials: [0.2, 0.22, 0.26],
        red: [0.24, 0.04, 0.04],
        radiosity: [0.2, 0.22, 0.26],
    };
    private static readonly GRID: Readonly<Record<Exclude<SurfaceColor, "radiosity">, Color>> = {
        materials: [0.45, 0.48, 0.54],
        red: [0.5, 0.2, 0.18],
    };
    private static readonly KINDS: Readonly<Record<FeedbackKind, Color>> = {
        valid: [0.35, 0.85, 1.0],
        pending: [0.75, 0.8, 0.88],
        invalid: [1.0, 0.25, 0.2],
        selected: [1.0, 0.8, 0.2],
        hint: [0.6, 1.0, 0.7],
    };
    private static readonly LIGHT = new Vector3Dd(0.35, -0.55, 0.76).normalized();
    private static readonly SHADE = 0.55;
    /** In the red view the floor stands out from the walls, as in the figures */
    private static readonly RED_WALL = 0.6;
    /** In the red view what gives light is white, as the sources */
    private static readonly RED_LAMP: Color = [0.95, 0.95, 0.95];
    private static readonly HIGHLIGHT_WEIGHT = 0.4;
    private static readonly FULL_LIGHT: Color = [1.0, 1.0, 1.0];
    private static readonly AREA_OPACITY = 0.22;
    private static readonly GRID_BIAS = -1.0e-5;
    private static readonly GRID_STEP = 1.0;

    private readonly radiosityRenderer = new WebGLRadiosityRenderer();
    /** The pieces change only with the building and with what is marked: they are kept between frames */
    private batches: { readonly key: string; readonly scene: BuildingScene; readonly parts: TriangleBatch[] } | null =
        null;
    private shading: { readonly scene: BuildingScene; readonly lamps: LampShading } | null = null;
    private grid: { readonly scene: BuildingScene; readonly positions: Float32Array } | null = null;

    public static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await Promise.all([WebGLColoredPrimitiveRenderer.prepare(gl), WebGLLineRenderer.prepare(gl)]);
    }

    /** @param radiosity for its view, where its building is drawn and not the scene; null in the other views */
    public async draw(
        gl: WebGL2RenderingContext,
        camera: Camera,
        current: BuildingScene,
        walls: WallView,
        coloring: SurfaceColor,
        highlights: readonly FeedbackHighlight[],
        radiosity: RadiosityMesh | null = null,
    ): Promise<void> {
        const scene = radiosity?.scene ?? current;
        const projection = camera.calculateProjectionMatrix();
        const [shown, cut, inside] = this.buildBatches(scene, walls, coloring, highlights, camera.getFront());
        gl.enable(gl.CULL_FACE);
        gl.cullFace(gl.BACK);
        if (radiosity !== null) {
            this.radiosityRenderer.draw(gl, camera, radiosity, walls === "cutaway", walls === "down");
        }
        for (const batch of [shown, cut]) {
            await WebGLColoredPrimitiveRenderer.draw(gl, projection, gl.TRIANGLES, batch.positions, batch.colors);
        }
        gl.cullFace(gl.FRONT);
        await WebGLColoredPrimitiveRenderer.draw(gl, projection, gl.TRIANGLES, inside.positions, inside.colors);
        gl.cullFace(gl.BACK);
        gl.disable(gl.CULL_FACE);
        if (walls !== "inside" && coloring !== "radiosity") {
            await this.drawGrid(gl, camera, scene, coloring);
        }
    }

    /** Draws the shapes of the gestures over all */
    public async drawFeedback(
        gl: WebGL2RenderingContext,
        camera: Camera,
        feedback: EditorFeedback,
        pixelRatio: number,
    ): Promise<void> {
        const projection = camera.calculateProjectionMatrix();
        gl.disable(gl.DEPTH_TEST);
        gl.enable(gl.BLEND);
        gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
        for (const { areas, lines, kind } of feedback.shapes) {
            const color = WebGLBuildingRenderer.KINDS[kind];
            for (const area of areas) {
                await this.drawArea(gl, camera, area, color);
            }
            await WebGLLineRenderer.drawLines(
                gl,
                projection,
                WebGLBuildingRenderer.flatten(lines),
                new Float32Array(lines.flatMap(() => [...color])),
                2.0 * pixelRatio,
            );
        }
        gl.disable(gl.BLEND);
        gl.enable(gl.DEPTH_TEST);
    }

    /**
    Fills a polygon that may be concave: a pixel is inside when the triangles of a fan cover it an odd number of times,
    which the stencil buffer counts
    */
    private async drawArea(
        gl: WebGL2RenderingContext,
        camera: Camera,
        area: readonly Vector3Dd[],
        color: Color,
    ): Promise<void> {
        const positions = WebGLBuildingRenderer.flatten(area);
        const colors = new Float32Array(area.flatMap(() => [...color, WebGLBuildingRenderer.AREA_OPACITY]));
        const projection = camera.calculateProjectionMatrix();
        gl.enable(gl.STENCIL_TEST);
        gl.clearStencil(0);
        gl.clear(gl.STENCIL_BUFFER_BIT);
        gl.stencilFunc(gl.ALWAYS, 0, 1);
        gl.stencilOp(gl.KEEP, gl.INVERT, gl.INVERT);
        gl.colorMask(false, false, false, false);
        await WebGLColoredPrimitiveRenderer.draw(gl, projection, gl.TRIANGLE_FAN, positions, colors);
        gl.colorMask(true, true, true, true);
        gl.stencilFunc(gl.EQUAL, 1, 1);
        // Each pixel is painted once
        gl.stencilOp(gl.KEEP, gl.ZERO, gl.ZERO);
        await WebGLColoredPrimitiveRenderer.draw(gl, projection, gl.TRIANGLE_FAN, positions, colors);
        gl.disable(gl.STENCIL_TEST);
    }

    private async drawGrid(
        gl: WebGL2RenderingContext,
        camera: Camera,
        scene: BuildingScene,
        coloring: Exclude<SurfaceColor, "radiosity">,
    ): Promise<void> {
        if (this.grid?.scene !== scene) {
            const lines = scene.listFloorLines(WebGLBuildingRenderer.GRID_STEP);
            this.grid = { scene, positions: WebGLBuildingRenderer.flatten(lines) };
        }
        const { positions } = this.grid;
        const color = WebGLBuildingRenderer.GRID[coloring];
        const colors = Float32Array.from(positions, (_, i) => color[i % 3]);
        const bias = WebGLBuildingRenderer.GRID_BIAS;
        await WebGLLineRenderer.drawLines(gl, camera.calculateProjectionMatrix(), positions, colors, 1.0, bias);
    }

    /** The pieces that are shown, the ones that are cut, and the last ones again with the color of the cut */
    private buildBatches(
        scene: BuildingScene,
        walls: WallView,
        coloring: SurfaceColor,
        highlights: readonly FeedbackHighlight[],
        viewDirection: Vector3Dd,
    ): TriangleBatch[] {
        const view = scene.getView(walls);
        const isCut = walls === "cutaway";
        const shown = isCut
            ? view.shown.filter((polygon) => BuildingScene.isSeenFrom(polygon, viewDirection))
            : view.shown;
        const key = JSON.stringify([walls, coloring, highlights, shown.length, viewDirection.toString()]);
        if (this.batches?.key !== key || this.batches.scene !== scene) {
            const colorOf = (polygon: ScenePolygon): Color =>
                WebGLBuildingRenderer.colorOf(polygon, coloring, highlights);
            const lamps = coloring === "materials" ? this.getShading(scene) : null;
            // What is out of the building has no light computed. From above a lamp is known by its color, as in the other
            // views: what was computed there is the dark top of its box
            const isLit = coloring === "radiosity";
            const isDrawn = (polygon: ScenePolygon): boolean =>
                !isLit || polygon.element === null || (walls !== "inside" && BuildingScene.isLamp(polygon));
            const cutColor = WebGLBuildingRenderer.CUT[coloring];
            this.batches = {
                key,
                scene,
                parts: [
                    WebGLBuildingRenderer.triangulate(shown.filter(isDrawn), colorOf, lamps),
                    WebGLBuildingRenderer.triangulate(view.cut.filter(isDrawn), colorOf, lamps),
                    WebGLBuildingRenderer.triangulate(view.cut, () => cutColor, null),
                ],
            };
        }
        return this.batches.parts;
    }

    /** @returns null when there are no lamps */
    private getShading(scene: BuildingScene): LampShading | null {
        if (this.shading?.scene !== scene) {
            this.shading = { scene, lamps: new LampShading(scene) };
        }
        return this.shading.lamps.hasLamps() ? this.shading.lamps : null;
    }

    private static colorOf(
        polygon: ScenePolygon,
        coloring: SurfaceColor,
        highlights: readonly FeedbackHighlight[],
    ): Color {
        const { LIGHT, SHADE, HIGHLIGHT_WEIGHT, KINDS, RED } = WebGLBuildingRenderer;
        const light = 1.0 - SHADE * (0.5 - 0.5 * polygon.normal.dotProduct(LIGHT));
        const isRed = coloring === "red";
        const strength = isRed && Math.abs(polygon.normal.z()) < 0.5 ? WebGLBuildingRenderer.RED_WALL * light : light;
        const isRedLamp = isRed && BuildingScene.isLamp(polygon);
        const own = isRedLamp
            ? WebGLBuildingRenderer.RED_LAMP
            : polygon.emittance !== null && !isRed
              ? polygon.color
              : (isRed ? RED : polygon.color).map((value) => value * strength);
        const mark = highlights.find(
            ({ element, surface }) =>
                (element === polygon.element || element === polygon.light) &&
                (surface === null || surface === polygon.surface),
        );
        const mixed =
            mark === undefined ? own : own.map((value, i) => value + HIGHLIGHT_WEIGHT * (KINDS[mark.kind][i] - value));
        return [mixed[0], mixed[1], mixed[2]];
    }

    private static triangulate(
        polygons: readonly ScenePolygon[],
        colorOf: (polygon: ScenePolygon) => Color,
        lamps: LampShading | null,
    ): TriangleBatch {
        const positions: number[] = [];
        const colors: number[] = [];
        for (const polygon of polygons) {
            const color = colorOf(polygon);
            const pieces =
                lamps === null || polygon.emittance !== null || BuildingScene.isLamp(polygon)
                    ? [{ points: polygon.points, lights: null }]
                    : lamps.getPieces(polygon);
            for (const { points, lights } of pieces) {
                for (let i = 1; i + 1 < points.length; i++) {
                    for (const corner of [0, i, i + 1]) {
                        const point = points[corner];
                        const light = lights === null ? WebGLBuildingRenderer.FULL_LIGHT : lights[corner];
                        positions.push(point.x(), point.y(), point.z());
                        colors.push(color[0] * light[0], color[1] * light[1], color[2] * light[2], 1.0);
                    }
                }
            }
        }
        return { positions: new Float32Array(positions), colors: new Float32Array(colors) };
    }

    private static flatten(points: readonly Vector3Dd[]): Float32Array {
        return new Float32Array(points.flatMap((point) => [point.x(), point.y(), point.z()]));
    }
}
