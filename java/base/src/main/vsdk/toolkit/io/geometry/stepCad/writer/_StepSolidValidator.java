package vsdk.toolkit.io.geometry.stepCad.writer;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

/**
Pre-export validator. Refuses to export a solid that has not passed
`validateIntermediate`, that does not meet the minimum tetrahedral
topology, or whose signed volume is below the kernel tolerance.

The volume is computed by summing tetrahedra spanned from the
coordinate origin over a fan triangulation of every face outer loop;
its sign reflects global face orientation, only the magnitude is
checked for non-degeneracy.

This is an internal collaborator of `StepWriter`.
*/
public class _StepSolidValidator {

    private _StepSolidValidator()
    {
    }

    /// BORROW: `solidRef`: valid during the call.
    public static void validate(PolyhedralBoundedSolid solidRef)
    {
        if ( !PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false) ) {
            throw new IllegalStateException(
                "Solid did not pass validateIntermediate; refusing to "
                + "export a potentially non-manifold model.");
        }
        if ( solidRef.getVerticesList().size() < 4 ||
             solidRef.getEdgesList().size() < 6 ||
             solidRef.getPolygonsList().size() < 4 ) {
            throw new IllegalStateException(
                "Solid has too few topological entities to form a closed "
                + "volume (need at least a tetrahedron).");
        }
        double volume = computeSignedVolume(solidRef);
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        if ( Math.abs(volume) <= numericContext.bigEpsilon() ) {
            throw new IllegalStateException(
                "Solid has near-zero volume (|V| = " + Math.abs(volume)
                + "); refusing to export a degenerate model.");
        }
    }

    /// BORROW: `solidRef`: valid during the call.
    private static double computeSignedVolume(PolyhedralBoundedSolid solidRef)
    {
        double volume = 0.0;
        int i;
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            if ( faceRef.getBoundariesList().size() < 1 ) {
                continue;
            }
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(0);
            if ( loopRef.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge startRef = loopRef.getBoundaryStartHalfEdge();
            Vector3Dd anchor = startRef.getStartingVertex().getPosition();
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heRef = startRef.next();
            while ( heRef.next() != startRef ) {
                Vector3Dd b = heRef.getStartingVertex().getPosition();
                Vector3Dd c = heRef.next().getStartingVertex().getPosition();
                volume += anchor.dotProduct(b.crossProduct(c)) / 6.0;
                heRef = heRef.next();
            }
        }
        return volume;
    }
}
