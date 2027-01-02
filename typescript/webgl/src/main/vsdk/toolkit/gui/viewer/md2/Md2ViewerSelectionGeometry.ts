import { Md2FrameBuilder, QuantizedVertexNormals, Vector3Dd, type Md2Mesh } from "@vitral/base";
import type { Md2ViewerSelection } from "./Md2ViewerSelection.js";

/** A text of the HUD attached to a vertex of the selection. */
export interface Md2ViewerCornerLabel {
    readonly position: Vector3Dd;
    readonly text: string;
    readonly emphasized: boolean;
}

/** Positions and normals of the vertices of the model in the pose being shown. */
interface Md2ViewerPose {
    position(vertex: number): Vector3Dd;
    normal(vertex: number): Vector3Dd;
}

/**
What `Md2AssetViewer` draws for a selection in the pose being shown: the
selected triangles, their edges, the labels of their vertices, a line that
describes the selection, its center, and the direction it faces.

The positions and the vertex normals interpolate the two key frames of the
pose as `Md2FrameBuilder` does, so the highlight stays on the animated model;
strips and fans are expanded into triangles with its windings.
*/
export class Md2ViewerSelectionGeometry {
    private static readonly MAX_COMMAND_LABELS = 16;
    private static readonly MIN_NORMAL_LENGTH = 1.0e-9;

    private constructor(
        private readonly triangles: Float32Array,
        private readonly edges: Float32Array,
        private readonly corners: readonly Md2ViewerCornerLabel[],
        private readonly description: string,
        private readonly center: Vector3Dd,
        /**
        The unit vector the selection faces, from its center toward a viewer
        that sees its outer side; null when its triangles have no area.
        */
        private readonly normal: Vector3Dd | null,
    ) {}

    /** @return the geometry of the selection in the current pose, or null when the model has no frames */
    public static build(mesh: Md2Mesh, selection: Md2ViewerSelection): Md2ViewerSelectionGeometry | null {
        if (mesh.getFrameVertices().length === 0 || mesh.getFrameNormalIndices().length === 0) {
            return null;
        }
        const pose = Md2ViewerSelectionGeometry.pose(mesh);
        return selection.getKind() === "triangle"
            ? Md2ViewerSelectionGeometry.triangle(mesh, selection, pose)
            : Md2ViewerSelectionGeometry.command(mesh, selection, pose);
    }

    /** Which strip or fan an OpenGL command is: its kind and its index in the list of that kind. */
    public static commandList(mesh: Md2Mesh, command: number): { strip: boolean; index: number } {
        const strip = mesh.getGlCmdIsStrip()[command]!;
        let index = 0;
        for (let i = 0; i < command; i++) {
            if (mesh.getGlCmdIsStrip()[i] === strip) {
                index++;
            }
        }
        return { strip, index };
    }

    private static pose(mesh: Md2Mesh): Md2ViewerPose {
        const frames = Md2FrameBuilder.selectFrames(mesh);
        const frame = Math.trunc(frames[0]!);
        const nextFrame = Math.trunc(frames[1]!);
        const t = frames[2]!;
        const f = Math.fround;
        const lerp = (a: number, b: number): number => f(a + f(t * f(b - a)));
        const from = mesh.getFrameVertices()[frame]!;
        const to = mesh.getFrameVertices()[nextFrame]!;
        const fromNormals = mesh.getFrameNormalIndices()[frame]!;
        const toNormals = mesh.getFrameNormalIndices()[nextFrame]!;
        return {
            position: (vertex) =>
                new Vector3Dd(
                    lerp(from[3 * vertex]!, to[3 * vertex]!),
                    lerp(from[3 * vertex + 1]!, to[3 * vertex + 1]!),
                    lerp(from[3 * vertex + 2]!, to[3 * vertex + 2]!),
                ),
            normal: (vertex) => {
                const a = QuantizedVertexNormals.get(fromNormals[vertex]!);
                const b = QuantizedVertexNormals.get(toNormals[vertex]!);
                return new Vector3Dd(lerp(f(a.x()), f(b.x())), lerp(f(a.y()), f(b.y())), lerp(f(a.z()), f(b.z())));
            },
        };
    }

    private static triangle(
        mesh: Md2Mesh,
        selection: Md2ViewerSelection,
        pose: Md2ViewerPose,
    ): Md2ViewerSelectionGeometry {
        const vertices = mesh.getTriangles()![2 * selection.getIndex()]!;
        const texCoords = mesh.getTriangles()![2 * selection.getIndex() + 1]!;
        const corners = vertices.map((vertex, j) => ({
            position: pose.position(vertex),
            text: "v " + String(vertex) + " · t " + String(texCoords[j]),
            emphasized: j === selection.getCorner(),
        }));
        const description =
            "triangle " +
            String(selection.getIndex()) +
            " · vertices " +
            vertices.join(", ") +
            " · texture coordinates " +
            texCoords.join(", ");
        return Md2ViewerSelectionGeometry.of(pose, [vertices], vertices, corners, description);
    }

    private static command(
        mesh: Md2Mesh,
        selection: Md2ViewerSelection,
        pose: Md2ViewerPose,
    ): Md2ViewerSelectionGeometry {
        const list = Md2ViewerSelectionGeometry.commandList(mesh, selection.getIndex());
        const indices = Array.from(
            (list.strip ? mesh.getGlCmdVertIndexStrip() : mesh.getGlCmdVertIndexFan())[list.index]!,
        );
        const triangles: number[][] = [];
        for (let j = 2; j < indices.length; j++) {
            if (list.strip) {
                const a = (j & 1) === 0 ? j - 2 : j - 1;
                const b = (j & 1) === 0 ? j - 1 : j - 2;
                triangles.push([indices[a]!, indices[b]!, indices[j]!]);
            } else {
                triangles.push([indices[0]!, indices[j - 1]!, indices[j]!]);
            }
        }
        const corners =
            indices.length > Md2ViewerSelectionGeometry.MAX_COMMAND_LABELS
                ? []
                : indices.map((vertex, j) => ({
                      position: pose.position(vertex),
                      text: String(j) + ": v " + String(vertex),
                      emphasized: false,
                  }));
        const description =
            "glCommand " +
            String(selection.getIndex()) +
            " · triangle " +
            (list.strip ? "strip" : "fan") +
            " of " +
            String(indices.length) +
            " vertices";
        return Md2ViewerSelectionGeometry.of(pose, triangles, indices, corners, description);
    }

    /**
    @param triangles the vertex indices of each triangle
    @param vertices the vertex indices whose mean is the center
    */
    private static of(
        pose: Md2ViewerPose,
        triangles: readonly (readonly number[])[],
        vertices: readonly number[],
        corners: readonly Md2ViewerCornerLabel[],
        description: string,
    ): Md2ViewerSelectionGeometry {
        const fill = new Float32Array(9 * triangles.length);
        const edges = new Float32Array(18 * triangles.length);
        let facing = new Vector3Dd();
        triangles.forEach((triangle, i) => {
            const points = triangle.map((vertex) => pose.position(vertex));
            points.forEach((p, j) => {
                fill.set([p.x(), p.y(), p.z()], 9 * i + 3 * j);
                const q = points[(j + 1) % 3]!;
                edges.set([p.x(), p.y(), p.z(), q.x(), q.y(), q.z()], 18 * i + 6 * j);
            });
            facing = facing.add(Md2ViewerSelectionGeometry.outerNormal(pose, triangle, points));
        });
        let center = new Vector3Dd();
        for (const vertex of vertices) {
            center = center.add(pose.position(vertex));
        }
        if (vertices.length > 0) {
            center = center.multiply(1 / vertices.length);
        }
        const normal = facing.length() > Md2ViewerSelectionGeometry.MIN_NORMAL_LENGTH ? facing.normalized() : null;
        return new Md2ViewerSelectionGeometry(fill, edges, corners, description, center, normal);
    }

    /**
    The normal of a triangle, as long as twice its area, turned to the side
    its vertex normals point to: the winding of the triangles of a model does
    not tell which of their sides is the outer one, its vertex normals do.
    */
    private static outerNormal(
        pose: Md2ViewerPose,
        triangle: readonly number[],
        points: readonly Vector3Dd[],
    ): Vector3Dd {
        const normal = points[1]!.subtract(points[0]!).crossProduct(points[2]!.subtract(points[0]!));
        let outward = new Vector3Dd();
        for (const vertex of triangle) {
            outward = outward.add(pose.normal(vertex));
        }
        return normal.dotProduct(outward) < 0 ? normal.multiply(-1) : normal;
    }

    public getTriangles(): Float32Array {
        return this.triangles;
    }

    public getEdges(): Float32Array {
        return this.edges;
    }

    public getCorners(): readonly Md2ViewerCornerLabel[] {
        return this.corners;
    }

    public getDescription(): string {
        return this.description;
    }

    public getCenter(): Vector3Dd {
        return this.center;
    }

    public getNormal(): Vector3Dd | null {
        return this.normal;
    }
}
