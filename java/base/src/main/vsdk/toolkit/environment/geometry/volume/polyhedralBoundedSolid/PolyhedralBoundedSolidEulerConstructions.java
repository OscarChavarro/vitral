package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Constructions of [MANT1988] chapter 12 composed only of Euler operators: arcs
and circular laminas (`mvfs`, `smev`, `smef`, section 12.2) and translational
sweeps of a face (`lmev`, `lmef`, section 12.3.1). Solids that model their own
boundary representation (`Cone`, `Arrow`) build on them.
*/
public class PolyhedralBoundedSolidEulerConstructions
{
    /**
    [MANT1988] section 12.2, program 12.1: appends `n` vertices of an arc on
    plane `z = height`, centered at (`cx`, `cy`), from `phi1` to `phi2`
    (degrees, counterclockwise, 0 degrees on +X), starting at vertex
    `vertexId` of face `faceId`.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static void addArcToExistingFace(
        PolyhedralBoundedSolid solidRef,
        int faceId,
        int vertexId,
        double cx,
        double cy,
        double radius,
        double height,
        double phi1,
        double phi2,
        int n)
    {
        double x;
        double y;
        double angle;
        double inc;
        int prev;
        int i;
        int nextVertexId;

        angle = Math.toRadians(phi1);
        inc = Math.toRadians((phi2 - phi1) / (n));
        prev = vertexId;
        for ( i = 0; i < n; i++ ) {
            angle += inc;
            // Snap trig values to 1e-10 grid so that equal angular positions on
            // two separately constructed circles always produce bit-identical
            // coordinates, preventing near-coincident vertices downstream.
            x = Math.round((cx + radius * Math.cos(angle)) * 1.0e10) / 1.0e10;
            y = Math.round((cy + radius * Math.sin(angle)) * 1.0e10) / 1.0e10;
            nextVertexId = solidRef.getMaxVertexId() + 1;
            PolyhedralBoundedSolidEulerOperators.smev(solidRef, faceId, prev, nextVertexId, new Vector3Dd(x, y, height));
            prev = nextVertexId;
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /**
    [MANT1988] section 12.2, program 12.2: a planar circular lamina of `n`
    vertices as a single face (`mvfs`, arc, `smef`).
    @return a new solid, owned by the caller
    */
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid createCircularLamina(
        double cx, double cy, double rad, double h, int n)
    {
        /// OWN: handed to `parentSolidRef`, returned to the caller.
        PolyhedralBoundedSolid solid;

        solid = new PolyhedralBoundedSolid();
        PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(cx + rad, cy, h), 1, 1);
        addArcToExistingFace(solid, 1, 1, cx, cy, rad, h, 0,
            (n - 1) * 360.0 / n, n-1);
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
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// BORROW: `faceRef`: valid during the call.
    public static void translationalSweepExtrudeFace(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidFace faceRef,
        Matrix4x4d transformationMatrix)
    {
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop lRef;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge firstRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge scanRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex vRef;
        Vector3Dd newPos;
        int i;

        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            lRef = faceRef.getBoundariesList().get(i);
            firstRef = lRef.getBoundaryStartHalfEdge();
            scanRef = firstRef.next();
            vRef = scanRef.getStartingVertex();
            newPos = transformationMatrix.multiply(vRef.getPosition());
            PolyhedralBoundedSolidEulerOperators.lmev(solidRef, scanRef, scanRef, solidRef.getMaxVertexId()+1, newPos);
            while ( scanRef != firstRef ) {
                vRef = scanRef.next().getStartingVertex();
                newPos = transformationMatrix.multiply(vRef.getPosition());
                PolyhedralBoundedSolidEulerOperators.lmev(solidRef, scanRef.next(), scanRef.next(),
                    solidRef.getMaxVertexId()+1, newPos);
                PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.previous(), scanRef.next().next(),
                    solidRef.getMaxFaceId()+1);
                scanRef = (scanRef.next().mirrorHalfEdge()).next();
            }
            PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.previous(), scanRef.next().next(),
                solidRef.getMaxFaceId()+1);
        }
        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /**
    Variant of `translationalSweepExtrudeFace` with an extra planar check pass.

    After sweep generation, each created side face is tested for planarity.
    If a face is non-planar, it is split once (`lmef`) to triangulate it.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// BORROW: `faceRef`: valid during the call.
    public static void translationalSweepExtrudeFacePlanar(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidFace faceRef,
        Matrix4x4d transformationMatrix)
    {
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop lRef;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge firstRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge scanRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex vRef;
        Vector3Dd newPos;
        ArrayList<Integer> newFaces = new ArrayList<>();
        int i;
        int newFaceId;

        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            lRef = faceRef.getBoundariesList().get(i);
            firstRef = lRef.getBoundaryStartHalfEdge();
            scanRef = firstRef.next();
            vRef = scanRef.getStartingVertex();
            newPos = transformationMatrix.multiply(vRef.getPosition());
            PolyhedralBoundedSolidEulerOperators.lmev(solidRef, scanRef, scanRef, solidRef.getMaxVertexId()+1, newPos);
            while ( scanRef != firstRef ) {
                vRef = scanRef.next().getStartingVertex();
                newPos = transformationMatrix.multiply(vRef.getPosition());
                PolyhedralBoundedSolidEulerOperators.lmev(solidRef, scanRef.next(), scanRef.next(),
                    solidRef.getMaxVertexId()+1, newPos);
                newFaceId = solidRef.getMaxFaceId()+1;
                PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.previous(), scanRef.next().next(), newFaceId);
                newFaces.add(newFaceId);
                scanRef = (scanRef.next().mirrorHalfEdge()).next();
            }
            newFaceId = solidRef.getMaxFaceId()+1;
            PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.previous(), scanRef.next().next(), newFaceId);
            newFaces.add(newFaceId);
        }

        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this method.
        _PolyhedralBoundedSolidFace newFaceRef;
        for ( i = 0; i < newFaces.size(); i++ ) {
            newFaceId = newFaces.get(i);
            newFaceRef = solidRef.findFace(newFaceId);
            if ( !PolyhedralBoundedSolidGeometricValidator.validateFaceIsPlanar(newFaceRef) ) {
                scanRef = newFaceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge();
                newFaceId = solidRef.getMaxFaceId()+1;
                PolyhedralBoundedSolidEulerOperators.lmef(solidRef, scanRef.next(), scanRef.previous(), newFaceId);
            }
        }

        while ( !newFaces.isEmpty() ) {
            newFaces.remove(0);
        }

        PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false);
    }

    /**
    The prism of an outline: the outline, counterclockwise seen from +Z on a
    plane of constant z, is a lamina of one face (vertex 1 with `mvfs`, the
    next ones with `smev` and the face closed with `smef`, [MANT1988] 12.2),
    whose face 1 is swept up `height` units.
    */
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid createExtrudedLamina(ArrayList<Vector3Dd> outline, double height)
    {
        final int count = outline.size();
        /// OWN: handed to `parentSolidRef`, returned to the caller.
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();

        PolyhedralBoundedSolidEulerOperators.mvfs(solid, outline.get(0), 1, 1);
        for ( int i = 1; i < count; i++ ) {
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, i, i + 1, outline.get(i));
        }
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, count, 1, 2);
        translationalSweepExtrudeFacePlanar(solid, solid.findFace(1),
            new Matrix4x4d().translation(0.0, 0.0, height));
        return solid;
    }

}
