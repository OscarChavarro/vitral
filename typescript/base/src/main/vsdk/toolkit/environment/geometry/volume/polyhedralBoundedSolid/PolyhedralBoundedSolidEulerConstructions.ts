import type { ArrayList } from "../../../../../../java/util/ArrayList.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { Matrix4x4d } from "../../../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "./PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidGeometricValidator } from "./PolyhedralBoundedSolidGeometricValidator.js";
import { PolyhedralBoundedSolidValidationEngine } from "./PolyhedralBoundedSolidValidationEngine.js";
import type { _PolyhedralBoundedSolidFace } from "./nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "./nodes/_PolyhedralBoundedSolidVertex.js";

/**
Constructions of [MANT1988] chapter 12 composed only of Euler operators: arcs
and circular laminas (`mvfs`, `smev`, `smef`, section 12.2) and translational
sweeps of a face (`lmev`, `lmef`, section 12.3.1). Solids that model their own
boundary representation (`Cone`, `Arrow`) build on them.
*/
export class PolyhedralBoundedSolidEulerConstructions {
    /** Java 17 `Math.toRadians(double)`: `angdeg * DEGREES_TO_RADIANS`. */
    private static readonly DEGREES_TO_RADIANS = 0.017453292519943295;

    /**
    [MANT1988] section 12.2, program 12.1: appends `n` vertices of an arc on
    plane `z = height`, centered at (`cx`, `cy`), from `phi1` to `phi2`
    (degrees, counterclockwise, 0 degrees on +X), starting at vertex
    `vertexId` of face `faceId`.
    */
    /// BORROW: `solidRef`: valid during the call
    public static addArcToExistingFace(
        solidRef: PolyhedralBoundedSolid,
        faceId: number,
        vertexId: number,
        cx: number,
        cy: number,
        radius: number,
        height: number,
        phi1: number,
        phi2: number,
        n: number,
    ): void {
        let x: number;
        let y: number;
        let angle: number;
        let prev: number;
        let i: number;
        let nextVertexId: number;

        angle = phi1 * PolyhedralBoundedSolidEulerConstructions.DEGREES_TO_RADIANS;
        const inc = ((phi2 - phi1) / n) * PolyhedralBoundedSolidEulerConstructions.DEGREES_TO_RADIANS;
        prev = vertexId;
        for (i = 0; i < n; i++) {
            angle += inc;
            // Snap trig values to 1e-10 grid so that equal angular positions on
            // two separately constructed circles always produce bit-identical
            // coordinates, preventing near-coincident vertices downstream.
            // Java `Math.round(double)` rounds half toward positive infinity,
            // as ECMAScript `Math.round`, but returns a `long`: a value that
            // rounds to zero gives +0.0, never -0.0 (see `JavaMath.round`).
            x = JavaMath.round((cx + radius * Math.cos(angle)) * 1.0e10) / 1.0e10;
            y = JavaMath.round((cy + radius * Math.sin(angle)) * 1.0e10) / 1.0e10;
            nextVertexId = solidRef.getMaxVertexId() + 1;
            PolyhedralBoundedSolidEulerOperators.smev(
                solidRef,
                faceId,
                prev,
                nextVertexId,
                new Vector3Dd(x, y, height),
            );
            prev = nextVertexId;
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /**
    [MANT1988] section 12.2, program 12.2: a planar circular lamina of `n`
    vertices as a single face (`mvfs`, arc, `smef`).
    @return a new solid, owned by the caller
    */
    /// OWN (return): new solid; the caller owns it
    public static createCircularLamina(
        cx: number,
        cy: number,
        rad: number,
        h: number,
        n: number,
    ): PolyhedralBoundedSolid {
        /// OWN: returned to the caller
        const solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(cx + rad, cy, h), 1, 1);
        PolyhedralBoundedSolidEulerConstructions.addArcToExistingFace(
            solid,
            1,
            1,
            cx,
            cy,
            rad,
            h,
            0,
            ((n - 1) * 360.0) / n,
            n - 1,
        );
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, n, 1, 2);
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false);
        return solid;
    }

    /**
    Generalized translational sweep of a face, inspired by [MANT1988] 12.3.1.

    Instead of pure translation, transform `T` can include translation,
    rotation, and scale in the face-local context.

    PRE: `faceRef` is closed and planar.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    /// BORROW: `faceRef`: valid during the call
    public static translationalSweepExtrudeFace(
        solidRef: PolyhedralBoundedSolid,
        faceRef: _PolyhedralBoundedSolidFace | null,
        transformationMatrix: Matrix4x4d,
    ): void {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let lRef: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        let firstRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let scanRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        let vRef: _PolyhedralBoundedSolidVertex;
        let newPos: Vector3Dd;
        let i: number;

        for (i = 0; i < faceRef!.getBoundariesList().size(); i++) {
            lRef = faceRef!.getBoundariesList().get(i)!;
            firstRef = lRef.getBoundaryStartHalfEdge()!;
            scanRef = firstRef.next()!;
            vRef = scanRef.getStartingVertex();
            newPos = transformationMatrix.multiply(vRef.getPosition());
            PolyhedralBoundedSolidEulerOperators.lmev(
                solidRef,
                scanRef,
                scanRef,
                solidRef.getMaxVertexId() + 1,
                newPos,
            );
            while (scanRef !== firstRef) {
                vRef = scanRef.next()!.getStartingVertex();
                newPos = transformationMatrix.multiply(vRef.getPosition());
                PolyhedralBoundedSolidEulerOperators.lmev(
                    solidRef,
                    scanRef.next(),
                    scanRef.next(),
                    solidRef.getMaxVertexId() + 1,
                    newPos,
                );
                PolyhedralBoundedSolidEulerOperators.lmef(
                    solidRef,
                    scanRef.previous(),
                    scanRef.next()!.next(),
                    solidRef.getMaxFaceId() + 1,
                );
                scanRef = scanRef.next()!.mirrorHalfEdge()!.next()!;
            }
            PolyhedralBoundedSolidEulerOperators.lmef(
                solidRef,
                scanRef.previous(),
                scanRef.next()!.next(),
                solidRef.getMaxFaceId() + 1,
            );
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /**
    Variant of `translationalSweepExtrudeFace` with an extra planar check pass.

    After sweep generation, each created side face is tested for planarity.
    If a face is non-planar, it is split once (`lmef`) to triangulate it.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place
    /// BORROW: `faceRef`: valid during the call
    public static translationalSweepExtrudeFacePlanar(
        solidRef: PolyhedralBoundedSolid,
        faceRef: _PolyhedralBoundedSolidFace | null,
        transformationMatrix: Matrix4x4d,
    ): void {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let lRef: _PolyhedralBoundedSolidLoop;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        let firstRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        let scanRef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        let vRef: _PolyhedralBoundedSolidVertex;
        let newPos: Vector3Dd;
        const newFaces: number[] = [];
        let i: number;
        let newFaceId: number;

        for (i = 0; i < faceRef!.getBoundariesList().size(); i++) {
            lRef = faceRef!.getBoundariesList().get(i)!;
            firstRef = lRef.getBoundaryStartHalfEdge()!;
            scanRef = firstRef.next()!;
            vRef = scanRef.getStartingVertex();
            newPos = transformationMatrix.multiply(vRef.getPosition());
            PolyhedralBoundedSolidEulerOperators.lmev(
                solidRef,
                scanRef,
                scanRef,
                solidRef.getMaxVertexId() + 1,
                newPos,
            );
            while (scanRef !== firstRef) {
                vRef = scanRef.next()!.getStartingVertex();
                newPos = transformationMatrix.multiply(vRef.getPosition());
                PolyhedralBoundedSolidEulerOperators.lmev(
                    solidRef,
                    scanRef.next(),
                    scanRef.next(),
                    solidRef.getMaxVertexId() + 1,
                    newPos,
                );
                newFaceId = solidRef.getMaxFaceId() + 1;
                PolyhedralBoundedSolidEulerOperators.lmef(
                    solidRef,
                    scanRef.previous(),
                    scanRef.next()!.next(),
                    newFaceId,
                );
                newFaces.push(newFaceId);
                scanRef = scanRef.next()!.mirrorHalfEdge()!.next()!;
            }
            newFaceId = solidRef.getMaxFaceId() + 1;
            PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.previous(), scanRef.next()!.next(), newFaceId);
            newFaces.push(newFaceId);
        }

        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this function
        let newFaceRef: _PolyhedralBoundedSolidFace;
        for (i = 0; i < newFaces.length; i++) {
            newFaceId = newFaces[i]!;
            newFaceRef = solidRef.findFace(newFaceId)!;
            if (!PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(newFaceRef)) {
                scanRef = newFaceRef.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!;
                newFaceId = solidRef.getMaxFaceId() + 1;
                PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.next(), scanRef.previous(), newFaceId);
            }
        }

        while (newFaces.length !== 0) {
            newFaces.splice(0, 1);
        }

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /**
    The prism of an outline: the outline, counterclockwise seen from +Z on a
    plane of constant z, is a lamina of one face (vertex 1 with `mvfs`, the
    next ones with `smev` and the face closed with `smef`, [MANT1988] 12.2),
    whose face 1 is swept up `height` units.
    */
    /// OWN (return): new solid; the caller owns it
    public static createExtrudedLamina(outline: ArrayList<Vector3Dd>, height: number): PolyhedralBoundedSolid {
        const count = outline.size();
        /// OWN: returned to the caller
        const solid = new PolyhedralBoundedSolid();

        PolyhedralBoundedSolidEulerOperators.mvfs(solid, outline.get(0), 1, 1);
        for (let i = 1; i < count; i++) {
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, i, i + 1, outline.get(i));
        }
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, count, 1, 2);
        PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
            solid,
            solid.findFace(1),
            new Matrix4x4d().translation(0.0, 0.0, height),
        );
        return solid;
    }
}
