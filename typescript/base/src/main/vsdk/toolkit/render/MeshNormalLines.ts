import { ColorRgb } from "../common/color/ColorRgb.js";

/**
Port of `vsdk.toolkit.render.MeshNormalLines`.

Line sets that show the normals of triangle arrays (as built by
`TriangleArrayBuilder`: three consecutive vertices per triangle), drawn by
the mesh renderers when the `RendererConfiguration` asks for the vertex
normals or for the triangle normals.

Each line starts a little away from the surface (`NORMAL_START_EPSILON`
times the characteristic size of the mesh) so it is not hidden by the
surface, and is `VERTEX_NORMAL_SCALE` (or `TRIANGLE_NORMAL_SCALE`) times
that size long. The results are arrays of x, y, z coordinates, two points
per line.

Java's float arithmetic is reproduced with `Math.fround`.
*/
export class MeshNormalLines {
    /// Length of the vertex normals, relative to the characteristic size
    public static readonly VERTEX_NORMAL_SCALE: number = 0.1;
    /// Length of the triangle normals, relative to the characteristic size
    public static readonly TRIANGLE_NORMAL_SCALE: number = 0.12;
    /// Gap between the surface and the lines, relative to the characteristic size
    public static readonly NORMAL_START_EPSILON: number = 0.002;
    /// Smallest characteristic size used
    public static readonly MINIMUM_SIZE: number = 1e-6;
    public static readonly VERTEX_NORMAL_COLOR: ColorRgb = new ColorRgb(1.0, 1.0, 0.0);
    public static readonly TRIANGLE_NORMAL_COLOR: ColorRgb = new ColorRgb(0.0, 1.0, 1.0);

    private constructor() {}

    /**
    @param positions x, y, z of each vertex
    @param normals x, y, z of the normal of each vertex
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per vertex, along its normal
    */
    public static buildVertexNormalLines(
        positions: ArrayLike<number>,
        normals: ArrayLike<number>,
        vertexCount: number,
        characteristicSize: number,
    ): Float32Array {
        const f = Math.fround;
        const size: number = Math.max(MeshNormalLines.MINIMUM_SIZE, characteristicSize);
        const length: number = f(size * MeshNormalLines.VERTEX_NORMAL_SCALE);
        const epsilon: number = f(size * MeshNormalLines.NORMAL_START_EPSILON);
        const lines: Float32Array = new Float32Array(vertexCount * 6);

        for (let i: number = 0; i < vertexCount; i++) {
            const k: number = i * 3;
            MeshNormalLines.addLine(
                lines,
                i * 6,
                f(positions[k]! + f(normals[k]! * epsilon)),
                f(positions[k + 1]! + f(normals[k + 1]! * epsilon)),
                f(positions[k + 2]! + f(normals[k + 2]! * epsilon)),
                normals[k]!,
                normals[k + 1]!,
                normals[k + 2]!,
                length,
            );
        }
        return lines;
    }

    /**
    @param positions x, y, z of each vertex, three vertices per triangle
    @param vertexCount number of vertices to use (i.e. the front ones)
    @param characteristicSize size of the mesh
    @return one line per triangle, from its centroid along its unit normal
    (+z if it is degenerate), turned to point away from the origin
    */
    public static buildTriangleNormalLines(
        positions: ArrayLike<number>,
        vertexCount: number,
        characteristicSize: number,
    ): Float32Array {
        const f = Math.fround;
        const size: number = Math.max(MeshNormalLines.MINIMUM_SIZE, characteristicSize);
        const length: number = f(size * MeshNormalLines.TRIANGLE_NORMAL_SCALE);
        const epsilon: number = f(size * MeshNormalLines.NORMAL_START_EPSILON);
        const triangleCount: number = Math.trunc(vertexCount / 3);
        const lines: Float32Array = new Float32Array(triangleCount * 6);
        const p: ArrayLike<number> = positions;

        for (let t: number = 0; t < triangleCount; t++) {
            const k: number = t * 9;
            const cx: number = f(f(f(p[k]! + p[k + 3]!) + p[k + 6]!) / 3.0);
            const cy: number = f(f(f(p[k + 1]! + p[k + 4]!) + p[k + 7]!) / 3.0);
            const cz: number = f(f(f(p[k + 2]! + p[k + 5]!) + p[k + 8]!) / 3.0);
            const ux: number = f(p[k + 3]! - p[k]!);
            const uy: number = f(p[k + 4]! - p[k + 1]!);
            const uz: number = f(p[k + 5]! - p[k + 2]!);
            const vx: number = f(p[k + 6]! - p[k]!);
            const vy: number = f(p[k + 7]! - p[k + 1]!);
            const vz: number = f(p[k + 8]! - p[k + 2]!);
            let nx: number = f(f(uy * vz) - f(uz * vy));
            let ny: number = f(f(uz * vx) - f(ux * vz));
            let nz: number = f(f(ux * vy) - f(uy * vx));
            const norm: number = f(Math.sqrt(f(f(f(nx * nx) + f(ny * ny)) + f(nz * nz))));

            if (norm <= f(1e-12)) {
                nx = 0.0;
                ny = 0.0;
                nz = 1.0;
            } else {
                nx = f(nx / norm);
                ny = f(ny / norm);
                nz = f(nz / norm);
            }
            if (f(f(f(nx * cx) + f(ny * cy)) + f(nz * cz)) < 0.0) {
                nx = -nx;
                ny = -ny;
                nz = -nz;
            }
            MeshNormalLines.addLine(
                lines,
                t * 6,
                f(cx + f(nx * epsilon)),
                f(cy + f(ny * epsilon)),
                f(cz + f(nz * epsilon)),
                nx,
                ny,
                nz,
                length,
            );
        }
        return lines;
    }

    /**
    @param vertexCount number of vertices
    @param color color of all of them
    @return r, g, b of each vertex
    */
    public static buildUniformColors(vertexCount: number, color: ColorRgb): Float32Array {
        const colors: Float32Array = new Float32Array(vertexCount * 3);

        for (let i: number = 0; i < vertexCount; i++) {
            colors[i * 3] = color.getR();
            colors[i * 3 + 1] = color.getG();
            colors[i * 3 + 2] = color.getB();
        }
        return colors;
    }

    private static addLine(
        lines: Float32Array,
        at: number,
        sx: number,
        sy: number,
        sz: number,
        nx: number,
        ny: number,
        nz: number,
        length: number,
    ): void {
        const f = Math.fround;

        lines[at] = sx;
        lines[at + 1] = sy;
        lines[at + 2] = sz;
        lines[at + 3] = f(sx + f(nx * length));
        lines[at + 4] = f(sy + f(ny * length));
        lines[at + 5] = f(sz + f(nz * length));
    }
}
