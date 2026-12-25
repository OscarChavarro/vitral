import { IllegalStateException } from "../../../../../../java/lang/IllegalStateException.js";
import type { IntegerKeyHashMap } from "../../../../../../java/util/IntegerKeyHashMap.js";
import { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { _PolyhedralBoundedSolidEdge } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidVertex } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.js";
import { _StepEntity } from "./_StepEntity.js";
import { _StepTokenizer } from "./_StepTokenizer.js";

/**
Traverses the flat entity map produced by `_StepTokenizer` and
reconstructs a `PolyhedralBoundedSolid` by direct half-edge
construction.

Traversal root is the single MANIFOLD_SOLID_BREP entity, from which
the reconstruction descends:

  MANIFOLD_SOLID_BREP
    -> CLOSED_SHELL -> [ADVANCED_FACE]
       -> [FACE_OUTER_BOUND | FACE_BOUND] -> EDGE_LOOP
          -> [ORIENTED_EDGE] -> EDGE_CURVE
             -> VERTEX_POINT -> CARTESIAN_POINT

The reconstruction proceeds in four passes to avoid forward-reference
issues inherent in the circular half-edge data structure:

  Pass 1 — Vertex positions: collect every reachable VERTEX_POINT
            and create one `_PolyhedralBoundedSolidVertex` per point.
  Pass 2 — Face / loop / half-edge topology: for each ADVANCED_FACE,
            create its face, loops, and half-edges in loop traversal
            order; record which EDGE_CURVE each half-edge belongs to
            and whether the oriented edge was .T. or .F.
  Pass 3 — Edge wiring: group half-edges by EDGE_CURVE id; for each
            pair create one `_PolyhedralBoundedSolidEdge`, assign the
            .T. half as rightHalf and the .F. half as leftHalf, and
            write parentEdge on both.
  Pass 4 — Emanating half-edge: for each vertex, set
            `emanatingHalfEdge` to the first half-edge built from it.

Everything is numbered in the order the faces reach it: the faces in the
order of the CLOSED_SHELL, the vertices in the order their EDGE_CURVEs are
first reached (start vertices, then end vertices), and the edges in that
same EDGE_CURVE order.

Orientation assumptions (same as in the writer):
  - ORIENTED_EDGE .T. → the contributing vertex for the loop position
    is the EDGE_CURVE start vertex (= rightHalf in Mantyla terms).
  - ORIENTED_EDGE .F. → the contributing vertex is the EDGE_CURVE end
    vertex.

Edge geometry tolerance:
  Vertex positions are always taken from the VERTEX_POINT references
  in EDGE_CURVE params[1] and params[2], never from the geometry
  entity in params[3].  Consequently the geometry type in params[3]
  is irrelevant to topological reconstruction and is accepted without
  validation.  Supported geometry types include:
    - LINE               — straight edge (produced by StepWriter)
    - SURFACE_CURVE      — parametric wrapper around a 3D curve;
                           topology is unaffected.
    - B_SPLINE_CURVE_WITH_KNOTS (degree 1, two control points) —
                           treated as a straight-line segment.  This is
                           valid for faces that have been planarised
                           before export (tangent directions coincide
                           with the chord between the two VERTEX_POINTs).
  Any other geometry type is tolerated silently; its edge contributes
  only the two VERTEX_POINT endpoints to the B-rep topology.

This is an internal collaborator of `StepReader`.

Port of `vsdk.toolkit.io.geometry.stepCad.reader._StepSolidBuilder`.
*/
export class _StepSolidBuilder {
    private readonly entities: IntegerKeyHashMap<_StepEntity>;

    /**
    Scale factor applied to every vertex coordinate to convert the file's
    length unit to metres.  Detected from the SI_UNIT length entity; defaults
    to 1.0 (metres) when the unit cannot be determined.
    */
    private readonly unitToMetre: number;

    /** Start and end VERTEX_POINT of each EDGE_CURVE, in reaching order. */
    private readonly ecStartVpId = new Map<number, number>();
    private readonly ecEndVpId = new Map<number, number>();

    /// ARENA: vertex of the `verticesList` of the solid being built; released with the solid
    private readonly vertexByVpId = new Map<number, _PolyhedralBoundedSolidVertex>();

    /** Per EDGE_CURVE: its half-edge of orientation .T. and of .F. */
    /// ARENA: half-edge of the `halfEdgesList` of a loop of the solid being built; released with the solid
    private readonly forwardHalfEdge = new Map<number, _PolyhedralBoundedSolidHalfEdge>();
    /// ARENA: half-edge of the `halfEdgesList` of a loop of the solid being built; released with the solid
    private readonly reverseHalfEdge = new Map<number, _PolyhedralBoundedSolidHalfEdge>();

    /** Every half-edge, in the order they are built. */
    /// ARENA: half-edge of the `halfEdgesList` of a loop of the solid being built; released with the solid
    private readonly halfEdges: _PolyhedralBoundedSolidHalfEdge[] = [];

    private constructor(entities: IntegerKeyHashMap<_StepEntity>) {
        this.entities = entities;
        this.unitToMetre = this.detectLengthUnitScale();
    }

    /// OWN (return): new object; the caller owns it
    public static build(entities: IntegerKeyHashMap<_StepEntity>): PolyhedralBoundedSolid {
        return new _StepSolidBuilder(entities).buildInternal();
    }

    //=================================================================

    /// OWN (return): new solid; the caller owns it
    private buildInternal(): PolyhedralBoundedSolid {
        /// BORROW: result of `_StepSolidBuilder.require`; valid in this function
        const shellRef: _StepEntity = this.require(this.findClosedShellId(), "CLOSED_SHELL");
        const faces: _StepEntity[] = this.referenced(shellRef.getParams()[1]!, "ADVANCED_FACE");

        this.collectEdgeCurveEndpoints(faces);

        /// OWN: returned to the caller
        const solid = new PolyhedralBoundedSolid();

        this.pass1CreateVertices(solid);
        this.pass2CreateFacesAndHalfEdges(solid, faces);
        this.pass3WireEdges(solid);
        this.pass4SetEmanatingHalfEdges();

        solid.setMaxVertexId(this.vertexByVpId.size);
        solid.setMaxFaceId(faces.length);
        return solid;
    }

    //=================================================================
    //= TRAVERSAL =====================================================

    private findClosedShellId(): number {
        /// BORROW: element of `entities.values()`; valid in this function
        for (const eRef of this.entities.values()) {
            if ("MANIFOLD_SOLID_BREP" === eRef.getName()) {
                return _StepTokenizer.parseRef(eRef.getParams()[1]!);
            }
        }
        throw new IllegalStateException("STEP file contains no MANIFOLD_SOLID_BREP entity.");
    }

    /** The entities of an aggregate of references, of the expected type. */
    private referenced(aggregate: string, expectedName: string): _StepEntity[] {
        return _StepTokenizer
            .parseAggregate(aggregate)
            .map((token: string) => this.require(_StepTokenizer.parseRef(token), expectedName));
    }

    /**
    The EDGE_LOOPs of the FACE_OUTER_BOUNDs and FACE_BOUNDs of the face;
    bounds that are not in the file are skipped.
    */
    /// BORROW: `faceRef`: valid during the call
    private loopsOf(faceRef: _StepEntity): _StepEntity[] {
        const loops: _StepEntity[] = [];
        for (const boundToken of _StepTokenizer.parseAggregate(faceRef.getParams()[1]!)) {
            /// BORROW: element of `entities`; valid in this function
            const boundRef: _StepEntity | undefined = this.entities.get(_StepTokenizer.parseRef(boundToken));
            if (boundRef !== undefined) {
                loops.push(this.require(_StepTokenizer.parseRef(boundRef.getParams()[1]!), "EDGE_LOOP"));
            }
        }
        return loops;
    }

    /// BORROW: `loopRef`: valid during the call
    private orientedEdgesOf(loopRef: _StepEntity): _StepEntity[] {
        return this.referenced(loopRef.getParams()[1]!, "ORIENTED_EDGE");
    }

    /// BORROW: `orientedEdgeRef`: valid during the call
    private static edgeCurveId(orientedEdgeRef: _StepEntity): number {
        return _StepTokenizer.parseRef(orientedEdgeRef.getParams()[3]!);
    }

    /**
    Collects the start and end VERTEX_POINT of every EDGE_CURVE of the faces,
    so that Pass 2 can resolve vertex references without re-traversal.
    Vertex positions come only from EDGE_CURVE params[1] and params[2]; the
    geometry entity in params[3] does not affect the topology.
    */
    private collectEdgeCurveEndpoints(faces: _StepEntity[]): void {
        /// BORROW: element of `faces`; valid in this function
        for (const faceRef of faces) {
            /// BORROW: element of `loopsOf(faceRef)`; valid in this function
            for (const loopRef of this.loopsOf(faceRef)) {
                /// BORROW: element of `orientedEdgesOf(loopRef)`; valid in this function
                for (const orientedEdgeRef of this.orientedEdgesOf(loopRef)) {
                    const ecId: number = _StepSolidBuilder.edgeCurveId(orientedEdgeRef);
                    if (this.ecStartVpId.has(ecId)) {
                        continue;
                    }
                    /// BORROW: result of `_StepSolidBuilder.require`; valid in this function
                    const ecRef: _StepEntity = this.require(ecId, "EDGE_CURVE");
                    this.ecStartVpId.set(ecId, _StepTokenizer.parseRef(ecRef.getParams()[1]!));
                    this.ecEndVpId.set(ecId, _StepTokenizer.parseRef(ecRef.getParams()[2]!));
                }
            }
        }
    }

    //=================================================================
    //= PASS 1: VERTICES ==============================================

    /// BORROW: `solidRef`: valid during the call
    private pass1CreateVertices(solidRef: PolyhedralBoundedSolid): void {
        const vpIds = new Set<number>(this.ecStartVpId.values());
        for (const vpId of this.ecEndVpId.values()) {
            vpIds.add(vpId);
        }

        let pbsId = 1;
        for (const vpId of vpIds) {
            this.vertexByVpId.set(
                vpId,
                new _PolyhedralBoundedSolidVertex(solidRef, this.resolveVertexPosition(vpId), pbsId),
            );
            pbsId++;
        }
    }

    private resolveVertexPosition(vpId: number): Vector3Dd {
        /// BORROW: result of `_StepSolidBuilder.require`; valid in this function
        const vpRef: _StepEntity = this.require(vpId, "VERTEX_POINT");
        const cpId: number = _StepTokenizer.parseRef(vpRef.getParams()[1]!);
        /// BORROW: result of `_StepSolidBuilder.require`; valid in this function
        const cpRef: _StepEntity = this.require(cpId, "CARTESIAN_POINT");
        const coords: string[] = _StepTokenizer.parseAggregate(cpRef.getParams()[1]!);
        const x: number = _StepTokenizer.parseDouble(coords[0]!) * this.unitToMetre;
        const y: number = _StepTokenizer.parseDouble(coords[1]!) * this.unitToMetre;
        const z: number = _StepTokenizer.parseDouble(coords[2]!) * this.unitToMetre;
        return new Vector3Dd(x, y, z);
    }

    /**
    Scans the entity map for a compound entity that declares both
    LENGTH_UNIT and SI_UNIT, and returns the scale factor of its SI prefix
    to convert to metres: 1.0 (metres) when there is no such entity or the
    prefix is `$` or unrecognised.
    */
    private detectLengthUnitScale(): number {
        /// BORROW: element of `entities.values()`; valid in this function
        for (const eRef of this.entities.values()) {
            if (_StepEntity.COMPLEX_NAME !== eRef.getName()) {
                continue;
            }
            const body: string = eRef.getParams()[0]!;
            const siPos: number = body.indexOf("SI_UNIT(");
            if (!body.includes("LENGTH_UNIT") || siPos < 0) {
                continue;
            }
            // SI_UNIT(prefix,name), where prefix is $ or an enum like .MILLI.
            const open: number = siPos + "SI_UNIT(".length;
            const close: number = body.indexOf(")", open);
            if (close < 0) {
                continue;
            }
            const siParams: string = body.substring(open, close);
            const comma: number = siParams.indexOf(",");
            const prefix: string = comma >= 0 ? siParams.substring(0, comma) : siParams;
            return _StepSolidBuilder.siPrefixToScale(prefix.trim());
        }
        return 1.0;
    }

    private static siPrefixToScale(prefix: string): number {
        switch (prefix) {
            case ".ATTO.":
                return 1e-18;
            case ".FEMTO.":
                return 1e-15;
            case ".PICO.":
                return 1e-12;
            case ".NANO.":
                return 1e-9;
            case ".MICRO.":
                return 1e-6;
            case ".MILLI.":
                return 1e-3;
            case ".CENTI.":
                return 1e-2;
            case ".DECI.":
                return 1e-1;
            case ".DECA.":
                return 1e1;
            case ".HECTO.":
                return 1e2;
            case ".KILO.":
                return 1e3;
            case ".MEGA.":
                return 1e6;
            case ".GIGA.":
                return 1e9;
            case ".TERA.":
                return 1e12;
            default:
                return 1.0; // $ or unrecognised = metres
        }
    }

    //=================================================================
    //= PASS 2: FACES, LOOPS, HALF-EDGES ==============================

    /// BORROW: `solidRef`: solid being built, owned by `buildInternal`; the new faces point to it
    private pass2CreateFacesAndHalfEdges(solidRef: PolyhedralBoundedSolid, faces: _StepEntity[]): void {
        let faceSeqId = 1;
        /// BORROW: element of `faces`; valid in this function
        for (const faceEntityRef of faces) {
            /// OWN: released at the end of this function
            const face = new _PolyhedralBoundedSolidFace(solidRef, faceSeqId);
            faceSeqId++;
            const faceSameSense: boolean = _StepSolidBuilder.parseFaceSameSense(faceEntityRef);
            /// BORROW: element of `loopsOf(faceEntityRef)`; valid in this function
            for (const loopRef of this.loopsOf(faceEntityRef)) {
                this.buildLoop(face, loopRef, faceSameSense);
            }
        }
    }

    /**
    Reads ADVANCED_FACE param[3] (same_sense flag).
    Returns true when the face normal agrees with the underlying surface
    normal (.T.), false when it is reversed (.F.).  Any parse failure
    defaults to true (no flip).
    */
    /// BORROW: `faceEntityRef`: valid during the call
    private static parseFaceSameSense(faceEntityRef: _StepEntity): boolean {
        if (faceEntityRef.getParams().length < 4) {
            return true;
        }
        return ".F." !== faceEntityRef.getParams()[3]!.trim();
    }

    /// ARENA: `faceRef`: face of the `polygonsList` of the solid being built; released with the solid
    /// BORROW: `loopEntityRef`: valid during the call
    private buildLoop(faceRef: _PolyhedralBoundedSolidFace, loopEntityRef: _StepEntity, faceSameSense: boolean): void {
        /// OWN: released at the end of this function
        const loop = new _PolyhedralBoundedSolidLoop(faceRef);

        /// BORROW: element of `orientedEdgesOf(loopEntityRef)`; valid in this function
        for (const oeRef of this.orientedEdgesOf(loopEntityRef)) {
            const ecId: number = _StepSolidBuilder.edgeCurveId(oeRef);
            // When same_sense = .F. the face normal is flipped, which means
            // the loop traversal direction is also reversed.  XOR-flipping
            // isForward restores the canonical half-edge direction so that
            // pass3 always sees exactly one .T. (rightHalf) and one .F.
            // (leftHalf) per EDGE_CURVE.
            const isForward: boolean = (".T." === oeRef.getParams()[4]!.trim()) === faceSameSense;

            const vpId: number = isForward ? this.ecStartVpId.get(ecId)! : this.ecEndVpId.get(ecId)!;
            /// BORROW: element of `vertexByVpId`; valid in this function
            const vRef: _PolyhedralBoundedSolidVertex = this.vertexByVpId.get(vpId)!;

            /// OWN: handed to list `(isForward ? forwardHalfEdge : reverseHalfEdge)`, handed to list `halfEdges`
            const he = new _PolyhedralBoundedSolidHalfEdge(vRef, loop, faceRef.getParentSolid());
            loop.getHalfEdgesList().add(he);
            (isForward ? this.forwardHalfEdge : this.reverseHalfEdge).set(ecId, he);
            this.halfEdges.push(he);
        }

        if (loop.getHalfEdgesList().size() === 0) {
            return;
        }

        // When same_sense = .F., the STEP loop is wound in the opposite
        // direction (CW from outside).  The isForward flip above corrects
        // the rightHalf/leftHalf assignment for pass3, but the list order
        // still reflects the CW traversal.  Reversing the list here restores
        // CCW winding for rendering without affecting the per-edge
        // orientations already recorded.
        if (!faceSameSense) {
            loop.getHalfEdgesList().reverse();
        }

        loop.setBoundaryStartHalfEdge(loop.getHalfEdgesList().get(0));
    }

    //=================================================================
    //= PASS 3: EDGE WIRING ===========================================

    /// BORROW: `solidRef`: valid during the call
    private pass3WireEdges(solidRef: PolyhedralBoundedSolid): void {
        for (const ecId of this.ecStartVpId.keys()) {
            /// ARENA: element of `forwardHalfEdge`; valid in this function
            const rightRef: _PolyhedralBoundedSolidHalfEdge | undefined = this.forwardHalfEdge.get(ecId);
            /// ARENA: element of `reverseHalfEdge`; valid in this function
            const leftRef: _PolyhedralBoundedSolidHalfEdge | undefined = this.reverseHalfEdge.get(ecId);
            if (rightRef === undefined || leftRef === undefined) {
                throw new IllegalStateException(
                    "EDGE_CURVE #" +
                        ecId +
                        " is not referenced by exactly two ORIENTED_EDGEs " +
                        "with opposite orientations.",
                );
            }
            /// OWN: released at the end of this function
            const edge = new _PolyhedralBoundedSolidEdge(solidRef);
            edge.setRightHalf(rightRef);
            edge.setLeftHalf(leftRef);
            rightRef.setParentEdge(edge);
            leftRef.setParentEdge(edge);
        }
    }

    //=================================================================
    //= PASS 4: EMANATING HALF-EDGE ===================================

    private pass4SetEmanatingHalfEdges(): void {
        /// BORROW: element of `halfEdges`; valid in this function
        for (const heRef of this.halfEdges) {
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
            const vRef: _PolyhedralBoundedSolidVertex = heRef.getStartingVertex();
            if (vRef.getEmanatingHalfEdge() === null) {
                vRef.setEmanatingHalfEdge(heRef);
            }
        }
    }

    //=================================================================
    //= UTILITIES =====================================================

    /// BORROW (return): entity owned by the entity map given to this builder
    private require(id: number, expectedName: string): _StepEntity {
        /// BORROW: element of `entities`; valid in this function
        const eRef: _StepEntity | undefined = this.entities.get(id);
        if (eRef === undefined) {
            throw new IllegalStateException("Expected entity #" + id + " (" + expectedName + ") but it was not found.");
        }
        if (expectedName !== eRef.getName()) {
            throw new IllegalStateException(
                "Entity #" + id + " expected to be " + expectedName + " but is " + eRef.getName() + ".",
            );
        }
        return eRef;
    }
}
