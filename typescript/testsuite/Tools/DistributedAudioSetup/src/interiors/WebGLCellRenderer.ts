import type { Camera, ColorRgb, Vector3Dd } from "@vitral/base";
import { WebGLColoredPrimitiveRenderer, WebGLLineRenderer } from "@vitral/webgl";
import type { CellFace, DividedSpace } from "./DividedSpace";
import type { CellKind } from "./InteriorTypes";

type Color = readonly [number, number, number];

/** Draws the cells of a divided space: all of them apart, or one of them over the building */
export class WebGLCellRenderer {
    private static readonly KINDS: Readonly<Record<CellKind, Color>> = {
        air: [0.42, 0.72, 0.95],
        furniture: [0.86, 0.58, 0.28],
        wall: [0.66, 0.66, 0.7],
        outside: [0.45, 0.62, 0.42],
    };
    private static readonly EDGE: Color = [0.1, 0.12, 0.16];
    private static readonly SELECTED: Color = [1.0, 0.8, 0.2];
    private static readonly POINTER: Color = [0.35, 0.85, 1.0];
    private static readonly PLANE: Color = [1.0, 0.8, 0.2];
    private static readonly LOST: Color = [0.8, 0.8, 0.8];
    private static readonly SURFACE_OPACITY = 0.3;
    private static readonly PLANE_OPACITY = 0.35;
    private static readonly OPEN_OPACITY = 0.06;
    private static readonly EDGE_BIAS = -2.0e-5;

    /** They change only with the space and with what is shown of it */
    private apart: {
        readonly space: DividedSpace;
        readonly key: string;
        readonly positions: Float32Array;
        readonly colors: Float32Array;
        readonly edges: Float32Array;
    } | null = null;

    /**
    @param kind the cells that are drawn, or null for all
    @param gap how far each cell goes from the middle of the space, as a part of its distance to it
    */
    public async drawApart(
        gl: WebGL2RenderingContext,
        camera: Camera,
        space: DividedSpace,
        kind: CellKind | null,
        gap: number,
    ): Promise<void> {
        const key = `${kind} ${gap}`;
        if (this.apart?.space !== space || this.apart.key !== key) {
            this.apart = { space, key, ...WebGLCellRenderer.buildApart(space, kind, gap) };
        }
        const { positions, colors, edges } = this.apart;
        const projection = camera.calculateProjectionMatrix();
        await WebGLColoredPrimitiveRenderer.draw(gl, projection, gl.TRIANGLES, positions, colors);
        const edgeColors = WebGLCellRenderer.repeat(WebGLCellRenderer.EDGE, edges.length / 3);
        await WebGLLineRenderer.drawLines(gl, projection, edges, edgeColors, 1.0, WebGLCellRenderer.EDGE_BIAS);
    }

    /** One cell: its surfaces are filled, and the walls that only the planes make are almost clear */
    public async drawCell(
        gl: WebGL2RenderingContext,
        camera: Camera,
        space: DividedSpace,
        leaf: number,
        pixelRatio: number,
    ): Promise<void> {
        const self = WebGLCellRenderer;
        const walls = space.listWalls(leaf);
        await self.drawOver(gl, async () => {
            await self.fill(gl, camera, walls, self.SELECTED, self.OPEN_OPACITY);
            const color = self.KINDS[space.getKind(leaf)];
            await self.fill(gl, camera, space.listSurfaces(leaf), color, self.SURFACE_OPACITY);
            await self.outline(gl, camera, walls, self.SELECTED, 2.0 * pixelRatio);
        });
    }

    /** @param colors the ones of the front and of the back of the node in the drawing of the tree */
    public async drawNode(
        gl: WebGL2RenderingContext,
        camera: Camera,
        space: DividedSpace,
        node: number,
        colors: readonly [ColorRgb | null, ColorRgb | null],
        pixelRatio: number,
    ): Promise<void> {
        const self = WebGLCellRenderer;
        const section = [space.getSection(node)];
        await self.drawOver(gl, async () => {
            for (const side of [0, 1]) {
                const color = colors[side];
                const edge: Color = color === null ? self.LOST : [color.getR(), color.getG(), color.getB()];
                await self.outline(gl, camera, space.listWallsOfSide(node, side), edge, 1.5 * pixelRatio);
            }
            await self.fill(gl, camera, section, self.PLANE, self.PLANE_OPACITY);
            await self.outline(gl, camera, section, self.PLANE, 2.5 * pixelRatio);
        });
    }

    /** The place of the pointer, over the floor, and the cell that it is in */
    public async drawPointer(
        gl: WebGL2RenderingContext,
        camera: Camera,
        space: DividedSpace,
        pointer: { readonly leaf: number | null; readonly place: Vector3Dd; readonly floor: Vector3Dd },
        pixelRatio: number,
    ): Promise<void> {
        const self = WebGLCellRenderer;
        await self.drawOver(gl, async () => {
            await self.drawLines(gl, camera, [pointer.floor, pointer.place], self.POINTER, 3.0 * pixelRatio);
            if (pointer.leaf !== null) {
                await self.outline(gl, camera, space.listWalls(pointer.leaf), self.POINTER, pixelRatio);
            }
        });
    }

    private static async drawOver(gl: WebGL2RenderingContext, draw: () => Promise<void>): Promise<void> {
        gl.disable(gl.DEPTH_TEST);
        gl.enable(gl.BLEND);
        gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
        await draw();
        gl.disable(gl.BLEND);
        gl.enable(gl.DEPTH_TEST);
    }

    private static async fill(
        gl: WebGL2RenderingContext,
        camera: Camera,
        faces: readonly CellFace[],
        color: Color,
        opacity: number,
    ): Promise<void> {
        const positions: number[] = [];
        faces.forEach(({ points }) => WebGLCellRenderer.addTriangles(positions, points));
        const colors = new Float32Array(Array.from({ length: positions.length / 3 }, () => [...color, opacity]).flat());
        await WebGLColoredPrimitiveRenderer.draw(
            gl,
            camera.calculateProjectionMatrix(),
            gl.TRIANGLES,
            new Float32Array(positions),
            colors,
        );
    }

    private static async outline(
        gl: WebGL2RenderingContext,
        camera: Camera,
        faces: readonly CellFace[],
        color: Color,
        width: number,
    ): Promise<void> {
        const lines = faces.flatMap(({ points }) =>
            points.flatMap((point, i) => [point, points[(i + 1) % points.length]]),
        );
        await WebGLCellRenderer.drawLines(gl, camera, lines, color, width);
    }

    private static async drawLines(
        gl: WebGL2RenderingContext,
        camera: Camera,
        lines: readonly Vector3Dd[],
        color: Color,
        width: number,
    ): Promise<void> {
        const positions = new Float32Array(lines.flatMap((point) => [point.x(), point.y(), point.z()]));
        const colors = WebGLCellRenderer.repeat(color, lines.length);
        await WebGLLineRenderer.drawLines(gl, camera.calculateProjectionMatrix(), positions, colors, width);
    }

    private static buildApart(
        space: DividedSpace,
        kind: CellKind | null,
        gap: number,
    ): { readonly positions: Float32Array; readonly colors: Float32Array; readonly edges: Float32Array } {
        const positions: number[] = [];
        const colors: number[] = [];
        const edges: number[] = [];
        const middle = space.getMiddle();
        for (let leaf = 0; leaf < space.getCounts().leaves; leaf++) {
            if (kind !== null && space.getKind(leaf) !== kind) {
                continue;
            }
            const walls = space.listWalls(leaf);
            const corners = walls.flatMap(({ points }) => points);
            const center = corners.reduce((sum, point) => sum.add(point)).multiply(1.0 / corners.length);
            const offset = center.subtract(middle).multiply(gap);
            for (const { points, normal } of walls) {
                const moved = points.map((point) => point.add(offset));
                const first = positions.length;
                WebGLCellRenderer.addTriangles(positions, moved);
                // A light from above, and the sides are told one from the other
                const light = 0.72 + 0.22 * normal.z() + 0.08 * normal.x() - 0.04 * normal.y();
                const color = WebGLCellRenderer.KINDS[space.getKind(leaf)].map((value) => value * light);
                for (let i = first; i < positions.length; i += 3) {
                    colors.push(...color, 1.0);
                }
                moved.forEach((point, i) => {
                    const next = moved[(i + 1) % moved.length];
                    edges.push(point.x(), point.y(), point.z(), next.x(), next.y(), next.z());
                });
            }
        }
        return {
            positions: new Float32Array(positions),
            colors: new Float32Array(colors),
            edges: new Float32Array(edges),
        };
    }

    private static addTriangles(positions: number[], points: readonly Vector3Dd[]): void {
        for (let i = 1; i + 1 < points.length; i++) {
            for (const point of [points[0], points[i], points[i + 1]]) {
                positions.push(point.x(), point.y(), point.z());
            }
        }
    }

    private static repeat(color: Color, count: number): Float32Array {
        return new Float32Array(Array.from({ length: count }, () => color).flat());
    }
}
