import { BufferedReader } from "@vitral/base/java/io/BufferedReader";
import { Double } from "@vitral/base/java/lang/Double";
import { Integer } from "@vitral/base/java/lang/Integer";
import { JavaArray } from "@vitral/base/java/lang/JavaArray";
import type { ArrayList } from "@vitral/base/java/util/ArrayList";
import { StringTokenizer } from "@vitral/base/java/util/StringTokenizer";
import { ColorRgb } from "@vitral/base/vsdk/toolkit/common/color/ColorRgb";
import { Matrix4x4d } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Matrix4x4d";
import { Vector3Dd } from "@vitral/base/vsdk/toolkit/common/linealAlgebra/Vector3Dd";
import type { Geometry } from "@vitral/base/vsdk/toolkit/environment/geometry/Geometry";
import { TriangleMesh } from "@vitral/base/vsdk/toolkit/environment/geometry/surface/TriangleMesh";
import { SimpleMaterial } from "@vitral/base/vsdk/toolkit/environment/material/SimpleMaterial";
import { SimpleBody } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleBody";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { File } from "../../../../java/io/File.js";
import { FileReader } from "../../../../java/io/FileReader.js";
import { PersistenceElement } from "../PersistenceElement.js";

/** Port of `vsdk.toolkit.io.geometry.ReaderGts`, the reader of GNU Triangulated Surface files. */
export class ReaderGts extends PersistenceElement {
    private static defaultMaterial(): SimpleMaterial {
        let m = new SimpleMaterial();
        m = m.withAmbient(new ColorRgb(0.2, 0.2, 0.2));
        m = m.withDiffuse(new ColorRgb(0.5, 0.9, 0.5));
        m = m.withSpecular(new ColorRgb(1, 1, 1));
        m = m.withDoubleSided(false);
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
        thing.setMaterial(ReaderGts.defaultMaterial());
        inoutSimpleBodiesArray.add(thing);
    }

    private static commonIndexBetweenEdgePair(edges: (number[] | null)[], i: number, j: number): number {
        const a = JavaArray.get(JavaArray.get(edges, i), 0);
        const b = JavaArray.get(JavaArray.get(edges, i), 1);
        const c = JavaArray.get(JavaArray.get(edges, j), 0);
        const d = JavaArray.get(JavaArray.get(edges, j), 1);

        if (a === c || a === d) {
            return a;
        }
        if (b === c || b === d) {
            return b;
        }
        return -1;
    }

    public static importEnvironment(inSceneFileFd: File, inoutSimpleScene: SimpleScene): void {
        let internalGeometry: TriangleMesh;
        internalGeometry = new TriangleMesh();

        //-----------------------------------------------------------------
        let br: BufferedReader;
        let lineOfText: string | null;

        br = new BufferedReader(new FileReader(inSceneFileFd));

        let i: number;
        let auxStringTokenizer: StringTokenizer;
        let numPoints = 0;
        let numEdges = 0;
        let numTriangles = 0;
        let v: Float64Array | null = null;
        let edges: (number[] | null)[] | null = null; // Ne*2
        let triangles: (number[] | null)[] | null = null; // Nt*3

        const newMatrix = (rows: number, columns: number): number[][] =>
            Array.from({ length: JavaArray.checkLength(rows) }, () => new Array<number>(columns).fill(0));

        for (i = 0; (lineOfText = br.readLine() ?? null) !== null; i++) {
            if (i === 0) {
                // Read file header
                auxStringTokenizer = new StringTokenizer(lineOfText, " ");
                numPoints = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
                numEdges = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
                numTriangles = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
                internalGeometry.initVertexPositionsArray(numPoints);
                v = internalGeometry.getVertexPositions();
                edges = newMatrix(numEdges, 2);
                triangles = newMatrix(numTriangles, 3);
            } else if (i >= 1 && i < 1 + numPoints) {
                // Reading a point
                let x: number;
                let y: number;
                let z: number;
                auxStringTokenizer = new StringTokenizer(lineOfText, " ");
                x = Double.parseDouble(auxStringTokenizer.nextToken().toCString());
                y = Double.parseDouble(auxStringTokenizer.nextToken().toCString());
                z = Double.parseDouble(auxStringTokenizer.nextToken().toCString());
                JavaArray.set(v, 3 * (i - 1) + 0, x);
                JavaArray.set(v, 3 * (i - 1) + 1, y);
                JavaArray.set(v, 3 * (i - 1) + 2, z);
            } else if (i >= 1 + numPoints && i < 1 + numPoints + numEdges) {
                // Reading an edge
                auxStringTokenizer = new StringTokenizer(lineOfText, " ");
                const edge = JavaArray.get(edges, i - (1 + numPoints))!;
                edge[0] = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
                edge[1] = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            } else if (i >= 1 + numPoints + numEdges && i < 1 + numPoints + numEdges + numTriangles) {
                // Reading a triangle
                auxStringTokenizer = new StringTokenizer(lineOfText, " ");
                const triangle = JavaArray.get(triangles, i - (1 + numPoints + numEdges))!;
                triangle[0] = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
                triangle[1] = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
                triangle[2] = Integer.parseInt(auxStringTokenizer.nextToken().toCString());
            }
        }

        //-----------------------------------------------------------------
        let ie1: number;
        let ie2: number;
        let ie3: number;
        let ip1: number;
        let ip2: number;
        let ip3: number;
        let t: Int32Array | null;

        internalGeometry.initTriangleArrays(numTriangles);
        t = internalGeometry.getTriangleIndexes();
        for (i = 0; i < numTriangles; i++) {
            const triangle = JavaArray.get(triangles, i)!;
            ie1 = triangle[0]! - 1;
            ie2 = triangle[1]! - 1;
            ie3 = triangle[2]! - 1;
            ip1 = ReaderGts.commonIndexBetweenEdgePair(edges!, ie1, ie2);
            ip2 = ReaderGts.commonIndexBetweenEdgePair(edges!, ie2, ie3);
            ip3 = ReaderGts.commonIndexBetweenEdgePair(edges!, ie3, ie1);
            JavaArray.set(t, 3 * i + 0, ip1 - 1);
            JavaArray.set(t, 3 * i + 1, ip2 - 1);
            JavaArray.set(t, 3 * i + 2, ip3 - 1);
        }

        //-----------------------------------------------------------------
        internalGeometry.calculateNormals();
        ReaderGts.addThing(internalGeometry, inoutSimpleScene.getSimpleBodies());
    }
}
