import type { WorkerExecutionOptions } from "../../../../../java/concurrent/WorkerProtocol.js";
import type { InputStream } from "../../../../../java/io/InputStream.js";
import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Logger } from "../../../common/logging/Logger.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import { SimpleMaterial } from "../../../environment/material/SimpleMaterial.js";
import { SimpleBody } from "../../../environment/scene/SimpleBody.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";
import type { ReaderPlyWorkerFactory } from "./ReaderPlyMeshWorker.js";
import { ReaderPlyResult } from "./ReaderPlyResult.js";
import { _ReaderPlyHeader, type _ReaderPlyElement } from "./_ReaderPlyHeader.js";
import { _ReaderPlyRecords } from "./_ReaderPlyRecords.js";

type TriangleIndices = readonly [number, number, number];

/**
Reader of PLY polygon files (the Stanford triangle format), in ASCII or in
binary of either byte order.

The vertices give a point cloud, and the faces, cut in fans of triangles, a
triangle mesh, assembled in two workers. Only the `x`, `y` and `z`
properties of the vertices and the `vertex_indices` (or `vertex_index`) list
of the faces are used; other properties and elements are skipped. The model
is turned as `ReaderObj` turns its models: the y axis of the file becomes the
z axis.
*/
export class ReaderPly extends FilePersistenceElement {
    private static defaultMaterial(): SimpleMaterial {
        return new SimpleMaterial()
            .withAmbient(new ColorRgb(0.18, 0.18, 0.18))
            .withDiffuse(new ColorRgb(0.72, 0.76, 0.7))
            .withSpecular(new ColorRgb(0.2, 0.2, 0.2))
            .withDoubleSided(false);
    }

    /// BORROW: `geometryRef`: valid during the call
    private static addThing(geometryRef: Geometry, bodies: ArrayList<SimpleBody>): void {
        /// OWN: handed to list `bodies`
        const thing = new SimpleBody();
        thing.setGeometry(geometryRef);
        thing.setPosition(new Vector3Dd());
        thing.setRotation(new Matrix4x4d());
        thing.setRotationInverse(new Matrix4x4d());
        thing.setMaterial(ReaderPly.defaultMaterial());
        bodies.add(thing);
    }

    /** The x, y and z of a vertex record; 0 for those it has not. */
    private static readVertex(element: _ReaderPlyElement, records: _ReaderPlyRecords): Vector3Dd {
        let x = 0;
        let y = 0;
        let z = 0;

        for (const property of element.getProperties()) {
            if (!records.hasMore()) {
                break;
            }
            if (property.isList()) {
                records.skipList(property);
                continue;
            }
            const value = records.readDouble(property.getType());
            if (property.getName() === "x") {
                x = value;
            } else if (property.getName() === "y") {
                y = value;
            } else if (property.getName() === "z") {
                z = value;
            }
        }
        return new Vector3Dd(x, y, z);
    }

    /** Adds the triangles of the vertex index lists of a face record. */
    /// BORROW: `trianglesRef`: valid during the call
    private static readFace(
        element: _ReaderPlyElement,
        records: _ReaderPlyRecords,
        trianglesRef: TriangleIndices[],
    ): void {
        for (const property of element.getProperties()) {
            if (!records.hasMore()) {
                break;
            }
            if (property.isFaceIndexList()) {
                const count = records.readInt(property.getCountType()!);
                const indices: number[] = [];
                for (let i = 0; i < count && records.hasMore(); i++) {
                    indices.push(records.readInt(property.getType()));
                }
                ReaderPly.addFaceTriangles(indices, trianglesRef);
            } else if (property.isList()) {
                records.skipList(property);
            } else {
                records.skip(property.getType());
            }
        }
    }

    /** The fan of triangles of a polygon: (0, i - 1, i) for each i. */
    /// BORROW: `trianglesRef`: valid during the call
    private static addFaceTriangles(indices: readonly number[], trianglesRef: TriangleIndices[]): void {
        for (let i = 2; i < indices.length; i++) {
            trianglesRef.push([indices[0]!, indices[i - 1]!, indices[i]!]);
        }
    }

    /// BORROW: `optionsRef`: valid during the call
    /// OWN (return): new mesh, or null without triangles; the caller owns it
    private static async buildTriangleMesh(
        vertices: ArrayList<Vector3Dd>,
        triangles: readonly TriangleIndices[],
        createWorker: ReaderPlyWorkerFactory,
        optionsRef?: WorkerExecutionOptions,
    ): Promise<TriangleMesh | null> {
        if (vertices.isEmpty() || triangles.length === 0) return null;

        const coordinates = vertices.toArray().map((v) => [v.x(), v.y(), v.z()]);
        const indices = new Int32Array(triangles.length * 3);
        for (let i = 0; i < triangles.length; i++) indices.set(triangles[i]!, i * 3);

        /// BORROW: object of another owner; valid in this function
        const vertexWorkerRef = createWorker();
        try {
            /// BORROW: object of another owner; valid in this function
            const triangleWorkerRef = createWorker();
            try {
                const [vertexPart, trianglePart] = await Promise.all([
                    vertexWorkerRef.execute({ kind: "vertices", coordinates }, optionsRef),
                    triangleWorkerRef.execute({ kind: "triangles", indices, vertexCount: vertices.size() }, optionsRef),
                ]);
                if (vertexPart.kind !== "vertices" || trianglePart.kind !== "triangles") {
                    throw new IOException("Unexpected PLY mesh worker response");
                }
                if (trianglePart.indices.length === 0) return null;

                /// OWN: returned to the caller
                const mesh = new TriangleMesh();
                mesh.setName("PLY mesh");
                mesh.initVertexPositionsArray(vertices.size());
                mesh.getVertexPositions()!.set(vertexPart.positions);
                mesh.initTriangleArrays(trianglePart.indices.length / 3);
                mesh.getTriangleIndexes()!.set(trianglePart.indices);
                mesh.calculateNormals();
                mesh.setMaterials([ReaderPly.defaultMaterial()]);
                mesh.setMaterialRanges([[0, 0]]);
                return mesh;
            } finally {
                triangleWorkerRef.terminate();
            }
        } finally {
            vertexWorkerRef.terminate();
        }
    }

    private static rotateLikeObj(vertices: ArrayList<Vector3Dd>): void {
        const rotation = new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(1, 0, 0));
        for (let i = 0; i < vertices.size(); i++) {
            vertices.set(i, rotation.multiply(vertices.get(i)));
        }
    }

    /// OWN (return): new object; the caller owns it
    public static async importGeometry(
        input: InputStream,
        createWorker: ReaderPlyWorkerFactory,
        signal?: AbortSignal,
    ): Promise<ReaderPlyResult> {
        signal?.throwIfAborted();
        const header = _ReaderPlyHeader.read(input);
        /// OWN: released at the end of this function
        const records = _ReaderPlyRecords.of(header, input);
        const vertices = new ArrayList<Vector3Dd>();
        const triangles: TriangleIndices[] = [];

        for (const element of header.getElements()) {
            for (let i = 0; i < element.getCount(); i++) {
                records.begin();
                if (element.getName() === "vertex") {
                    vertices.add(ReaderPly.readVertex(element, records));
                } else if (element.getName() === "face") {
                    ReaderPly.readFace(element, records, triangles);
                } else {
                    records.skipRest(element);
                }
            }
        }

        ReaderPly.rotateLikeObj(vertices);
        /// OWN: returned to the caller
        const result = new ReaderPlyResult();
        result.setPointCloud(vertices);
        result.setTriangleMesh(
            await ReaderPly.buildTriangleMesh(
                vertices,
                triangles,
                createWorker,
                signal === undefined ? undefined : { signal },
            ),
        );
        return result;
    }

    /// BORROW: `sceneRef`: valid during the call
    public static async importEnvironment(
        input: InputStream,
        sceneRef: SimpleScene,
        createWorker: ReaderPlyWorkerFactory,
        signal?: AbortSignal,
    ): Promise<void> {
        /// OWN: released at the end of this function
        const result = await ReaderPly.importGeometry(input, createWorker, signal);
        if (result.getTriangleMesh() === null) {
            Logger.reportMessage(
                null,
                Logger.WARNING,
                "ReaderPly.importEnvironment",
                "PLY file contains no triangle mesh",
            );
            return;
        }
        ReaderPly.addThing(result.getTriangleMesh()!, sceneRef.getSimpleBodies());
    }
}
