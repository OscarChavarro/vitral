//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

/**
Utility predicates for Boolean topology support on polyhedral bounded solids.
*/
public final class _PolyhedralBoundedSolidBooleanTopologyPredicates
{
    private _PolyhedralBoundedSolidBooleanTopologyPredicates()
    {
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean planesCoincidentIgnoringOrientation(
        InfinitePlane aRef,
        InfinitePlane bRef,
        double tolerance)
    {
        double a1;
        double b1;
        double c1;
        double d1;
        double a2;
        double b2;
        double c2;
        double d2;
        double l1;
        double l2;

        if ( aRef == null || bRef == null ) {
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

        l1 = Math.sqrt(a1*a1 + b1*b1 + c1*c1);
        l2 = Math.sqrt(a2*a2 + b2*b2 + c2*c2);
        if ( l1 <= tolerance || l2 <= tolerance ) {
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

        boolean sameOrientation =
            Math.abs(a2 - a1) <= tolerance &&
            Math.abs(b2 - b1) <= tolerance &&
            Math.abs(c2 - c1) <= tolerance &&
            Math.abs(d2 - d1) <= tolerance;

        boolean oppositeOrientation =
            Math.abs(a2 + a1) <= tolerance &&
            Math.abs(b2 + b1) <= tolerance &&
            Math.abs(c2 + c1) <= tolerance &&
            Math.abs(d2 + d1) <= tolerance;

        return sameOrientation || oppositeOrientation;
    }

    /// BORROW: `startARef`, `startBRef`: valid during the call.
    public static boolean loopsCoincidentFrom(
        _PolyhedralBoundedSolidHalfEdge startARef,
        _PolyhedralBoundedSolidHalfEdge startBRef,
        boolean reverse,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        /// BORROW: parameter `startARef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid
        /// in this method.
        _PolyhedralBoundedSolidHalfEdge heARef;
        /// BORROW: parameter `startBRef`, result of `_PolyhedralBoundedSolidHalfEdge.previous`,
        /// result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heBRef;

        heARef = startARef;
        heBRef = startBRef;
        do {
            if ( !PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                heARef.getStartingVertex().getPosition(), heBRef.getStartingVertex().getPosition(),
                numericContext) ) {
                return false;
            }
            heARef = heARef.next();
            heBRef = reverse ? heBRef.previous() : heBRef.next();
        } while ( heARef != startARef );

        return true;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean loopsCoincident(
        _PolyhedralBoundedSolidLoop aRef,
        _PolyhedralBoundedSolidLoop bRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge startARef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge scanBRef;

        if ( aRef == null || bRef == null ||
             aRef.getBoundaryStartHalfEdge() == null || bRef.getBoundaryStartHalfEdge() == null ) {
            return false;
        }
        if ( aRef.getHalfEdgesList().size() != bRef.getHalfEdgesList().size() ) {
            return false;
        }

        startARef = aRef.getBoundaryStartHalfEdge();
        scanBRef = bRef.getBoundaryStartHalfEdge();
        for ( i = 0; i < bRef.getHalfEdgesList().size(); i++ ) {
            if ( PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                startARef.getStartingVertex().getPosition(), scanBRef.getStartingVertex().getPosition(),
                numericContext) ) {
                if ( loopsCoincidentFrom(startARef, scanBRef, false, numericContext) ||
                     loopsCoincidentFrom(startARef, scanBRef, true, numericContext) ) {
                    return true;
                }
            }
            scanBRef = scanBRef.next();
        }

        return false;
    }
}
