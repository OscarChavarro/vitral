import { BufferedOutputStream } from "../../../../../java/io/BufferedOutputStream.js";
import type { OutputStream } from "../../../../../java/io/OutputStream.js";
import { Logger } from "../../../common/logging/Logger.js";
import { VSDK } from "../../../common/VSDK.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { FunctionalExplicitSurface } from "../../../environment/geometry/surface/FunctionalExplicitSurface.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry.WriterVtk`: writes the first triangle mesh
of a scene (or the internal mesh of a functional explicit surface) as a
Kitware VTK legacy binary file (positions scaled by 1000, big endian).
*/
export class WriterVtk extends FilePersistenceElement {
    /// BORROW: `meshRef`: valid during the call
    private static exportMesh(inOutputStream: OutputStream, meshRef: TriangleMesh): void {
        const v: Float64Array = meshRef.getVertexPositions()!;
        const n: Float64Array | null = meshRef.getVertexNormals();
        const t: Int32Array = meshRef.getTriangleIndexes()!;

        let line: string;
        FilePersistenceElement.writeAsciiLine(inOutputStream, "DATASET POLYDATA");

        //-----------------------------------------------------------------
        line = "POINTS " + Math.trunc(v.length / 3) + " float";
        FilePersistenceElement.writeAsciiLine(inOutputStream, line);
        let val: number;
        for (let i: number = 0; i < v.length; i++) {
            val = Math.fround(v[i]! * 1000.0);
            FilePersistenceElement.writeFloatBE(inOutputStream, val);
        }
        FilePersistenceElement.writeAsciiLine(inOutputStream, "");

        //-----------------------------------------------------------------
        const nt: number = Math.trunc(t.length / 3);
        line = "POLYGONS " + nt + " " + nt * 4;
        FilePersistenceElement.writeAsciiLine(inOutputStream, line);
        const p: number = 3;
        for (let i: number = 0; i < nt; i++) {
            FilePersistenceElement.writeLongBE(inOutputStream, p);
            FilePersistenceElement.writeLongBE(inOutputStream, t[3 * i + 0]!);
            FilePersistenceElement.writeLongBE(inOutputStream, t[3 * i + 1]!);
            FilePersistenceElement.writeLongBE(inOutputStream, t[3 * i + 2]!);
        }
        FilePersistenceElement.writeAsciiLine(inOutputStream, "");

        //-----------------------------------------------------------------
        if (n !== null) {
            line = "CELL_DATA " + nt;
            FilePersistenceElement.writeAsciiLine(inOutputStream, line);
            line = "POINT_DATA " + Math.trunc(v.length / 3);
            FilePersistenceElement.writeAsciiLine(inOutputStream, line);
            line = "NORMALS Normals float";
            FilePersistenceElement.writeAsciiLine(inOutputStream, line);
            for (let i: number = 0; i < Math.trunc(v.length / 3); i++) {
                val = Math.fround(n[3 * i + 0]!);
                FilePersistenceElement.writeFloatBE(inOutputStream, val);
                val = Math.fround(n[3 * i + 1]!);
                FilePersistenceElement.writeFloatBE(inOutputStream, val);
                val = Math.fround(n[3 * i + 2]!);
                FilePersistenceElement.writeFloatBE(inOutputStream, val);
            }
            FilePersistenceElement.writeAsciiLine(inOutputStream, "");
        }
        inOutputStream.close();
    }

    /// BORROW: `inSceneRef`: valid during the call
    public static exportEnvironment(inOutputStream: OutputStream, inSceneRef: SimpleScene): void {
        let bos: OutputStream;
        if (inOutputStream instanceof BufferedOutputStream) {
            bos = inOutputStream;
        } else {
            bos = new BufferedOutputStream(inOutputStream);
        }

        //-----------------------------------------------------------------
        FilePersistenceElement.writeAsciiLine(bos, "# vtk DataFile Version 3.0");
        FilePersistenceElement.writeAsciiLine(bos, "vtk output");
        FilePersistenceElement.writeAsciiLine(bos, "BINARY");

        //-----------------------------------------------------------------
        let exported: boolean = false;
        const objs = inSceneRef.getSimpleBodies();

        for (let i: number = 0; i < objs.size(); i++) {
            //-----------------------------------------------------------------
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const gRef: Geometry | null = objs.get(i).getGeometry();
            /// BORROW: result of `FunctionalExplicitSurface.getInternalTriangleMesh`, `gRef`; valid in this function
            let meshRef: TriangleMesh | null = null;
            if (gRef instanceof FunctionalExplicitSurface) {
                meshRef = gRef.getInternalTriangleMesh();
            } else if (gRef instanceof TriangleMesh) {
                meshRef = gRef;
            } else {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "WriterVtk.exportEnvironment",
                    "Current writer implementation only supports writing of triangle meshes. Object skipped.",
                );
            }

            //-----------------------------------------------------------------
            if (meshRef !== null) {
                if (!exported) {
                    WriterVtk.exportMesh(bos, meshRef);
                    exported = true;
                } else {
                    Logger.reportMessage(
                        null,
                        VSDK.WARNING,
                        "WriterVtk.exportEnvironment",
                        "Current writer implementation only supports writing ONE triangle meshes. Only first mesh exported, remaining meshes skipped.",
                    );
                }
            }
        }
    }
}
