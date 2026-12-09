import { Double } from "../../../../../java/lang/Double.js";
import type { OutputStream } from "../../../../../java/io/OutputStream.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { FunctionalExplicitSurface } from "../../../environment/geometry/surface/FunctionalExplicitSurface.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry.WriterObj`.

Writer of the triangle meshes of a scene as a Wavefront OBJ file: an object
(`o NewObject`) for each body whose geometry is a TriangleMesh or a
FunctionalExplicitSurface (its internal mesh), in the coordinates of the
geometry (the placement of the bodies is not written). Other geometries are
skipped.

<p>OBJ files are Y up, so the positions and the normals are rotated -90
degrees about X, the inverse of what ReaderObj does: (x, y, z) is written as
(x, z, -y), exactly. The file has a single list of vertices, so the vertex
numbers of the faces of an object continue from the vertices of the objects
before it. A corner of a face refers to the texture coordinates and the
normal of the same number as its vertex, when the mesh has them.</p>
*/
export class WriterObj extends FilePersistenceElement {
    public static exportEnvironment(inOutputStream: OutputStream, inScene: SimpleScene): void {
        FilePersistenceElement.writeAsciiLine(inOutputStream, "# OBJ File generated with VitralSDK.");
        FilePersistenceElement.writeAsciiLine(inOutputStream, "# http://sophia.javeriana.edu.co/~ochavarr");

        let verticesBefore: number = 0;
        const bodies = inScene.getSimpleBodies();
        for (let i: number = 0; i < bodies.size(); i++) {
            const mesh: TriangleMesh | null = WriterObj.meshOf(bodies.get(i).getGeometry());
            if (mesh !== null) {
                WriterObj.exportMesh(inOutputStream, mesh, verticesBefore);
                verticesBefore += mesh.getNumVertices();
            }
        }
    }

    /** The triangle mesh that a geometry is or has, or null. */
    private static meshOf(geometry: Geometry | null): TriangleMesh | null {
        if (geometry instanceof FunctionalExplicitSurface) {
            return geometry.getInternalTriangleMesh();
        }
        if (geometry instanceof TriangleMesh) {
            return geometry;
        }
        return null;
    }

    /**
    Writes the vertices of the mesh and its object, whose vertex numbers
    start after `verticesBefore`.
    */
    private static exportMesh(out: OutputStream, mesh: TriangleMesh, verticesBefore: number): void {
        const numVertices: number = mesh.getNumVertices();
        const numTriangles: number = mesh.getNumTriangles();
        const positions: Float64Array = mesh.getVertexPositions()!;
        const normals: Float64Array | null = mesh.getVertexNormals();
        const uvs: Float64Array | null = mesh.getVertexUvs();
        const triangles: Int32Array = mesh.getTriangleIndexes()!;
        let i: number;

        FilePersistenceElement.writeAsciiLine(out, "# " + numVertices + " vertex positions");
        for (i = 0; i < numVertices; i++) {
            FilePersistenceElement.writeAsciiLine(out, "v " + WriterObj.yUp(positions, i));
        }

        FilePersistenceElement.writeAsciiLine(out, "# " + numVertices + " vertex texture coordinates");
        for (i = 0; i < numVertices && uvs !== null; i++) {
            FilePersistenceElement.writeAsciiLine(
                out,
                "vt " + Double.toString(uvs[2 * i]!) + " " + Double.toString(uvs[2 * i + 1]!),
            );
        }

        FilePersistenceElement.writeAsciiLine(out, "# " + numVertices + " vertex normals");
        for (i = 0; i < numVertices && normals !== null; i++) {
            FilePersistenceElement.writeAsciiLine(out, "vn " + WriterObj.yUp(normals, i));
        }

        FilePersistenceElement.writeAsciiLine(out, "# " + numTriangles + " triangles");
        FilePersistenceElement.writeAsciiLine(out, "o NewObject");
        for (i = 0; i < numTriangles; i++) {
            FilePersistenceElement.writeAsciiLine(
                out,
                "f " +
                    WriterObj.corner(triangles[3 * i]! + verticesBefore + 1, uvs, normals) +
                    " " +
                    WriterObj.corner(triangles[3 * i + 1]! + verticesBefore + 1, uvs, normals) +
                    " " +
                    WriterObj.corner(triangles[3 * i + 2]! + verticesBefore + 1, uvs, normals),
            );
        }
    }

    /**
    The coordinates of the i-th vector of the array, rotated to Y up (0 - y
    writes a 0 as 0.0, not -0.0).
    */
    private static yUp(vectors: Float64Array, i: number): string {
        return (
            Double.toString(vectors[3 * i]!) +
            " " +
            Double.toString(vectors[3 * i + 2]!) +
            " " +
            Double.toString(0.0 - vectors[3 * i + 1]!)
        );
    }

    /**
    A corner of a face: the number of its vertex, followed by the same number
    for its texture coordinates (`n/n`), its normal (`n//n`) or both
    (`n/n/n`), as the mesh has them.
    */
    private static corner(number: number, uvs: Float64Array | null, normals: Float64Array | null): string {
        const n: string = String(number);
        if (normals !== null) {
            return n + "/" + (uvs !== null ? n : "") + "/" + n;
        }
        return uvs !== null ? n + "/" + n : n;
    }
}
