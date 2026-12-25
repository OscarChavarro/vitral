//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

import type { InfinitePlane } from "../../surface/InfinitePlane.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import { PolyhedralBoundedSolidNumericPolicy, type ToleranceContext } from "./PolyhedralBoundedSolidNumericPolicy.js";

/**
Utility predicates for Boolean topology support on polyhedral bounded solids.
*/
export class _PolyhedralBoundedSolidBooleanTopologyPredicates {
    private constructor() {}

    /// BORROW: `aRef`, `bRef`: valid during the call
    public static planesCoincidentIgnoringOrientation(
        aRef: InfinitePlane | null,
        bRef: InfinitePlane | null,
        tolerance: number,
    ): boolean {
        let a1: number;
        let b1: number;
        let c1: number;
        let d1: number;
        let a2: number;
        let b2: number;
        let c2: number;
        let d2: number;

        if (aRef === null || bRef === null) {
            return false;
        }

        a1 = aRef.getA();
        b1 = aRef.getB();
        c1 = aRef.getC();
        d1 = aRef.getD();
        a2 = bRef.getA();
        b2 = bRef.getB();
        c2 = bRef.getC();
        d2 = bRef.getD();

        const l1 = Math.sqrt(a1 * a1 + b1 * b1 + c1 * c1);
        const l2 = Math.sqrt(a2 * a2 + b2 * b2 + c2 * c2);
        if (l1 <= tolerance || l2 <= tolerance) {
            return false;
        }

        a1 /= l1;
        b1 /= l1;
        c1 /= l1;
        d1 /= l1;
        a2 /= l2;
        b2 /= l2;
        c2 /= l2;
        d2 /= l2;

        const sameOrientation =
            Math.abs(a2 - a1) <= tolerance &&
            Math.abs(b2 - b1) <= tolerance &&
            Math.abs(c2 - c1) <= tolerance &&
            Math.abs(d2 - d1) <= tolerance;

        const oppositeOrientation =
            Math.abs(a2 + a1) <= tolerance &&
            Math.abs(b2 + b1) <= tolerance &&
            Math.abs(c2 + c1) <= tolerance &&
            Math.abs(d2 + d1) <= tolerance;

        return sameOrientation || oppositeOrientation;
    }

    /// BORROW: `startARef`, `startBRef`: valid during the call
    public static loopsCoincidentFrom(
        startARef: _PolyhedralBoundedSolidHalfEdge,
        startBRef: _PolyhedralBoundedSolidHalfEdge,
        reverse: boolean,
        numericContext: ToleranceContext,
    ): boolean {
        /// BORROW: parameter `startARef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heARef: _PolyhedralBoundedSolidHalfEdge;
        /// BORROW: parameter `startBRef`, result of `_PolyhedralBoundedSolidHalfEdge.previous`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heBRef: _PolyhedralBoundedSolidHalfEdge;

        heARef = startARef;
        heBRef = startBRef;
        do {
            if (
                !PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                    heARef.getStartingVertex().getPosition(),
                    heBRef.getStartingVertex().getPosition(),
                    numericContext,
                )
            ) {
                return false;
            }
            heARef = heARef.next()!;
            heBRef = reverse ? heBRef.previous()! : heBRef.next()!;
        } while (heARef !== startARef);

        return true;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    public static loopsCoincident(
        aRef: _PolyhedralBoundedSolidLoop | null,
        bRef: _PolyhedralBoundedSolidLoop | null,
        numericContext: ToleranceContext,
    ): boolean {
        let i: number;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
        /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let scanBRef: _PolyhedralBoundedSolidHalfEdge;

        if (
            aRef === null ||
            bRef === null ||
            aRef.getBoundaryStartHalfEdge() === null ||
            bRef.getBoundaryStartHalfEdge() === null
        ) {
            return false;
        }
        if (aRef.getHalfEdgesList().size() !== bRef.getHalfEdgesList().size()) {
            return false;
        }

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        const startARef = aRef.getBoundaryStartHalfEdge()!;
        scanBRef = bRef.getBoundaryStartHalfEdge()!;
        for (i = 0; i < bRef.getHalfEdgesList().size(); i++) {
            if (
                PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                    startARef.getStartingVertex().getPosition(),
                    scanBRef.getStartingVertex().getPosition(),
                    numericContext,
                )
            ) {
                if (
                    _PolyhedralBoundedSolidBooleanTopologyPredicates.loopsCoincidentFrom(
                        startARef,
                        scanBRef,
                        false,
                        numericContext,
                    ) ||
                    _PolyhedralBoundedSolidBooleanTopologyPredicates.loopsCoincidentFrom(
                        startARef,
                        scanBRef,
                        true,
                        numericContext,
                    )
                ) {
                    return true;
                }
            }
            scanBRef = scanBRef.next()!;
        }

        return false;
    }
}
