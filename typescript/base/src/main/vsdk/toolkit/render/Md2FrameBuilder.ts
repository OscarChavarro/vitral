import { Md2Mesh } from "../environment/geometry/surface/Md2Mesh.js";
import { QuantizedVertexNormals } from "../environment/geometry/surface/QuantizedVertexNormals.js";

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
    private readonly positions: Float32Array;
    private readonly normals: Float32Array;
    private readonly uvs: Float32Array;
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

    public getPositions(): Float32Array {
        return this.positions;
    }

    public getNormals(): Float32Array {
        return this.normals;
    }

    public getUvs(): Float32Array {
        return this.uvs;
    }

    /** Java `float` arithmetic: each operation is rounded */
    private interpolate(from: number, to: number): number {
        const f = Math.fround;
        return f(from + f(this.interpolationFactor * f(to - from)));
    }

    public add(vIndex: number, u: number, v: number): void {
        const f = Math.fround;
        const vi3 = vIndex * 3;
        const normal = QuantizedVertexNormals.get(this.normalIdx[vIndex]!);
        const nextNormal = QuantizedVertexNormals.get(this.nextNormalIdx[vIndex]!);
        const n = this.addedVertexCount;

        for (let k = 0; k < 3; k++) {
            const a = this.verts[vi3 + k]!;
            const b = this.nextVerts[vi3 + k]!;
            this.positions[n * 3 + k] = this.interpolate(a, b);
        }
        this.normals[n * 3] = this.interpolate(f(normal.x()), f(nextNormal.x()));
        this.normals[n * 3 + 1] = this.interpolate(f(normal.y()), f(nextNormal.y()));
        this.normals[n * 3 + 2] = this.interpolate(f(normal.z()), f(nextNormal.z()));
        this.uvs[n * 2] = u;
        this.uvs[n * 2 + 1] = f(1.0 - v);
        this.addedVertexCount++;
    }
}

/**
Port of `vsdk.toolkit.render.Md2FrameBuilder`.

Builds the triangles of the current pose of an animated `Md2Mesh`, shared by
every adapter that draws it: the pose interpolates linearly the positions
and normals (from `QuantizedVertexNormals`) between the current key frame of the
current animation and the next one (the animation loops), at the fraction
of the frame given by the elapsed time.

The triangles come from the OpenGL commands of the model (its strips first,
then its fans) when it has them, else from its triangle list. The texture
coordinate v is flipped (1 - v), as images are stored top down.
*/
export class Md2FrameBuilder {
    private constructor() {}

    /**
    @param meshRef an animated model
    @return the key frame of the pose, the next key frame and the fraction
    of the way between them (as a float), as {frame, nextFrame, t}
    */
    /// BORROW: `meshRef`: valid during the call
    public static selectFrames(meshRef: Md2Mesh): Float32Array {
        const animStartEnd = new Int16Array(2);

        meshRef.returnStartEndAnim(meshRef.getCurrentAnimationInd(), animStartEnd);
        let t = Math.fround(meshRef.getElapsedTimeSeg() / meshRef.getFrameTimeSeg());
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
    @param meshRef an animated model
    @return the triangles of its current pose, or null if it has no frames
    */
    /// BORROW: `meshRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static buildFrame(meshRef: Md2Mesh | null): Md2FrameBuilderFrame | null {
        if (
            meshRef === null ||
            meshRef.getFrameVertices().length === 0 ||
            meshRef.getFrameNormalIndices().length === 0
        ) {
            return null;
        }
        const selection = Md2FrameBuilder.selectFrames(meshRef);
        const frame = Math.trunc(selection[0]!);
        const nextFrame = Math.trunc(selection[1]!);
        const t = selection[2]!;
        /// OWN: released at the end of this function
        const ip = new Md2FrameBuilderInterpolation(
            meshRef.getFrameVertices()[frame]!,
            meshRef.getFrameVertices()[nextFrame]!,
            meshRef.getFrameNormalIndices()[frame]!,
            meshRef.getFrameNormalIndices()[nextFrame]!,
            t,
            Md2FrameBuilder.countVertices(meshRef),
        );

        if (meshRef.getGlCmdVertIndexStrip().length !== 0 || meshRef.getGlCmdVertIndexFan().length !== 0) {
            for (let i = 0; i < meshRef.getGlCmdVertIndexStrip().length; i++) {
                const strip = meshRef.getGlCmdVertIndexStrip()[i]!;
                const uv = meshRef.getGlCmdTexCoordsStrip()[i]!;
                for (let j = 2; j < strip.length; j++) {
                    // Every other triangle of a strip is turned around
                    const ia = (j & 1) === 0 ? j - 2 : j - 1;
                    const ib = (j & 1) === 0 ? j - 1 : j - 2;
                    ip.add(strip[ia]!, uv[ia * 2]!, uv[ia * 2 + 1]!);
                    ip.add(strip[ib]!, uv[ib * 2]!, uv[ib * 2 + 1]!);
                    ip.add(strip[j]!, uv[j * 2]!, uv[j * 2 + 1]!);
                }
            }
            for (let i = 0; i < meshRef.getGlCmdVertIndexFan().length; i++) {
                const fan = meshRef.getGlCmdVertIndexFan()[i]!;
                const uv = meshRef.getGlCmdTexCoordsFan()[i]!;
                for (let j = 2; j < fan.length; j++) {
                    ip.add(fan[0]!, uv[0]!, uv[1]!);
                    ip.add(fan[j - 1]!, uv[(j - 1) * 2]!, uv[(j - 1) * 2 + 1]!);
                    ip.add(fan[j]!, uv[j * 2]!, uv[j * 2 + 1]!);
                }
            }
        } else {
            for (let i = 0; i < meshRef.getNumTriangles(); i++) {
                for (let j = 0; j < 3; j++) {
                    const vIndex = meshRef.getTriangles()![i * 2]![j]!;
                    const tIndex = meshRef.getTriangles()![i * 2 + 1]![j]!;
                    ip.add(vIndex, meshRef.getTexCoords()![tIndex * 2]!, meshRef.getTexCoords()![tIndex * 2 + 1]!);
                }
            }
        }
        return new Md2FrameBuilderFrame(ip.getPositions(), ip.getNormals(), ip.getUvs());
    }

    /**
    @return number of vertices of the triangles of the model
    */
    /// BORROW: `meshRef`: valid during the call
    private static countVertices(meshRef: Md2Mesh): number {
        let count = 0;

        if (meshRef.getGlCmdVertIndexStrip().length !== 0 || meshRef.getGlCmdVertIndexFan().length !== 0) {
            for (const strip of meshRef.getGlCmdVertIndexStrip()) {
                count += Math.max(0, strip.length - 2) * 3;
            }
            for (const fan of meshRef.getGlCmdVertIndexFan()) {
                count += Math.max(0, fan.length - 2) * 3;
            }
            return count;
        }
        return meshRef.getNumTriangles() * 3;
    }
}

// Java nested type: `Md2FrameBuilder.Frame`
export namespace Md2FrameBuilder {
    export const Frame = Md2FrameBuilderFrame;
    export type Frame = Md2FrameBuilderFrame;
}
