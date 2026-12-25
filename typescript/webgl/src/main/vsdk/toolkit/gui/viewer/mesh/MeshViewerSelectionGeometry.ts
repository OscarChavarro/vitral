import { TriangleMesh, Vector3Dd, type Matrix4x4d, type SimpleScene } from "@vitral/base";
import type { ViewerSelectionPrimitives } from "../common/WebGLViewerSelectionRenderer.js";
import type { MeshViewerSelection } from "./MeshViewerElementPath.js";

/**
What `MeshAssetViewer` draws for a selection, in world coordinates: the
selected triangles and their edges (with a cross at a selected vertex), the
center of the selection, and the direction it faces.
*/
export class MeshViewerSelectionGeometry implements ViewerSelectionPrimitives {
    /** The size of the cross at a vertex, as a fraction of the size of its mesh. */
    private static readonly VERTEX_CROSS_SIZE = 0.03;
    private static readonly MIN_NORMAL_LENGTH = 1.0e-12;

    private constructor(
        private readonly triangles: Float32Array,
        private readonly edges: Float32Array,
        private readonly center: Vector3Dd,
        /** The unit vector the selection faces, toward a viewer of its outer side; null for none. */
        private readonly normal: Vector3Dd | null,
    ) {}

    /** @return the geometry of the selection, or null when it has nothing to draw */
    public static build(scene: SimpleScene, selection: MeshViewerSelection): MeshViewerSelectionGeometry | null {
        const self = MeshViewerSelectionGeometry;
        const triangles: number[] = [];
        const edges: number[] = [];
        const min = [Infinity, Infinity, Infinity];
        const max = [-Infinity, -Infinity, -Infinity];
        const include = (p: Vector3Dd): void => {
            [p.x(), p.y(), p.z()].forEach((c, i) => {
                min[i] = Math.min(min[i]!, c);
                max[i] = Math.max(max[i]!, c);
            });
        };
        let normal: Vector3Dd | null = null;

        for (const part of selection.parts) {
            const placed = self.placedMesh(scene, part.body);
            if (placed === null) {
                continue;
            }
            const count = placed.mesh.getNumTriangles();
            const list = part.triangles ?? Array.from({ length: count }, (_, t) => t);
            for (const t of list) {
                if (t < 0 || t >= count) {
                    continue;
                }
                const corners = self.corners(placed.mesh, t).map((v) => placed.position(v));
                corners.forEach(include);
                self.pushTriangle(triangles, edges, corners);
            }
            if (selection.faced && list.length === 1) {
                normal = self.faceNormal(placed, list[0]!);
            }
        }

        const vertex = selection.vertex;
        if (vertex !== null) {
            const placed = self.placedMesh(scene, vertex.body);
            if (placed === null) {
                return null;
            }
            const position = placed.position(vertex.index);
            include(position);
            const indexes = placed.mesh.getTriangleIndexes() ?? new Int32Array(0);
            for (let t = 0; 3 * t < indexes.length; t++) {
                if (
                    indexes[3 * t] === vertex.index ||
                    indexes[3 * t + 1] === vertex.index ||
                    indexes[3 * t + 2] === vertex.index
                ) {
                    self.pushTriangle(
                        triangles,
                        edges,
                        self.corners(placed.mesh, t).map((v) => placed.position(v)),
                    );
                }
            }
            self.pushCross(edges, position, placed.size * self.VERTEX_CROSS_SIZE);
            normal = placed.normal(vertex.index);
        }

        if (triangles.length === 0 && edges.length === 0) {
            return null;
        }
        const center = new Vector3Dd((min[0]! + max[0]!) / 2, (min[1]! + max[1]!) / 2, (min[2]! + max[2]!) / 2);
        return new MeshViewerSelectionGeometry(new Float32Array(triangles), new Float32Array(edges), center, normal);
    }

    /** The mesh of a body, with its vertices placed by the transformation of the body. */
    private static placedMesh(
        scene: SimpleScene,
        body: number,
    ): {
        mesh: TriangleMesh;
        size: number;
        position(vertex: number): Vector3Dd;
        normal(vertex: number): Vector3Dd | null;
    } | null {
        const bodies = scene.getSimpleBodies();
        if (body < 0 || body >= bodies.size()) {
            return null;
        }
        const simpleBody = bodies.get(body);
        const mesh = simpleBody.getGeometry();
        const positions = mesh instanceof TriangleMesh ? mesh.getVertexPositions() : null;
        if (!(mesh instanceof TriangleMesh) || positions === null) {
            return null;
        }
        const matrix: Matrix4x4d = simpleBody.getTransformationMatrix();
        const local = (v: number): Vector3Dd =>
            new Vector3Dd(positions[3 * v]!, positions[3 * v + 1]!, positions[3 * v + 2]!);
        const position = (v: number): Vector3Dd => matrix.multiply(local(v));
        const normals = mesh.getVertexNormals();
        const normal = (v: number): Vector3Dd | null => {
            if (normals === null || normals.length < 3 * (v + 1)) {
                return null;
            }
            const n = matrix
                .multiply(local(v).add(new Vector3Dd(normals[3 * v]!, normals[3 * v + 1]!, normals[3 * v + 2]!)))
                .subtract(position(v));
            return n.length() < MeshViewerSelectionGeometry.MIN_NORMAL_LENGTH ? null : n.normalized();
        };
        const minmax = mesh.getMinMax();
        const size = new Vector3Dd(minmax[3]! - minmax[0]!, minmax[4]! - minmax[1]!, minmax[5]! - minmax[2]!).length();
        return { mesh, size, position, normal };
    }

    private static corners(mesh: TriangleMesh, triangle: number): number[] {
        const indexes = mesh.getTriangleIndexes()!;
        return [indexes[3 * triangle]!, indexes[3 * triangle + 1]!, indexes[3 * triangle + 2]!];
    }

    /** The normal of a face, turned to the side its vertex normals point to. */
    private static faceNormal(
        placed: { mesh: TriangleMesh; position(v: number): Vector3Dd; normal(v: number): Vector3Dd | null },
        triangle: number,
    ): Vector3Dd | null {
        const corners = MeshViewerSelectionGeometry.corners(placed.mesh, triangle);
        const [a, b, c] = corners.map((v) => placed.position(v)) as [Vector3Dd, Vector3Dd, Vector3Dd];
        let normal = b.subtract(a).crossProduct(c.subtract(a));
        if (normal.length() < MeshViewerSelectionGeometry.MIN_NORMAL_LENGTH) {
            return null;
        }
        normal = normal.normalized();
        const side = corners.reduce((sum, v) => {
            const n = placed.normal(v);
            return n === null ? sum : sum + n.dotProduct(normal);
        }, 0);
        return side < 0 ? normal.multiply(-1) : normal;
    }

    private static pushTriangle(triangles: number[], edges: number[], corners: Vector3Dd[]): void {
        const [a, b, c] = corners as [Vector3Dd, Vector3Dd, Vector3Dd];
        for (const p of [a, b, c]) {
            triangles.push(p.x(), p.y(), p.z());
        }
        for (const [p, q] of [
            [a, b],
            [b, c],
            [c, a],
        ] as const) {
            edges.push(p.x(), p.y(), p.z(), q.x(), q.y(), q.z());
        }
    }

    private static pushCross(edges: number[], center: Vector3Dd, size: number): void {
        for (const axis of [new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 1)]) {
            const from = center.subtract(axis.multiply(size));
            const to = center.add(axis.multiply(size));
            edges.push(from.x(), from.y(), from.z(), to.x(), to.y(), to.z());
        }
    }

    public getTriangles(): Float32Array {
        return this.triangles;
    }

    public getEdges(): Float32Array {
        return this.edges;
    }

    public getCenter(): Vector3Dd {
        return this.center;
    }

    public getNormal(): Vector3Dd | null {
        return this.normal;
    }
}
