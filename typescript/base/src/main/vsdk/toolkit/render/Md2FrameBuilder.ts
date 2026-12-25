import { Md2Mesh } from "../environment/geometry/surface/Md2Mesh.js";

/**
Vertex arrays of a pose: three consecutive vertices make a triangle (Java
`Md2FrameBuilder.Frame`).
*/
class Md2FrameBuilderFrame {
    private readonly positions: Float32Array;
    private readonly normals: Float32Array;
    private readonly uvs: Float32Array;

    public constructor(positions: Float32Array, normals: Float32Array, uvs: Float32Array) {
        this.positions = positions;
        this.normals = normals;
        this.uvs = uvs;
    }

    /** @return x, y, z of each vertex */
    public getPositions(): Float32Array {
        return this.positions;
    }

    /** @return interpolated (not normalized) normal of each vertex */
    public getNormals(): Float32Array {
        return this.normals;
    }

    /** @return u, v of each vertex */
    public getUvs(): Float32Array {
        return this.uvs;
    }

    public getVertexCount(): number {
        return Math.trunc(this.positions.length / 3);
    }
}

/**
Fills the arrays of a pose, one vertex at a time (Java's private nested
`Interpolation`). The arithmetic is Java's `float` arithmetic: each
operation is rounded with `Math.fround`.
*/
class Md2FrameBuilderInterpolation {
    public readonly positions: Float32Array;
    public readonly normals: Float32Array;
    public readonly uvs: Float32Array;
    private addedVertexCount = 0;

    public constructor(
        private readonly verts: Float32Array,
        private readonly nextVerts: Float32Array,
        private readonly normalIdx: Int16Array,
        private readonly nextNormalIdx: Int16Array,
        private readonly interpolationFactor: number,
        vertexCount: number,
    ) {
        this.positions = new Float32Array(vertexCount * 3);
        this.normals = new Float32Array(vertexCount * 3);
        this.uvs = new Float32Array(vertexCount * 2);
    }

    public add(vIndex: number, u: number, v: number): void {
        const f = Math.fround;
        const vi3 = vIndex * 3;
        const normal = Md2Mesh.anorms[this.normalIdx[vIndex]!]!;
        const normalN = Md2Mesh.anorms[this.nextNormalIdx[vIndex]!]!;
        const n = this.addedVertexCount;

        for (let k = 0; k < 3; k++) {
            const a = this.verts[vi3 + k]!;
            const b = this.nextVerts[vi3 + k]!;
            this.positions[n * 3 + k] = f(a + f(this.interpolationFactor * f(b - a)));
            const na = f(normal[k]!);
            const nb = f(normalN[k]!);
            this.normals[n * 3 + k] = f(na + f(this.interpolationFactor * f(nb - na)));
        }
        this.uvs[n * 2] = u;
        this.uvs[n * 2 + 1] = f(1.0 - v);
        this.addedVertexCount++;
    }
}

/**
Port of `vsdk.toolkit.render.Md2FrameBuilder`.

Builds the triangles of the current pose of an animated `Md2Mesh`, shared by
every adapter that draws it: the pose interpolates linearly the positions
and normals (from `Md2Mesh.anorms`) between the current key frame of the
current animation and the next one (the animation loops), at the fraction
of the frame given by the elapsed time.

The triangles come from the OpenGL commands of the model (its strips first,
then its fans) when it has them, else from its triangle list. The texture
coordinate v is flipped (1 - v), as images are stored top down.
*/
export class Md2FrameBuilder {
    private constructor() {}

    /**
    @param mesh an animated model
    @return the key frame of the pose, the next key frame and the fraction
    of the way between them (as a float), as {frame, nextFrame, t}
    */
    public static selectFrames(mesh: Md2Mesh): Float32Array {
        const animStartEnd = new Int16Array(2);

        mesh.returnStartEndAnim(mesh.getCurrentAnimationInd(), animStartEnd);
        let t = Math.fround(mesh.getElapsedTimeSeg() / mesh.getFrameTimeSeg());
        let length = animStartEnd[1]! - animStartEnd[0]! + 1;
        if (length <= 0) {
            length = 1;
        }
        const frame = (Math.trunc(t) % length) + animStartEnd[0]!;
        t = Math.fround(t - Math.trunc(t));
        const nextFrame = frame === animStartEnd[1]! ? animStartEnd[0]! : frame + 1;
        return new Float32Array([frame, nextFrame, t]);
    }

    /**
    @param mesh an animated model
    @return the triangles of its current pose, or null if it has no frames
    */
    public static buildFrame(mesh: Md2Mesh | null): Md2FrameBuilderFrame | null {
        if (mesh === null || mesh.getFrameVertices().length === 0 || mesh.getFrameNormalIndices().length === 0) {
            return null;
        }
        const selection = Md2FrameBuilder.selectFrames(mesh);
        const frame = Math.trunc(selection[0]!);
        const nextFrame = Math.trunc(selection[1]!);
        const t = selection[2]!;
        const ip = new Md2FrameBuilderInterpolation(
            mesh.getFrameVertices()[frame]!,
            mesh.getFrameVertices()[nextFrame]!,
            mesh.getFrameNormalIndices()[frame]!,
            mesh.getFrameNormalIndices()[nextFrame]!,
            t,
            Md2FrameBuilder.countVertices(mesh),
        );

        if (mesh.getGlCmdVertIndexStrip().length !== 0 || mesh.getGlCmdVertIndexFan().length !== 0) {
            for (let i = 0; i < mesh.getGlCmdVertIndexStrip().length; i++) {
                const strip = mesh.getGlCmdVertIndexStrip()[i]!;
                const uv = mesh.getGlCmdTexCoordsStrip()[i]!;
                for (let j = 2; j < strip.length; j++) {
                    // Every other triangle of a strip is turned around
                    const ia = (j & 1) === 0 ? j - 2 : j - 1;
                    const ib = (j & 1) === 0 ? j - 1 : j - 2;
                    ip.add(strip[ia]!, uv[ia * 2]!, uv[ia * 2 + 1]!);
                    ip.add(strip[ib]!, uv[ib * 2]!, uv[ib * 2 + 1]!);
                    ip.add(strip[j]!, uv[j * 2]!, uv[j * 2 + 1]!);
                }
            }
            for (let i = 0; i < mesh.getGlCmdVertIndexFan().length; i++) {
                const fan = mesh.getGlCmdVertIndexFan()[i]!;
                const uv = mesh.getGlCmdTexCoordsFan()[i]!;
                for (let j = 2; j < fan.length; j++) {
                    ip.add(fan[0]!, uv[0]!, uv[1]!);
                    ip.add(fan[j - 1]!, uv[(j - 1) * 2]!, uv[(j - 1) * 2 + 1]!);
                    ip.add(fan[j]!, uv[j * 2]!, uv[j * 2 + 1]!);
                }
            }
        } else {
            for (let i = 0; i < mesh.getNumTriangles(); i++) {
                for (let j = 0; j < 3; j++) {
                    const vIndex = mesh.getTriangles()![i * 2]![j]!;
                    const tIndex = mesh.getTriangles()![i * 2 + 1]![j]!;
                    ip.add(vIndex, mesh.getTexCoords()![tIndex * 2]!, mesh.getTexCoords()![tIndex * 2 + 1]!);
                }
            }
        }
        return new Md2FrameBuilderFrame(ip.positions, ip.normals, ip.uvs);
    }

    /**
    @return number of vertices of the triangles of the model
    */
    private static countVertices(mesh: Md2Mesh): number {
        let count = 0;

        if (mesh.getGlCmdVertIndexStrip().length !== 0 || mesh.getGlCmdVertIndexFan().length !== 0) {
            for (const strip of mesh.getGlCmdVertIndexStrip()) {
                count += Math.max(0, strip.length - 2) * 3;
            }
            for (const fan of mesh.getGlCmdVertIndexFan()) {
                count += Math.max(0, fan.length - 2) * 3;
            }
            return count;
        }
        return mesh.getNumTriangles() * 3;
    }
}

// Java nested type: `Md2FrameBuilder.Frame`
export namespace Md2FrameBuilder {
    export const Frame = Md2FrameBuilderFrame;
    export type Frame = Md2FrameBuilderFrame;
}
