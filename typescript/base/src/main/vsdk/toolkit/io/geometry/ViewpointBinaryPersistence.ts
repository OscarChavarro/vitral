import { BufferedInputStream } from "../../../../java/io/BufferedInputStream.js";
import type { InputStream } from "../../../../java/io/InputStream.js";
import type { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../common/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import { VSDK } from "../../common/VSDK.js";
import { Logger } from "../../common/logging/Logger.js";
import type { Geometry } from "../../environment/geometry/Geometry.js";
import { QuadMesh } from "../../environment/geometry/surface/QuadMesh.js";
import { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import { SimpleBody } from "../../environment/scene/SimpleBody.js";
import type { SimpleScene } from "../../environment/scene/SimpleScene.js";
import { PersistenceElement } from "../PersistenceElement.js";

/** Port of `vsdk.toolkit.io.geometry.ViewpointBinaryPersistence`. */
export class ViewpointBinaryPersistence extends PersistenceElement {
    private static defaultMaterial(): SimpleMaterial {
        let m = new SimpleMaterial();
        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.5, 0.9, 0.5));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        return m;
    }

    private static addThing(g: Geometry, inoutSimpleBodiesArray: ArrayList<SimpleBody> | null): void {
        if (inoutSimpleBodiesArray === null) return;
        let thing: SimpleBody;
        thing = new SimpleBody();
        thing.setGeometry(g);
        thing.setPosition(new Vector3Dd());
        thing.setRotation(new Matrix4x4d());
        thing.setRotationInverse(new Matrix4x4d());
        thing.setMaterial(ViewpointBinaryPersistence.defaultMaterial());
        inoutSimpleBodiesArray.add(thing);
    }

    public static importViewpointPolygonBinary(
        inGeometryFd: InputStream,
        inColorFd: InputStream,
        inoutScene: SimpleScene,
    ): void {
        let binVersion: number;
        let primitiveType: number;
        let mesh: QuadMesh;
        const gIs = new BufferedInputStream(inGeometryFd);
        const cIs = new BufferedInputStream(inColorFd);

        binVersion = PersistenceElement.readLongBE(gIs);
        if (binVersion !== 0) {
            Logger.reportMessage(null, VSDK.WARNING, "importViewpointPolygonBinary", "Wrong file format");
            return;
        }

        primitiveType = PersistenceElement.readLongBE(gIs);
        if (primitiveType !== 0x07) {
            Logger.reportMessage(
                null,
                VSDK.WARNING,
                "importViewpointPolygonBinary",
                "Primitive type [" + primitiveType + "] not supported.",
            );
            return;
        }

        mesh = new QuadMesh();

        let numIndexes: number;
        let numQuads: number;
        let numVertices: number;
        numQuads = PersistenceElement.readLongBE(gIs);
        numIndexes = PersistenceElement.readLongBE(gIs);
        void numIndexes;
        numVertices = PersistenceElement.readLongBE(gIs);

        mesh.initVertexPositionsArray(numVertices | 0);
        mesh.initVertexNormalsArray();
        mesh.initVertexColorsArray();
        mesh.initQuadArrays(numQuads | 0);

        let v: Float64Array;
        let n: Float64Array;
        let c: Float64Array;
        v = mesh.getVertexPositions()!;
        n = mesh.getVertexNormals()!;
        c = mesh.getVertexColors()!;
        const q = mesh.getQuadIndices()!;
        let i: number;

        for (i = 0; i < numVertices; i++) {
            v[3 * i] = PersistenceElement.readFloatBE(gIs);
            v[3 * i + 1] = PersistenceElement.readFloatBE(gIs);
            v[3 * i + 2] = PersistenceElement.readFloatBE(gIs);
        }
        for (i = 0; i < numVertices; i++) {
            n[3 * i] = PersistenceElement.readFloatBE(gIs);
            n[3 * i + 1] = PersistenceElement.readFloatBE(gIs);
            n[3 * i + 2] = PersistenceElement.readFloatBE(gIs);
        }
        for (i = 0; i < numQuads; i++) {
            q[4 * i] = PersistenceElement.readLongBE(gIs) | 0;
            q[4 * i + 1] = PersistenceElement.readLongBE(gIs) | 0;
            q[4 * i + 2] = PersistenceElement.readLongBE(gIs) | 0;
            q[4 * i + 3] = PersistenceElement.readLongBE(gIs) | 0;
            q[4 * i]!--;
            q[4 * i + 1]!--;
            q[4 * i + 2]!--;
            q[4 * i + 3]!--;
        }

        let dummy: number;
        for (i = 0; i < numVertices; i++) {
            c[3 * i] = PersistenceElement.readFloatBE(cIs);
            c[3 * i + 1] = PersistenceElement.readFloatBE(cIs);
            c[3 * i + 2] = PersistenceElement.readFloatBE(cIs);
            dummy = PersistenceElement.readFloatBE(cIs);
            void dummy;
        }

        ViewpointBinaryPersistence.addThing(mesh, inoutScene.getSimpleBodies());
    }
}
