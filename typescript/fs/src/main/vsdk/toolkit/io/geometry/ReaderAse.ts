import { BufferedReader } from "@vitral/base/java/io/BufferedReader";
import { Integer } from "@vitral/base/java/lang/Integer";
import { NumberFormatException } from "@vitral/base/java/lang/NumberFormatException";
import type { ArrayList } from "@vitral/base/java/util/ArrayList";
import type { TriangleMeshGroup } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup";
import type { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../java/io/File.js";
import { FileReader } from "../../../../java/io/FileReader.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { _ImportedBody } from "@vitral/base/vsdk/toolkit/io/geometry/_ImportedBody";
import { _ReaderAseLine } from "./_ReaderAseLine.js";
import { _ReaderAseMeshBuilder } from "./_ReaderAseMeshBuilder.js";

/**
Port of `vsdk.toolkit.io.geometry.ReaderAse`, the reader of ASCII scene
export files (.ase) of 3D Studio MAX.

An ASE file is a tree of nodes, one per line (`_ReaderAseLine`); a node that
ends with `{` holds the nodes up to the matching `}`. Each `*GEOMOBJECT`
with a `*MESH` becomes a body named after its `*NODE_NAME`, with the
geometry that `_ReaderAseMeshBuilder` makes from its vertex and face lists.
The objects inside `*GROUP` blocks are read too. Materials,
transformations, lights, cameras and animation are not imported.
*/
export class ReaderAse extends FilePersistenceElement {
    private lineNumber = 0;

    private constructor(
        private readonly reader: BufferedReader,
        private readonly bodies: ArrayList<SimpleBody>,
    ) {
        super();
    }

    /**
    Adds to the scene a body for each mesh of the file. Throws IOException
    when a vertex or face line is malformed, or the vertices are not
    numbered in order.
    */
    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        const input = new BufferedReader(new FileReader(inSceneFileFd));
        try {
            new ReaderAse(input, inoutSimpleScene.getSimpleBodies()).readNodes();
        } finally {
            input.close();
        }
    }

    /** The next line that is not blank, or null at the end of the file. */
    private nextLine(): _ReaderAseLine | null {
        let text: string | null;

        while ((text = this.reader.readLine()) !== null) {
            this.lineNumber++;
            const line = _ReaderAseLine.parse(text, this.lineNumber);
            if (line.getKey().length > 0) {
                return line;
            }
        }
        return null;
    }

    /** The next line inside the current block, or null at its end. */
    private nextLineInBlock(): _ReaderAseLine | null {
        const line = this.nextLine();

        return line === null || line.closesBlock() ? null : line;
    }

    /** Skips the block that the line opens, if it opens one. */
    private skipBlock(line: _ReaderAseLine): void {
        let inner: _ReaderAseLine | null;

        if (line.isOpensBlock()) {
            while ((inner = this.nextLineInBlock()) !== null) {
                this.skipBlock(inner);
            }
        }
    }

    /** Reads the nodes up to the end of the current block or file. */
    private readNodes(): void {
        let line: _ReaderAseLine | null;

        while ((line = this.nextLineInBlock()) !== null) {
            if (line.getKey() === "*GEOMOBJECT" && line.isOpensBlock()) {
                this.readGeometricObject();
            } else if (line.getKey() === "*GROUP" && line.isOpensBlock()) {
                this.readNodes();
            } else {
                this.skipBlock(line);
            }
        }
    }

    private readGeometricObject(): void {
        let line: _ReaderAseLine | null;
        let name: string | null = null;
        let geometry: TriangleMeshGroup | null = null;

        while ((line = this.nextLineInBlock()) !== null) {
            if (line.getKey() === "*NODE_NAME") {
                name = line.value(0);
            } else if (line.getKey() === "*MESH" && line.isOpensBlock()) {
                geometry = this.readMesh();
            } else {
                this.skipBlock(line);
            }
        }
        if (geometry !== null) {
            const body = _ImportedBody.create(geometry, _ImportedBody.defaultMaterial(false));
            if (name !== null) {
                body.setName(name);
            }
            this.bodies.add(body);
        }
    }

    private readMesh(): TriangleMeshGroup {
        const mesh = new _ReaderAseMeshBuilder();
        let line: _ReaderAseLine | null;

        while ((line = this.nextLineInBlock()) !== null) {
            if (line.getKey() === "*MESH_VERTEX_LIST" && line.isOpensBlock()) {
                this.readVertexList(mesh);
            } else if (line.getKey() === "*MESH_FACE_LIST" && line.isOpensBlock()) {
                this.readFaceList(mesh);
            } else {
                this.skipBlock(line);
            }
        }
        return mesh.build();
    }

    /** `*MESH_VERTEX index x y z`, with the indexes in order from 0. */
    private readVertexList(mesh: _ReaderAseMeshBuilder): void {
        let line: _ReaderAseLine | null;

        while ((line = this.nextLineInBlock()) !== null) {
            if (line.getKey() !== "*MESH_VERTEX") {
                this.skipBlock(line);
                continue;
            }
            if (line.intValue(0) !== mesh.numVertices()) {
                throw line.error(
                    "is vertex " + line.intValue(0) + " where vertex " + mesh.numVertices() + " is expected",
                );
            }
            mesh.addVertex(line.doubleValue(1), line.doubleValue(2), line.doubleValue(3));
        }
    }

    /**
    `*MESH_FACE n: A: a B: b C: c AB: 1 BC: 1 CA: 1 *MESH_SMOOTHING g1,g2
    *MESH_MTLID m`. The smoothing groups may be missing, and the material is
    0 when it is missing.
    */
    private readFaceList(mesh: _ReaderAseMeshBuilder): void {
        let line: _ReaderAseLine | null;

        while ((line = this.nextLineInBlock()) !== null) {
            if (line.getKey() !== "*MESH_FACE") {
                this.skipBlock(line);
                continue;
            }
            const material = line.indexAfter("*MESH_MTLID") < 0 ? 0 : line.intValue(line.indexAfter("*MESH_MTLID"));
            mesh.addFace(
                ReaderAse.vertexOfFace(line, "A:"),
                ReaderAse.vertexOfFace(line, "B:"),
                ReaderAse.vertexOfFace(line, "C:"),
                ReaderAse.smoothingGroups(line),
                material,
            );
        }
    }

    private static vertexOfFace(line: _ReaderAseLine, label: string): number {
        const index = line.indexAfter(label);

        if (index < 0) {
            throw line.error("misses the vertex " + label);
        }
        return line.intValue(index);
    }

    private static smoothingGroups(line: _ReaderAseLine): number[] {
        const index = line.indexAfter("*MESH_SMOOTHING");

        if (index < 0 || line.value(index).startsWith("*")) {
            return [-1];
        }
        const groups = line.value(index).split(",");
        // Java's String.split drops the empty strings at the end
        while (groups.length > 1 && groups[groups.length - 1] === "") {
            groups.pop();
        }
        const values: number[] = [];
        for (const group of groups) {
            try {
                values.push(Integer.parseInt(group));
            } catch (e) {
                if (e instanceof NumberFormatException) {
                    throw line.error('has the smoothing groups "' + line.value(index) + '"');
                }
                throw e;
            }
        }
        return values;
    }
}
