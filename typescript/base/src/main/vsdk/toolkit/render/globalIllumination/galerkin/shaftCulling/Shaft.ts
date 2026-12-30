import { Ray } from "../../../../environment/geometry/element/Ray.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "../../../../environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import type { GalerkinFaceTable } from "../hierarchicalModel/GalerkinFaceTable.js";
import type { GalerkinGeometryTable } from "../hierarchicalModel/GalerkinGeometryTable.js";
import type { GalerkinCandidateList } from "./GalerkinCandidateList.js";
import { GalerkinOccluderTest } from "./GalerkinOccluderTest.js";
import { GalerkinRayExclusions } from "./GalerkinRayExclusions.js";
import { ShaftCullStrategy } from "./ShaftCullStrategy.js";
import { ShaftPlane } from "./ShaftPlane.js";
import { ShaftPlanePosition } from "./ShaftPlanePosition.js";
import type { ShaftPolygon } from "./ShaftPolygon.js";

/**
Shaft culling reads the faces of the GalerkinFaceTable and the nodes of the
GalerkinGeometryTable, and writes the occluder candidates that it keeps to a
GalerkinCandidateList: nodes kept whole, and face sets with the faces of the
primitive nodes it opens that lie in the shaft. A Shaft is mutable, owned by
one culling pass.
*/
export class Shaft {
    private static readonly NO_EXCLUSIONS = new GalerkinRayExclusions();

    /// BORROW: `ownFlagRef`, `otherFlagRef`: valid during the call
    private static lowerBoundContribution(
        own: number,
        other: number,
        epsilon: number,
        ownFlagRef: boolean[],
        otherFlagRef: boolean[],
        index: number,
    ): void {
        if (own < other) {
            ownFlagRef[index] = true;
        } else {
            const difference = own - other;
            if (!(difference > -epsilon && difference < epsilon)) {
                otherFlagRef[index] = true;
            }
        }
    }

    /// BORROW: `ownFlagRef`, `otherFlagRef`: valid during the call
    private static upperBoundContribution(
        own: number,
        other: number,
        epsilon: number,
        ownFlagRef: boolean[],
        otherFlagRef: boolean[],
        index: number,
    ): void {
        if (own > other) {
            ownFlagRef[index] = true;
        } else {
            const difference = own - other;
            if (!(difference > -epsilon && difference < epsilon)) {
                otherFlagRef[index] = true;
            }
        }
    }

    /**
    Returns one of the six bounds of a box: bounds 0, 1 and 2 are the x, y and z
    components of its minimum corner, bounds 3, 4 and 5 those of its maximum corner
    */
    private static boundValue(box: AxisAlignedBoundingBox, bound: number): number {
        return bound < Shaft.NUMBER_OF_AXES
            ? box.getMin().component(bound)
            : box.getMax().component(bound - Shaft.NUMBER_OF_AXES);
    }

    /**
    Evaluates n . c + d for the corner c of the box nearest to the negative side of
    the plane: on each axis, the minimum bound where the normal is positive and the
    maximum bound elsewhere
    */
    private static nearestCornerValue(plane: ShaftPlane, box: AxisAlignedBoundingBox): number {
        const min = box.getMin();
        const max = box.getMax();
        return (
            plane.getNormal()[0]! * (plane.getNormal()[0]! > 0.0 ? min.x() : max.x()) +
            plane.getNormal()[1]! * (plane.getNormal()[1]! > 0.0 ? min.y() : max.y()) +
            plane.getNormal()[2]! * (plane.getNormal()[2]! > 0.0 ? min.z() : max.z()) +
            plane.getConstantCoefficient()
        );
    }

    /**
    Evaluates n . c + d for the corner c of the box farthest from the negative side
    of the plane, the one opposite to the nearest corner
    */
    private static farthestCornerValue(plane: ShaftPlane, box: AxisAlignedBoundingBox): number {
        const min = box.getMin();
        const max = box.getMax();
        return (
            plane.getNormal()[0]! * (plane.getNormal()[0]! > 0.0 ? max.x() : min.x()) +
            plane.getNormal()[1]! * (plane.getNormal()[1]! > 0.0 ? max.y() : min.y()) +
            plane.getNormal()[2]! * (plane.getNormal()[2]! > 0.0 ? max.z() : min.z()) +
            plane.getConstantCoefficient()
        );
    }

    /**
    For each of the six bounds of the boxes (indexed as in boundValue), flags in
    hasMinMax1 when box1 extends further than box2, and in hasMinMax2 when box2
    extends further by more than epsilon. These flags mark the culled edges of the
    extent box [HAIN1991]. C++ passes each flag by pointer; here the flag arrays
    and the index
    */
    /// BORROW: `hasMinMax1Ref`, `hasMinMax2Ref`: valid during the call
    private static computeContributionFlags(
        box1: AxisAlignedBoundingBox,
        box2: AxisAlignedBoundingBox,
        hasMinMax1Ref: boolean[],
        hasMinMax2Ref: boolean[],
        epsilon: number,
    ): void {
        const min1 = box1.getMin();
        const min2 = box2.getMin();
        const max1 = box1.getMax();
        const max2 = box2.getMax();
        for (let axis = 0; axis < Shaft.NUMBER_OF_AXES; axis++) {
            const upper = axis + Shaft.NUMBER_OF_AXES;
            Shaft.lowerBoundContribution(
                min1.component(axis),
                min2.component(axis),
                epsilon,
                hasMinMax1Ref,
                hasMinMax2Ref,
                axis,
            );
            Shaft.upperBoundContribution(
                max1.component(axis),
                max2.component(axis),
                epsilon,
                hasMinMax1Ref,
                hasMinMax2Ref,
                upper,
            );
        }
    }

    /// BORROW: table of the state; must outlive this shaft
    private readonly facesRef: GalerkinFaceTable; // Not owned; geometry and bounds of the culled faces
    /// BORROW: table of the state; must outlive this shaft
    private readonly geometriesRef: GalerkinGeometryTable; // Not owned; the nodes culled

    private static readonly MAX_SKIP_ELEMENTS = 2;
    // A face is a triangle or a quadrilateral
    private static readonly MAXIMUM_FACE_VERTICES = 4;
    private static readonly SHAFT_MAX_PLANES = 16;
    private static readonly NUMBER_OF_AXES = 3;
    private static readonly MIN_MAX_DIMENSIONS = 2 * Shaft.NUMBER_OF_AXES; // Bounds of a box: minimum then maximum corner
    private static readonly NONE = -1;

    /// BORROW: box of the caller of `constructFromBoundingBoxes`; must live during the culling; null for polygons
    private referenceItem1Ref: AxisAlignedBoundingBox | null;
    /// BORROW: box of the caller of `constructFromBoundingBoxes`; must live during the culling; null for polygons
    private referenceItem2Ref: AxisAlignedBoundingBox | null;
    private extentBoundingBox: AxisAlignedBoundingBox;
    private readonly planeSet: ShaftPlane[];
    private numberOfPlanesInSet: number;

    private readonly facesToOmit: number[]; // Faces to be ignored during shaft culling, maximum 2
    private numberOfFacesToOmit: number;
    private readonly nodesToAvoidOpening: number[]; // Nodes not to be opened during shaft culling, maximum 2
    private numberOfNodesToAvoidOpen: number;

    private center1: Vector3Dd;
    private center2: Vector3Dd;
    private cut: boolean;

    /// BORROW: `inFacesRef`: kept in attribute `facesRef`
    /// BORROW: `inGeometriesRef`: kept in attribute `geometriesRef`
    public constructor(inFacesRef: GalerkinFaceTable, inGeometriesRef: GalerkinGeometryTable) {
        this.facesRef = inFacesRef;
        this.geometriesRef = inGeometriesRef;
        this.referenceItem1Ref = null;
        this.referenceItem2Ref = null;
        this.extentBoundingBox = AxisAlignedBoundingBox.empty();
        this.planeSet = new Array<ShaftPlane>(Shaft.SHAFT_MAX_PLANES);
        for (let i = 0; i < this.planeSet.length; i++) {
            this.planeSet[i] = new ShaftPlane();
        }
        this.numberOfPlanesInSet = 0;
        this.facesToOmit = new Array<number>(Shaft.MAX_SKIP_ELEMENTS).fill(0);
        this.nodesToAvoidOpening = new Array<number>(Shaft.MAX_SKIP_ELEMENTS).fill(0);
        this.numberOfFacesToOmit = 0;
        this.numberOfNodesToAvoidOpen = 0;
        this.center1 = new Vector3Dd();
        this.center2 = new Vector3Dd();
        this.cut = false;
    }

    private static fma(a: number, b: number, c: number): number {
        return a * b + c;
    }

    public isCut(): boolean {
        return this.cut;
    }

    /**
    Marks a face as to be omitted during shaft culling (the source or receiver of
    the interaction): cullFace will not add it to the culled faces, even if
    it overlaps or is inside the shaft
    */
    public setShaftOmit(face: number): void {
        this.facesToOmit[this.numberOfFacesToOmit++] = face;
    }

    /** Marks a node as one not to be opened during shaft culling */
    public setShaftDontOpen(node: number): void {
        this.nodesToAvoidOpening[this.numberOfNodesToAvoidOpen++] = node;
    }

    /// BORROW: `boundingBox1Ref`: kept in attribute `referenceItem1Ref`
    /// BORROW: `boundingBox2Ref`: kept in attribute `referenceItem2Ref`
    public constructFromBoundingBoxes(
        boundingBox1Ref: AxisAlignedBoundingBox | null,
        boundingBox2Ref: AxisAlignedBoundingBox | null,
        epsilon: number,
    ): void {
        this.numberOfFacesToOmit = 0;
        this.numberOfNodesToAvoidOpen = 0;
        this.cut = false;

        this.referenceItem1Ref = boundingBox1Ref;
        this.referenceItem2Ref = boundingBox2Ref;
        if (this.referenceItem1Ref === null || this.referenceItem2Ref === null) {
            this.numberOfPlanesInSet = 0;
            return;
        }

        this.center1 = this.referenceItem1Ref.centroid();
        this.center2 = this.referenceItem2Ref.centroid();

        const hasMinMax1 = new Array<boolean>(Shaft.MIN_MAX_DIMENSIONS).fill(false);
        const hasMinMax2 = new Array<boolean>(Shaft.MIN_MAX_DIMENSIONS).fill(false);

        this.extentBoundingBox = this.referenceItem1Ref.enclosing(this.referenceItem2Ref);
        Shaft.computeContributionFlags(this.referenceItem1Ref, this.referenceItem2Ref, hasMinMax1, hasMinMax2, epsilon);

        let localPlaneIndex = 0;
        for (let i = 0; i < Shaft.MIN_MAX_DIMENSIONS; i++) {
            if (!hasMinMax1[i]) {
                continue;
            }

            for (let j = 0; j < Shaft.MIN_MAX_DIMENSIONS; j++) {
                const a = i % Shaft.NUMBER_OF_AXES; // Directions
                const b = j % Shaft.NUMBER_OF_AXES;

                if (!hasMinMax2[j] || a === b) {
                    continue;
                }

                const u1 = Shaft.boundValue(this.referenceItem1Ref, i);
                const v1 = Shaft.boundValue(this.referenceItem1Ref, j);
                const u2 = Shaft.boundValue(this.referenceItem2Ref, i);
                const v2 = Shaft.boundValue(this.referenceItem2Ref, j);

                let du: number;
                let dv: number;

                if (i < Shaft.NUMBER_OF_AXES === j < Shaft.NUMBER_OF_AXES) {
                    // Both bounds on the minimum corner, or both on the maximum one
                    du = v2 - v1;
                    dv = u1 - u2;
                } else {
                    du = v1 - v2;
                    dv = u2 - u1;
                }

                const localPlane = this.planeSet[localPlaneIndex]!;
                localPlane.getNormal()[a] = du;
                localPlane.getNormal()[b] = dv;
                localPlane.getNormal()[3 - a - b] = 0.0;
                const dExpr = -(du * u1 + dv * v1);
                let dResolved = dExpr;
                if (Math.abs(dResolved) <= 1.0e-10) {
                    const dFma = -Shaft.fma(dv, v1, du * u1);
                    if (dFma !== 0.0 && Math.abs(dFma) <= 1.0e-5) {
                        dResolved = dFma;
                    }
                }
                localPlane.setConstantCoefficient(dResolved);

                localPlaneIndex++;
            }
        }
        this.numberOfPlanesInSet = localPlaneIndex;
    }

    /// BORROW: `polygonRef`: valid during the call
    private static testPolygonWithRespectToPlane(
        polygonRef: ShaftPolygon,
        normal: Vector3Dd,
        d: number,
        epsilon: number,
    ): ShaftPlanePosition {
        let out = false;
        let inside = false;

        for (let i = 0; i < polygonRef.getNumberOfVertices(); i++) {
            const vtx = polygonRef.getVertex(i);
            const e = normal.dotProduct(vtx) + d;
            const tolerance = Math.abs(d) * epsilon + epsilon * vtx.manhattanLength();
            out = out || e > tolerance;
            inside = inside || e < -tolerance;
            if (out && inside) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        if (out) {
            return ShaftPlanePosition.OUTSIDE;
        }
        return inside ? ShaftPlanePosition.INSIDE : ShaftPlanePosition.COPLANAR;
    }

    /// BORROW: `polygonRef`: valid during the call
    private static verifyPolygonWithRespectToPlane(
        polygonRef: ShaftPolygon,
        normal: Vector3Dd,
        d: number,
        side: ShaftPlanePosition,
        epsilon: number,
    ): boolean {
        let out = false;
        let inside = false;

        for (let i = 0; i < polygonRef.getNumberOfVertices(); i++) {
            const vtx = polygonRef.getVertex(i);
            const e = normal.dotProduct(vtx) + d;
            const tolerance = Math.abs(d) * epsilon + epsilon * vtx.manhattanLength();
            out = out || e > tolerance;
            if (out && side === ShaftPlanePosition.INSIDE) {
                return false;
            }
            inside = inside || e < -tolerance;
            if (inside && side === ShaftPlanePosition.OUTSIDE) {
                return false;
            }
        }

        if (inside) {
            if (side === ShaftPlanePosition.INSIDE) {
                return true;
            }
        } else if (out) {
            if (side === ShaftPlanePosition.OUTSIDE) {
                return true;
            }
        }
        return false;
    }

    private static testPointWithRespectToPlane(
        p: Vector3Dd,
        normal: Vector3Dd,
        d: number,
        epsilon: number,
    ): ShaftPlanePosition {
        const tolerance = Math.abs(d * epsilon) + epsilon * p.manhattanLength();
        const e = normal.dotProduct(p) + d;
        if (e < -tolerance) {
            return ShaftPlanePosition.INSIDE;
        }
        if (e > +tolerance) {
            return ShaftPlanePosition.OUTSIDE;
        }
        return ShaftPlanePosition.COPLANAR;
    }

    /// BORROW: `plane1Ref`, `plane2Ref`: valid during the call
    private static compareShaftPlanes(plane1Ref: ShaftPlane, plane2Ref: ShaftPlane, epsilon: number): number {
        if ((plane1Ref.getNormal()[0] ?? 0.0) < (plane2Ref.getNormal()[0] ?? 0.0) - epsilon) {
            return -1;
        } else if ((plane1Ref.getNormal()[0] ?? 0.0) > (plane2Ref.getNormal()[0] ?? 0.0) + epsilon) {
            return +1;
        }

        if ((plane1Ref.getNormal()[1] ?? 0.0) < (plane2Ref.getNormal()[1] ?? 0.0) - epsilon) {
            return -1;
        } else if ((plane1Ref.getNormal()[1] ?? 0.0) > (plane2Ref.getNormal()[1] ?? 0.0) + epsilon) {
            return +1;
        }

        if ((plane1Ref.getNormal()[2] ?? 0.0) < (plane2Ref.getNormal()[2] ?? 0.0) - epsilon) {
            return -1;
        } else if ((plane1Ref.getNormal()[2] ?? 0.0) > (plane2Ref.getNormal()[2] ?? 0.0) + epsilon) {
            return +1;
        }

        const tolerance = Math.abs(
            Math.max(plane1Ref.getConstantCoefficient(), plane2Ref.getConstantCoefficient()) * epsilon,
        );
        if (plane1Ref.getConstantCoefficient() < plane2Ref.getConstantCoefficient() - tolerance) {
            return -1;
        } else if (plane1Ref.getConstantCoefficient() > plane2Ref.getConstantCoefficient() + tolerance) {
            return +1;
        }
        return 0;
    }

    /// BORROW: `parameterPlaneRef`: valid during the call
    private uniqueShaftPlane(parameterPlaneRef: ShaftPlane, epsilon: number): boolean {
        for (let i = 0; this.planeSet[i] !== parameterPlaneRef; i++) {
            if (Shaft.compareShaftPlanes(this.planeSet[i]!, parameterPlaneRef, epsilon) === 0) {
                return false;
            }
        }
        return true;
    }

    /// BORROW: `planeRef`: valid during the call
    private static fillInPlane(planeRef: ShaftPlane, nx: number, ny: number, nz: number, d: number): void {
        planeRef.getNormal()[0] = nx;
        planeRef.getNormal()[1] = ny;
        planeRef.getNormal()[2] = nz;
        planeRef.setConstantCoefficient(d);
    }

    /// BORROW: `polygon1Ref`, `polygon2Ref`: valid during the call
    private constructPolygonToPolygonPlanes(
        polygon1Ref: ShaftPolygon,
        polygon2Ref: ShaftPolygon,
        epsilon: number,
    ): void {
        let normal = new Vector3Dd();
        let localPlaneIndex = this.numberOfPlanesInSet;
        let maxPlanesPerEdge: number;

        normal = polygon1Ref.getNormal();
        switch (Shaft.testPolygonWithRespectToPlane(polygon2Ref, normal, polygon1Ref.getPlaneConstant(), epsilon)) {
            case ShaftPlanePosition.INSIDE:
                Shaft.fillInPlane(
                    this.planeSet[localPlaneIndex]!,
                    polygon1Ref.getNormal().x(),
                    polygon1Ref.getNormal().y(),
                    polygon1Ref.getNormal().z(),
                    polygon1Ref.getPlaneConstant(),
                );
                if (this.uniqueShaftPlane(this.planeSet[localPlaneIndex]!, epsilon)) {
                    localPlaneIndex++;
                }
                maxPlanesPerEdge = 1;
                break;
            case ShaftPlanePosition.OUTSIDE:
                Shaft.fillInPlane(
                    this.planeSet[localPlaneIndex]!,
                    -polygon1Ref.getNormal().x(),
                    -polygon1Ref.getNormal().y(),
                    -polygon1Ref.getNormal().z(),
                    -polygon1Ref.getPlaneConstant(),
                );
                if (this.uniqueShaftPlane(this.planeSet[localPlaneIndex]!, epsilon)) {
                    localPlaneIndex++;
                }
                maxPlanesPerEdge = 1;
                break;
            case ShaftPlanePosition.OVERLAP:
                maxPlanesPerEdge = 2;
                break;
            default:
                return;
        }

        for (let i = 0; i < polygon1Ref.getNumberOfVertices(); i++) {
            const current = polygon1Ref.getVertex(i);
            const next = polygon1Ref.getVertex((i + 1) % polygon1Ref.getNumberOfVertices());
            let planesFoundForEdge = 0;

            for (let j = 0; j < polygon2Ref.getNumberOfVertices() && planesFoundForEdge < maxPlanesPerEdge; j++) {
                const other = polygon2Ref.getVertex(j);

                normal = other.subtract(next).crossProduct(current.subtract(next));
                const localNorm = normal.length();
                if (localNorm < epsilon) {
                    continue;
                }
                normal = normal.multiplyByInverse(localNorm, epsilon);
                const dNaive = -normal.dotProduct(current);
                const dExtended = -(normal.x() * current.x() + normal.y() * current.y() + normal.z() * current.z());
                const dFma = -Shaft.fma(normal.z(), current.z(), normal.x() * current.x() + normal.y() * current.y());
                let d = dNaive;
                if (Math.abs(d) <= 1.0e-10) {
                    if (dFma !== 0.0 && Math.abs(dFma) <= 1.0e-5) {
                        d = dFma;
                    } else if (dExtended !== 0.0 && Math.abs(dExtended) <= 1.0e-5) {
                        d = Math.abs(dExtended);
                    }
                }

                let side = Shaft.testPointWithRespectToPlane(
                    polygon1Ref.getVertex((i + 2) % polygon1Ref.getNumberOfVertices()),
                    normal,
                    d,
                    epsilon,
                );
                for (
                    let k = (i + 3) % polygon1Ref.getNumberOfVertices();
                    k !== i;
                    k = (k + 1) % polygon1Ref.getNumberOfVertices()
                ) {
                    const nSide = Shaft.testPointWithRespectToPlane(polygon1Ref.getVertex(k), normal, d, epsilon);
                    if (side === ShaftPlanePosition.COPLANAR) {
                        side = nSide;
                    } else if (nSide !== ShaftPlanePosition.COPLANAR && side !== nSide) {
                        side = ShaftPlanePosition.OVERLAP;
                    }
                }
                if (side !== ShaftPlanePosition.INSIDE && side !== ShaftPlanePosition.OUTSIDE) {
                    continue;
                }

                if (Shaft.verifyPolygonWithRespectToPlane(polygon2Ref, normal, d, side, epsilon)) {
                    if (side === ShaftPlanePosition.INSIDE) {
                        Shaft.fillInPlane(this.planeSet[localPlaneIndex]!, normal.x(), normal.y(), normal.z(), d);
                    } else {
                        Shaft.fillInPlane(this.planeSet[localPlaneIndex]!, -normal.x(), -normal.y(), -normal.z(), -d);
                    }
                    if (this.uniqueShaftPlane(this.planeSet[localPlaneIndex]!, epsilon)) {
                        localPlaneIndex++;
                    }
                    planesFoundForEdge++;
                }
            }
        }

        this.numberOfPlanesInSet = localPlaneIndex;
    }

    /// BORROW: `polygon1Ref`, `polygon2Ref`: valid during the call
    public constructFromPolygonToPolygon(polygon1Ref: ShaftPolygon, polygon2Ref: ShaftPolygon, epsilon: number): void {
        this.referenceItem1Ref = null;
        this.referenceItem2Ref = null;

        this.extentBoundingBox = polygon1Ref.getBounds();
        this.extentBoundingBox = this.extentBoundingBox.enclosing(polygon2Ref.getBounds());

        this.facesToOmit[0] = Shaft.NONE;
        this.facesToOmit[1] = Shaft.NONE;
        this.nodesToAvoidOpening[0] = Shaft.NONE;
        this.nodesToAvoidOpening[1] = Shaft.NONE;
        this.numberOfFacesToOmit = 0;
        this.numberOfNodesToAvoidOpen = 0;
        this.cut = false;

        this.center1 = polygon1Ref.getVertex(0);
        for (let i = 1; i < polygon1Ref.getNumberOfVertices(); i++) {
            this.center1 = this.center1.add(polygon1Ref.getVertex(i));
        }
        this.center1 = this.center1.multiplyByInverse(polygon1Ref.getNumberOfVertices(), epsilon);

        this.center2 = polygon2Ref.getVertex(0);
        for (let i = 1; i < polygon2Ref.getNumberOfVertices(); i++) {
            this.center2 = this.center2.add(polygon2Ref.getVertex(i));
        }
        this.center2 = this.center2.multiplyByInverse(polygon2Ref.getNumberOfVertices(), epsilon);

        this.numberOfPlanesInSet = 0;
        this.constructPolygonToPolygonPlanes(polygon1Ref, polygon2Ref, epsilon);
        this.constructPolygonToPolygonPlanes(polygon2Ref, polygon1Ref, epsilon);
    }

    /// BORROW: `planeRef`: valid during the call
    private static evaluatePlane(planeRef: ShaftPlane, x: number, y: number, z: number): number {
        return Shaft.fma(
            planeRef.getNormal()[1] ?? 0.0,
            y,
            Shaft.fma(
                planeRef.getNormal()[0] ?? 0.0,
                x,
                Shaft.fma(planeRef.getNormal()[2] ?? 0.0, z, planeRef.getConstantCoefficient()),
            ),
        );
    }

    /// BORROW: `parameterBoundingBoxRef`: valid during the call
    private boundingBoxTest(parameterBoundingBoxRef: AxisAlignedBoundingBox, epsilon: number): ShaftPlanePosition {
        // Test against extent box
        if (parameterBoundingBoxRef.isDisjointFrom(this.extentBoundingBox)) {
            return ShaftPlanePosition.OUTSIDE;
        }

        // Test against plane set: if nearest corner of the bounding box is on or
        // outside any shaft plane, the object is outside the shaft
        for (let i = 0; i < this.numberOfPlanesInSet; i++) {
            /// BORROW: element of `planeSet`; valid in this function
            const localPlaneRef = this.planeSet[i]!;
            if (
                Shaft.nearestCornerValue(localPlaneRef, parameterBoundingBoxRef) >
                -Math.abs(localPlaneRef.getConstantCoefficient() * epsilon)
            ) {
                return ShaftPlanePosition.OUTSIDE;
            }
        }

        // Test against reference volumeListsOfItems
        if (
            (this.referenceItem1Ref !== null && !parameterBoundingBoxRef.isDisjointFrom(this.referenceItem1Ref)) ||
            (this.referenceItem2Ref !== null && !parameterBoundingBoxRef.isDisjointFrom(this.referenceItem2Ref))
        ) {
            return ShaftPlanePosition.OVERLAP;
        }

        // If the bounding box survives all previous tests, it must overlap or be inside the
        // shaft. If the farthest corner of the bounding box is outside any shaft-plane, it
        // overlaps the shaft, otherwise it is inside the shaft
        for (let i = 0; i < this.numberOfPlanesInSet; i++) {
            /// BORROW: element of `planeSet`; valid in this function
            const localPlaneRef = this.planeSet[i]!;
            if (
                Shaft.farthestCornerValue(localPlaneRef, parameterBoundingBoxRef) >
                Math.abs(localPlaneRef.getConstantCoefficient() * epsilon)
            ) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        return ShaftPlanePosition.INSIDE;
    }

    // Scratch storage reused across shaftFaceTest calls (single threaded
    // rendering core, no recursion; the C++ port keeps these on the stack).
    // Every slot that is read is written first on each call.
    private static readonly shaftFaceTestScratchInAll = new Array<number>(Shaft.MAXIMUM_FACE_VERTICES).fill(0);
    private static readonly shaftFaceTestScratchTMin = new Array<number>(Shaft.MAXIMUM_FACE_VERTICES).fill(0.0);
    private static readonly shaftFaceTestScratchTMax = new Array<number>(Shaft.MAXIMUM_FACE_VERTICES).fill(0.0);
    private static readonly shaftFaceTestScratchPTol = new Array<number>(Shaft.MAXIMUM_FACE_VERTICES).fill(0.0);
    private static readonly shaftFaceTestScratchE = new Array<number>(Shaft.MAXIMUM_FACE_VERTICES).fill(0.0);
    private static readonly shaftFaceTestScratchSide = new Array<ShaftPlanePosition>(Shaft.MAXIMUM_FACE_VERTICES).fill(
        ShaftPlanePosition.COPLANAR,
    );
    private static readonly shaftFaceTestScratchDistance = [0.0];

    private shaftFaceTest(faceIndex: number, epsilon: number): ShaftPlanePosition {
        const inAll = Shaft.shaftFaceTestScratchInAll;
        const tMin = Shaft.shaftFaceTestScratchTMin;
        const tMax = Shaft.shaftFaceTestScratchTMax;
        const pTol = Shaft.shaftFaceTestScratchPTol;
        const face = this.facesRef.getFace(faceIndex);

        let someOut = false;
        for (let j = 0; j < face.getNumberOfVertices(); j++) {
            inAll[j] = 1;
            tMin[j] = 0.0;
            tMax[j] = 1.0;
            pTol[j] = epsilon * face.getPosition(j).manhattanLength();
        }

        for (let i = 0; i < this.numberOfPlanesInSet; i++) {
            const localPlane = this.planeSet[i]!;
            const e = Shaft.shaftFaceTestScratchE;
            const side = Shaft.shaftFaceTestScratchSide;
            let inside = false;
            let out = false;

            for (let j = 0; j < face.getNumberOfVertices(); j++) {
                const v = face.getPosition(j);
                e[j] = Shaft.evaluatePlane(localPlane, v.x(), v.y(), v.z());
                const tolerance = Math.abs(localPlane.getConstantCoefficient()) * epsilon + (pTol[j] ?? 0.0);
                side[j] = ShaftPlanePosition.COPLANAR;
                if ((e[j] ?? 0.0) > tolerance) {
                    side[j] = ShaftPlanePosition.OUTSIDE;
                    out = true;
                } else if ((e[j] ?? 0.0) < -tolerance) {
                    side[j] = ShaftPlanePosition.INSIDE;
                    inside = true;
                }
                if (side[j] !== ShaftPlanePosition.INSIDE) {
                    inAll[j] = 0;
                }
            }

            if (!inside) {
                return ShaftPlanePosition.OUTSIDE;
            }

            if (out) {
                someOut = true;

                for (let j = 0; j < face.getNumberOfVertices(); j++) {
                    const k = (j + 1) % face.getNumberOfVertices();
                    if ((side[j] ?? ShaftPlanePosition.COPLANAR) !== (side[k] ?? ShaftPlanePosition.COPLANAR)) {
                        if ((side[k] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.OUTSIDE) {
                            if ((side[j] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.INSIDE) {
                                if ((tMax[j] ?? 0.0) > (tMin[j] ?? 0.0)) {
                                    const t = (e[j] ?? 0.0) / ((e[j] ?? 0.0) - (e[k] ?? 0.0));
                                    if (t < (tMax[j] ?? 0.0)) {
                                        tMax[j] = t;
                                    }
                                }
                            } else {
                                tMax[j] = -epsilon;
                            }
                        } else if ((side[j] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.OUTSIDE) {
                            if ((side[k] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.INSIDE) {
                                if ((tMin[j] ?? 0.0) < (tMax[j] ?? 0.0)) {
                                    const t = (e[j] ?? 0.0) / ((e[j] ?? 0.0) - (e[k] ?? 0.0));
                                    if (t > (tMin[j] ?? 0.0)) {
                                        tMin[j] = t;
                                    }
                                }
                            } else {
                                tMin[j] = 1.0 + epsilon;
                            }
                        }
                    } else if ((side[j] ?? ShaftPlanePosition.COPLANAR) === ShaftPlanePosition.OUTSIDE) {
                        tMax[j] = -epsilon;
                    }
                }
            }
        }

        if (this.referenceItem1Ref !== null || this.referenceItem2Ref !== null) {
            return ShaftPlanePosition.OVERLAP;
        }

        if (!someOut) {
            return ShaftPlanePosition.INSIDE;
        }

        for (let j = 0; j < face.getNumberOfVertices(); j++) {
            if (inAll[j] !== 0) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        for (let j = 0; j < face.getNumberOfVertices(); j++) {
            if ((tMin[j] ?? 0.0) + epsilon < (tMax[j] ?? 0.0) - epsilon) {
                return ShaftPlanePosition.OVERLAP;
            }
        }

        const ray = Ray.fromAffine(this.center1, this.center2.subtract(this.center1));
        const dist = Shaft.shaftFaceTestScratchDistance;
        dist[0] = 1.0 - epsilon;
        if (
            GalerkinOccluderTest.faceHit(this.facesRef, faceIndex, ray, true, true, epsilon, dist, Shaft.NO_EXCLUSIONS)
        ) {
            this.cut = true;
            return ShaftPlanePosition.OVERLAP;
        }

        return ShaftPlanePosition.OUTSIDE;
    }

    /** Returns true if the face is not to be enclosed in the shaft */
    private faceIsOnOmitSet(face: number): boolean {
        for (let i = 0; i < this.numberOfFacesToOmit && i < Shaft.MAX_SKIP_ELEMENTS; i++) {
            if (this.facesToOmit[i] === face) {
                return true;
            }
        }
        return false;
    }

    /** Returns true if the node is not to be opened during shaft culling */
    private closedNode(node: number): boolean {
        for (let i = 0; i < this.numberOfNodesToAvoidOpen && i < Shaft.MAX_SKIP_ELEMENTS; i++) {
            if (this.nodesToAvoidOpening[i] === node) {
                return true;
            }
        }
        return false;
    }

    /**
    Checks whether the face is inside, outside or overlapping the shaft. An inside
    or overlapping face is appended to culledFaces
    */
    /// BORROW: `culledFacesRef`: valid during the call
    private cullFace(face: number, culledFacesRef: number[], epsilon: number): void {
        if (this.faceIsOnOmitSet(face)) {
            return;
        }

        const boundingBoxSide = this.boundingBoxTest(this.facesRef.getBounds(face), epsilon);
        // Face bounding box is inside the shaft, or overlaps with it. If it
        // overlaps, do a more expensive, but definitive, test to see whether
        // the face itself is inside, outside or overlapping the shaft
        if (
            boundingBoxSide !== ShaftPlanePosition.OUTSIDE &&
            (boundingBoxSide === ShaftPlanePosition.INSIDE ||
                this.shaftFaceTest(face, epsilon) !== ShaftPlanePosition.OUTSIDE)
        ) {
            culledFacesRef.push(face);
        }
    }

    /** Appends the culled faces, when there are some, as a face set */
    /// BORROW: `candidateListRef`: valid during the call
    private addFaceSet(culledFaces: readonly number[], candidateListRef: GalerkinCandidateList, epsilon: number): void {
        if (culledFaces.length > 0) {
            candidateListRef.addFaceSet(
                culledFaces,
                GalerkinOccluderTest.faceSetBounds(this.facesRef, culledFaces, epsilon),
            );
        }
    }

    /**
    Breaks the node into its components and does shaft culling on the components:
    the children of an aggregate, the faces of a primitive
    */
    /// BORROW: `candidateListRef`: valid during the call
    private shaftCullOpenNode(
        node: number,
        candidateListRef: GalerkinCandidateList,
        strategy: ShaftCullStrategy,
        epsilon: number,
    ): void {
        if (this.geometriesRef.isAggregate(node)) {
            for (let i = 0; i < this.geometriesRef.getNumberOfItems(node) && !this.cut; i++) {
                this.cullNode(this.geometriesRef.getItem(node, i), candidateListRef, strategy, epsilon);
            }
        } else {
            const culledFaces: number[] = [];
            for (let i = 0; i < this.geometriesRef.getNumberOfItems(node) && !this.cut; i++) {
                this.cullFace(this.geometriesRef.getItem(node, i), culledFaces, epsilon);
            }
            this.addFaceSet(culledFaces, candidateListRef, epsilon);
        }
    }

    /**
    Tests the node with respect to the shaft: if the node is inside or overlaps
    the shaft, it is kept or broken open depending on the current shaft culling
    strategy. Appends to candidateList the node, or its parts, when it overlaps
    or lies inside the shaft
    */
    /// BORROW: `candidateListRef`: valid during the call
    public cullNode(
        node: number,
        candidateListRef: GalerkinCandidateList,
        strategy: ShaftCullStrategy,
        epsilon: number,
    ): void {
        // Unbounded nodes always overlap the shaft
        const side = this.geometriesRef.isBounded(node)
            ? this.boundingBoxTest(this.geometriesRef.getBounds(node), epsilon)
            : ShaftPlanePosition.OVERLAP;
        switch (side) {
            case ShaftPlanePosition.INSIDE:
                if (strategy === ShaftCullStrategy.ALWAYS_OPEN && !this.closedNode(node)) {
                    this.shaftCullOpenNode(node, candidateListRef, strategy, epsilon);
                } else {
                    candidateListRef.addNode(node);
                }
                break;
            case ShaftPlanePosition.OVERLAP:
                if (this.closedNode(node)) {
                    candidateListRef.addNode(node);
                } else {
                    this.shaftCullOpenNode(node, candidateListRef, strategy, epsilon);
                }
                break;
            default:
                break;
        }
    }

    /**
    Tests a face set of an earlier culling with respect to the shaft, as cullNode
    a primitive node that is never closed: kept whole, or broken open into the
    faces inside or overlapping the shaft
    */
    /// BORROW: `candidateListRef`: valid during the call
    private cullFaceSet(
        world: GalerkinCandidateList,
        entry: number,
        candidateListRef: GalerkinCandidateList,
        strategy: ShaftCullStrategy,
        epsilon: number,
    ): void {
        const side = this.boundingBoxTest(world.getBounds(entry), epsilon);
        if (side === ShaftPlanePosition.INSIDE && strategy !== ShaftCullStrategy.ALWAYS_OPEN) {
            candidateListRef.addEntryOf(world, entry);
        } else if (side === ShaftPlanePosition.INSIDE || side === ShaftPlanePosition.OVERLAP) {
            const culledFaces: number[] = [];
            for (let i = 0; i < world.getNumberOfFaces(entry) && !this.cut; i++) {
                this.cullFace(world.getFace(entry, i), culledFaces, epsilon);
            }
            this.addFaceSet(culledFaces, candidateListRef, epsilon);
        }
    }

    /** Appends to candidateList the entries of world that overlap or lie inside the shaft */
    /// BORROW: `worldRef`, `candidateListRef`: valid during the call
    public doCulling(
        worldRef: GalerkinCandidateList | null,
        candidateListRef: GalerkinCandidateList,
        strategy: ShaftCullStrategy,
        epsilon: number,
    ): void {
        for (let i = 0; worldRef !== null && i < worldRef.size() && !this.cut; i++) {
            if (worldRef.isFaceSet(i)) {
                this.cullFaceSet(worldRef, i, candidateListRef, strategy, epsilon);
            } else {
                this.cullNode(worldRef.getNode(i), candidateListRef, strategy, epsilon);
            }
        }
    }
}
