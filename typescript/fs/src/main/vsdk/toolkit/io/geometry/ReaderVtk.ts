import { BufferedInputStream } from "@vitral/base/java/io/BufferedInputStream";
import type { InputStream } from "@vitral/base/java/io/InputStream";
import { Integer } from "@vitral/base/java/lang/Integer";
import { JavaArray } from "@vitral/base/java/lang/JavaArray";
import { NullPointerException } from "@vitral/base/java/lang/NullPointerException";
import { StringIndexOutOfBoundsException } from "@vitral/base/java/lang/StringIndexOutOfBoundsException";
import { StringTokenizer } from "@vitral/base/java/util/StringTokenizer";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { Vertex } from "@vitral/base/vsdk/toolkit/environment/geometry/element/Vertex";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { TriangleStripMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleStripMesh";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { PersistenceElement } from "../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.geometry.ReaderVtk`, the reader of binary legacy
VTK polygonal data. As in Java, the arrays read by the fragments are static,
so a file that lacks a section reuses the one of the previous import.
*/
export class ReaderVtk extends PersistenceElement {
    private static points: (Vector3Dd | null)[] | null = null;
    private static normals: (Vector3Dd | null)[] | null = null;
    private static stripData: number[] | null = null;
    private static polygonData: number[] | null = null;
    private static numPolygons = 0;

    private static deref<T>(value: T | null | undefined): T {
        if (value === null || value === undefined) {
            throw new NullPointerException();
        }
        return value;
    }

    private static importVtkFragment(fis: InputStream): boolean {
        let vtkDataFragment: string | null;
        let numElements: number;
        let elementType: string;
        vtkDataFragment = PersistenceElement.readAsciiLine(fis);
        let i: number;
        let numIndexesInStripSet: number;
        let numIndexesInPolygonSet: number;
        let auxStringTokenizer: StringTokenizer;

        if (vtkDataFragment !== null && vtkDataFragment.startsWith("POINTS ")) {
            //System.out.print("Reading points... ");
            auxStringTokenizer = new StringTokenizer(vtkDataFragment, " ");
            auxStringTokenizer.nextToken();
            numElements = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            elementType = auxStringTokenizer.nextToken().toCString();
            if (elementType.startsWith("float")) {
                ReaderVtk.points = new Array<Vector3Dd | null>(JavaArray.checkLength(numElements)).fill(null);
                for (i = 0; i < numElements; i++) {
                    const x = PersistenceElement.readFloatBE(fis) / 1000.0;
                    const y = PersistenceElement.readFloatBE(fis) / 1000.0;
                    const z = PersistenceElement.readFloatBE(fis) / 1000.0;
                    ReaderVtk.points[i] = new Vector3Dd(x, y, z);
                }
                //System.out.println("Ok.");
            } else {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "ReaderVtk.importVtkFragment",
                    "Current implementation does not implement reading points from type " + elementType,
                );
                return false;
            }
            PersistenceElement.readAsciiLine(fis); // Closing string
        } else if (vtkDataFragment !== null && vtkDataFragment.startsWith("TRIANGLE_STRIPS ")) {
            //System.out.print("Reading triangle strips... ");
            auxStringTokenizer = new StringTokenizer(vtkDataFragment, " ");
            auxStringTokenizer.nextToken();
            /*numElements = */ Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            numIndexesInStripSet = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            ReaderVtk.stripData = new Array<number>(JavaArray.checkLength(numIndexesInStripSet)).fill(0);
            for (i = 0; i < numIndexesInStripSet; i++) {
                ReaderVtk.stripData[i] = PersistenceElement.readLongBE(fis);
            }
            PersistenceElement.readAsciiLine(fis); // Closing string
            //System.out.println("Ok.");
        } else if (vtkDataFragment !== null && vtkDataFragment.startsWith("POLYGONS ")) {
            //System.out.print("Reading polygons... ");

            auxStringTokenizer = new StringTokenizer(vtkDataFragment, " ");
            auxStringTokenizer.nextToken();
            ReaderVtk.numPolygons = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            numIndexesInPolygonSet = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            ReaderVtk.polygonData = new Array<number>(JavaArray.checkLength(numIndexesInPolygonSet)).fill(0);
            for (i = 0; i < numIndexesInPolygonSet; i++) {
                ReaderVtk.polygonData[i] = PersistenceElement.readLongBE(fis);
            }
            PersistenceElement.readAsciiLine(fis); // Closing string

            //System.out.println("Ok.");
        } else if (vtkDataFragment !== null && vtkDataFragment.startsWith("CELL_DATA ")) {
            // Just ignore...
        } else if (vtkDataFragment !== null && vtkDataFragment.startsWith("POINT_DATA ")) {
            auxStringTokenizer = new StringTokenizer(vtkDataFragment, " ");
            auxStringTokenizer.nextToken();
            numElements = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            vtkDataFragment = PersistenceElement.readAsciiLine(fis);
            if (vtkDataFragment !== null && vtkDataFragment.startsWith("NORMALS ")) {
                auxStringTokenizer = new StringTokenizer(vtkDataFragment, " ");
                auxStringTokenizer.nextToken();
                auxStringTokenizer.nextToken();
                elementType = auxStringTokenizer.nextToken().toCString();
                if (elementType.startsWith("float")) {
                    //System.out.print("Reading normals... ");
                    ReaderVtk.normals = new Array<Vector3Dd | null>(JavaArray.checkLength(numElements)).fill(null);
                    for (i = 0; i < numElements; i++) {
                        const x = PersistenceElement.readFloatBE(fis);
                        const y = PersistenceElement.readFloatBE(fis);
                        const z = PersistenceElement.readFloatBE(fis);
                        ReaderVtk.normals[i] = new Vector3Dd(x, y, z);
                    }
                    PersistenceElement.readAsciiLine(fis); // Closing string
                    //System.out.println("Ok.");
                } else {
                    Logger.reportMessage(
                        null,
                        VSDK.WARNING,
                        "ReaderVtk.importVtkFragment",
                        "Current implementation can not read normals in data type " + elementType,
                    );
                    return false;
                }
            } else {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "ReaderVtk.importVtkFragment",
                    "Current implementation does not implement reading point data from " + vtkDataFragment,
                );
                return false;
            }
        } else {
            Logger.reportMessage(
                null,
                VSDK.WARNING,
                "ReaderVtk.importVtkFragment",
                "Current implementation does not implement reading data from " + vtkDataFragment,
            );
            return false;
        }
        return true;
    }

    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        //-----------------------------------------------------------------
        const simpleBodiesArray = inoutSimpleScene.getSimpleBodies();

        //System.out.println("Reading " + inSceneFileFd.getAbsolutePath());

        //-----------------------------------------------------------------
        const fis = new FileInputStream(inSceneFileFd);
        const bis = new BufferedInputStream(fis);

        //-----------------------------------------------------------------
        let header: string | null;

        header = PersistenceElement.readAsciiLine(bis);

        if (header === null || header.length < 1 || !header.startsWith("# vtk DataFile Version ")) {
            Logger.reportMessage(null, VSDK.WARNING, "ReaderVtk.importEnvironment", "Bad header, not in VTK format.");
            return;
        }

        //-----------------------------------------------------------------
        let vtkBinaryMode: string | null;

        /*header = */ PersistenceElement.readAsciiLine(bis);
        vtkBinaryMode = PersistenceElement.readAsciiLine(bis);

        if (vtkBinaryMode === null || vtkBinaryMode.length < 1 || !vtkBinaryMode.startsWith("BINARY")) {
            Logger.reportMessage(
                null,
                VSDK.WARNING,
                "ReaderVtk.importEnvironment",
                "Current reader implementation only supports BINARY data representation.\n" +
                    vtkBinaryMode +
                    " mode found and not supported.",
            );
            return;
        }

        //-----------------------------------------------------------------
        let vtkDataset: string | null;

        vtkDataset = PersistenceElement.readAsciiLine(bis);
        if (vtkDataset === null || vtkDataset.length < 1 || !vtkDataset.startsWith("DATASET")) {
            Logger.reportMessage(null, VSDK.WARNING, "ReaderVtk.importEnvironment", "DATASET not defined!");
            return;
        }

        let datasetType: string;
        datasetType = ReaderVtk.javaSubstring(vtkDataset, 8);
        void datasetType;

        //-----------------------------------------------------------------
        let resting: number;
        do {
            if (!ReaderVtk.importVtkFragment(bis)) return;
            resting = bis.available();
        } while (resting > 0);

        //-----------------------------------------------------------------
        let acum: number;
        let i: number;
        let j: number;
        let deltaTam: number;

        const points = ReaderVtk.deref(ReaderVtk.points);
        const vertexes: Vertex[] = new Array<Vertex>(points.length);
        let n: Vector3Dd;
        for (i = 0; i < points.length; i++) {
            const normals = ReaderVtk.deref(ReaderVtk.normals);
            if (i < normals.length) {
                n = new Vector3Dd(ReaderVtk.deref(normals[i]));
            } else {
                n = new Vector3Dd(0, 0, 1);
            }
            vertexes[i] = new Vertex(points[i]!, n);
        }

        const stripData = ReaderVtk.stripData;
        if (stripData !== null) {
            // Count strips
            for (acum = 0, i = 0; i < stripData.length; i++, acum++) {
                deltaTam = stripData[i]!;
                for (j = 0; j < deltaTam; j++) {
                    i++;
                }
            }

            // Build strips
            let strips: (number[] | null)[];

            strips = new Array<number[] | null>(acum).fill(null);

            for (acum = 0, i = 0; i < stripData.length; i++, acum++) {
                deltaTam = stripData[i]!;
                const strip = new Array<number>(JavaArray.checkLength(deltaTam | 0)).fill(0);
                strips[acum] = strip;
                for (j = 0; j < deltaTam; j++) {
                    i++;
                    JavaArray.set(strip, j, JavaArray.get(stripData, i) | 0);
                }
            }

            // Add triangle strip mesh
            const newThing = new SimpleBody();
            const geometryStrip = new TriangleStripMesh();

            geometryStrip.setVertexes(vertexes);
            geometryStrip.setStrips(strips);
            newThing.setGeometry(geometryStrip);
            simpleBodiesArray.add(newThing);
        }

        //-----------------------------------------------------------------
        let warningDisplayed = false;

        const polygonData = ReaderVtk.polygonData;
        if (polygonData !== null) {
            const triangleMesh = new TriangleMesh();
            triangleMesh.setVertexes(vertexes, true, false, false, false);

            triangleMesh.initTriangleArrays(ReaderVtk.numPolygons);

            const t = triangleMesh.getTriangleIndexes();
            //
            let p: number;
            let nn: number;
            nn = 0;
            for (i = 0; i < polygonData.length; i++) {
                p = polygonData[i]!;
                if (!warningDisplayed && p !== 3) {
                    Logger.reportMessage(
                        null,
                        VSDK.WARNING,
                        "ReaderVtk.importEnvironment",
                        "Current implementation does not manage general polygon meshes, only triangles being added",
                    );
                    warningDisplayed = true;
                    continue;
                }
                for (j = 0; j < p; j++) {
                    i++;
                    JavaArray.set(t, nn, JavaArray.get(polygonData, i) | 0);
                    nn++;
                }
            }
            //triangleMesh.calculateNormals();

            // Add triangle strip mesh
            const newThing = new SimpleBody();

            newThing.setGeometry(triangleMesh);
            simpleBodiesArray.add(newThing);
        }

        //-----------------------------------------------------------------
        //System.out.println("VTK import done.");
        bis.close();
        fis.close();
    }

    /** Java's `String.substring(begin)`, with its bounds check. */
    private static javaSubstring(text: string, begin: number): string {
        if (begin > text.length) {
            throw new StringIndexOutOfBoundsException(
                "begin " + begin + ", end " + text.length + ", length " + text.length,
            );
        }
        return text.substring(begin);
    }
}
