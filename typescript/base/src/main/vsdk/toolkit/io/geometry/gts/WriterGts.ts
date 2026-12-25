import { Double } from "../../../../../java/lang/Double.js";
import type { OutputStream } from "../../../../../java/io/OutputStream.js";
import type { Geometry } from "../../../environment/geometry/Geometry.js";
import { FunctionalExplicitSurface } from "../../../environment/geometry/surface/FunctionalExplicitSurface.js";
import { TriangleMesh } from "../../../environment/geometry/surface/TriangleMesh.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";

class _WriterGtsEdge extends FilePersistenceElement {
    private from: number = 0;
    private to: number = 0;

    public getFrom(): number {
        return this.from;
    }

    public setFrom(value: number): void {
        this.from = value;
    }

    public getTo(): number {
        return this.to;
    }

    public setTo(value: number): void {
        this.to = value;
    }
}

class _WriterGtsTriangle extends FilePersistenceElement {
    private point0: number = 0;
    private point1: number = 0;
    private point2: number = 0;

    public getPoint0(): number {
        return this.point0;
    }

    public setPoint0(value: number): void {
        this.point0 = value;
    }

    public getPoint1(): number {
        return this.point1;
    }

    public setPoint1(value: number): void {
        this.point1 = value;
    }

    public getPoint2(): number {
        return this.point2;
    }

    public setPoint2(value: number): void {
        this.point2 = value;
    }
}

/**
Port of `vsdk.toolkit.io.geometry.WriterGts`: writes the triangle meshes of a
scene (and the internal meshes of its functional explicit surfaces) as GNU
Triangulated Surface (GTS) text: vertices, edges and faces made of edges.
*/
export class WriterGts extends FilePersistenceElement {
    private static addEdge(edges: _WriterGtsEdge[], from: number, to: number): number {
        for (let i: number = 0; i < edges.length; i++) {
            const e: _WriterGtsEdge = edges[i]!;
            if ((e.getFrom() === from && e.getTo() === to) || (e.getFrom() === to && e.getTo() === from)) {
                return i;
            }
        }

        const i: number = edges.length;
        const e: _WriterGtsEdge = new _WriterGtsEdge();
        e.setFrom(from);
        e.setTo(to);
        edges.push(e);
        return i;
    }

    /// BORROW: `meshRef`: valid during the call
    private static exportMesh(inOutputStream: OutputStream, meshRef: TriangleMesh, offset: number): number {
        const nv: number = meshRef.getNumVertices();
        const nt: number = meshRef.getNumTriangles();
        const edges: _WriterGtsEdge[] = [];
        const triangles: _WriterGtsTriangle[] = [];

        //- Compute edges -------------------------------------------------
        const t: Int32Array = meshRef.getTriangleIndexes()!;
        for (let i: number = 0; i < nt; i++) {
            const tt: _WriterGtsTriangle = new _WriterGtsTriangle();
            tt.setPoint0(WriterGts.addEdge(edges, t[3 * i]!, t[3 * i + 1]!));
            tt.setPoint1(WriterGts.addEdge(edges, t[3 * i + 1]!, t[3 * i + 2]!));
            tt.setPoint2(WriterGts.addEdge(edges, t[3 * i + 2]!, t[3 * i]!));
            triangles.push(tt);
        }

        //- Write GTS header ----------------------------------------------
        FilePersistenceElement.writeAsciiLine(
            inOutputStream,
            "" + nv + " " + edges.length + " " + triangles.length + " GtsSurface GtsFace GtsEdge GtsVertex",
        );

        //- Write vertices ------------------------------------------------
        const v: Float64Array = meshRef.getVertexPositions()!;
        for (let i: number = 0; i < nv; i++) {
            FilePersistenceElement.writeAsciiLine(
                inOutputStream,
                Double.toString(v[3 * i]!) +
                    " " +
                    Double.toString(v[3 * i + 1]!) +
                    " " +
                    Double.toString(v[3 * i + 2]!),
            );
        }

        //- Write edges ---------------------------------------------------
        for (const e of edges) {
            FilePersistenceElement.writeAsciiLine(inOutputStream, "" + (e.getFrom() + 1) + " " + (e.getTo() + 1));
        }

        //- Write triangles -----------------------------------------------
        for (const tt of triangles) {
            FilePersistenceElement.writeAsciiLine(
                inOutputStream,
                "" + (tt.getPoint0() + 1) + " " + (tt.getPoint1() + 1) + " " + (tt.getPoint2() + 1),
            );
        }

        return offset + nv;
    }

    /// BORROW: `inSceneRef`: valid during the call
    public static exportEnvironment(inOutputStream: OutputStream, inSceneRef: SimpleScene): void {
        const objs = inSceneRef.getSimpleBodies();
        let baseVertexStart: number = 0;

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
            }

            //-----------------------------------------------------------------
            if (meshRef !== null) {
                baseVertexStart += WriterGts.exportMesh(inOutputStream, meshRef, baseVertexStart);
            }
        }
    }
}
