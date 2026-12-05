import { ArrayListOfDoubles } from "@vitral/base/vsdk/toolkit/common/dataStructures/ArrayListOfDoubles";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";

interface Face {
    readonly vertices: number[];
    readonly material: number;
}

/**
Port of `vsdk.toolkit.io.geometry._ReaderAseMeshBuilder`: builds the
geometry of an ASE `*MESH` block: a triangle mesh for each smoothing group,
so that normals are smoothed only inside a group. A face of several
smoothing groups is in the mesh of each of them; a face without smoothing
group is in group -1.

Each mesh has only the vertices its faces use, in the order the faces use
them, and its faces are sorted by material identifier. Coordinates are
divided by 100.
*/
export class _ReaderAseMeshBuilder {
    private static readonly UNITS_PER_COORDINATE = 100.0;

    private readonly positions = new ArrayListOfDoubles(1024);
    /** Faces by smoothing group; `build` takes the groups in increasing order, as Java's TreeMap. */
    private readonly smoothingGroups = new Map<number, Face[]>();

    public numVertices(): number {
        return Math.trunc(this.positions.size() / 3);
    }

    public addVertex(x: number, y: number, z: number): void {
        this.positions.add(x);
        this.positions.add(y);
        this.positions.add(z);
    }

    public addFace(a: number, b: number, c: number, groups: number[], material: number): void {
        const face: Face = { vertices: [a, b, c], material };

        for (const group of groups) {
            let faces = this.smoothingGroups.get(group);
            if (faces === undefined) {
                faces = [];
                this.smoothingGroups.set(group, faces);
            }
            faces.push(face);
        }
    }

    public build(): TriangleMeshGroup {
        const meshes = new TriangleMeshGroup();
        const groups = [...this.smoothingGroups.keys()].sort((a, b) => a - b);

        for (const group of groups) {
            meshes.addMesh(this.buildMesh(this.smoothingGroups.get(group)!));
        }
        return meshes;
    }

    /** Faces with a vertex that does not exist are left out. */
    private buildMesh(faces: Face[]): TriangleMesh {
        // Array.prototype.sort is stable, as Java's List.sort
        const valid = faces.filter((face) => this.exist(face.vertices)).sort((a, b) => a.material - b.material);
        const newIndex = new Int32Array(this.numVertices()).fill(-1);
        let count = 0;
        let i: number;

        for (const face of valid) {
            for (const vertex of face.vertices) {
                if (newIndex[vertex]! < 0) {
                    newIndex[vertex] = count++;
                }
            }
        }

        const mesh = new TriangleMesh();
        mesh.initVertexPositionsArray(count);
        const meshPositions = mesh.getVertexPositions()!;
        for (i = 0; i < newIndex.length; i++) {
            if (newIndex[i]! >= 0) {
                for (let axis = 0; axis < 3; axis++) {
                    meshPositions[3 * newIndex[i]! + axis] =
                        this.positions.get(3 * i + axis) / _ReaderAseMeshBuilder.UNITS_PER_COORDINATE;
                }
            }
        }

        mesh.initTriangleArrays(valid.length);
        const triangles = mesh.getTriangleIndexes()!;
        for (i = 0; i < valid.length; i++) {
            const vertices = valid[i]!.vertices;
            triangles[3 * i] = newIndex[vertices[0]!]!;
            triangles[3 * i + 1] = newIndex[vertices[1]!]!;
            triangles[3 * i + 2] = newIndex[vertices[2]!]!;
        }
        mesh.calculateNormals();
        return mesh;
    }

    private exist(vertices: number[]): boolean {
        for (const vertex of vertices) {
            if (vertex < 0 || vertex >= this.numVertices()) {
                return false;
            }
        }
        return true;
    }
}
