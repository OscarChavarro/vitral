package vsdk.toolkit.environment.geometry.volume;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerConstructions;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

public class Arrow extends Solid {
    @Serial private static final long serialVersionUID = 20060502L;
    private static final double NO_HIT = Double.POSITIVE_INFINITY;

    private double baseLength;
    private double headLength;
    private double baseRadius;
    private double headRadius;

    /// OWN: part of this object; released with it.
    private Cone baseCylinder;
    /// OWN: part of this object; released with it.
    private Cone headCone;

    private static final int DEFAULT_CIRCUMFERENCE_DIVISIONS = 36/4;
    private static final int DEFAULT_HEIGHT_DIVISIONS = 1;
    private static final int MIN_CIRCUMFERENCE_DIVISIONS = 3;
    private static final int MIN_HEIGHT_DIVISIONS = 1;

    public Arrow(double baseLength, double headLength, double baseRadius, double headRadius) {
        this.baseLength = baseLength;
        this.headLength = headLength;
        this.baseRadius = baseRadius;
        this.headRadius = headRadius;
        baseCylinder = new Cone(baseRadius, baseRadius, baseLength);
        headCone = new Cone(headRadius, 0, headLength);
        getControlSpecifications().add("double;baseLength;(0, INFINITE)");
        getControlSpecifications().add("double;headLength;(0, INFINITE)");
        getControlSpecifications().add("double;baseRadius;(0, INFINITE)");
        getControlSpecifications().add("double;headRadius;(0, INFINITE)");
    }

    public double getBaseLength()
    {
        return baseLength;
    }

    public void setBaseLength(double val)
    {
        baseLength = val;
        baseCylinder.setHeight(val);
    }

    public double getHeadLength()
    {
        return headLength;
    }

    public void setHeadLength(double val)
    {
        headLength = val;
        headCone.setHeight(val);
    }

    public double getBaseRadius()
    {
        return baseRadius;
    }

    public void setBaseRadius(double val)
    {
        baseRadius = val;
        baseCylinder.setBottomRadius(val);
        baseCylinder.setTopRadius(val);
    }

    public double getHeadRadius()
    {
        return headRadius;
    }

    public void setHeadRadius(double val)
    {
        headRadius = val;
        headCone.setBottomRadius(val);
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.
    @param inOutRay
    @return true if given ray intersects current Arrow
    */
    /// OWN (return): new object; the caller holds it.
    public Ray
    doIntersectionFirstHit(Ray inOutRay) {
        Vector3Dd tr = new Vector3Dd(0, 0, -baseLength);

        Ray headRay = new Ray(inOutRay.getOrigin().add(tr), inOutRay.getDirection());
        Ray baseRay = new Ray(inOutRay);

        /// OWN: used only in this method; released at its end.
        Ray baseHit = baseCylinder.doIntersectionFirstHit(baseRay);
        /// OWN: used only in this method; released at its end.
        Ray headHit = headCone.doIntersectionFirstHit(headRay);

        // On a tie the head wins, as in the other methods
        if ( baseHit != null && (headHit == null || baseHit.getT() < headHit.getT()) ) {
            return inOutRay.withT(baseHit.getT());
        }
        else if ( headHit != null ) {
            return inOutRay.withT(headHit.getT());
        }

        return null;
    }

    /// BORROW: `outHitRef`: valid during the call.
    private boolean doIntersectionDistanceOnly(Ray inRay, RayHit outHitRef)
    {
        Vector3Dd shiftedHeadOrigin = new Vector3Dd(
            inRay.getOrigin().x(),
            inRay.getOrigin().y(),
            inRay.getOrigin().z() - baseLength);
        Ray shiftedHeadRay =
            new Ray(shiftedHeadOrigin, inRay.getDirection(), inRay.getT());

        /// BORROW: parameter `outHitRef`, `localHit`; valid in this method.
        RayHit candidateHitRef;
        boolean shouldStoreRay = false;
        if ( outHitRef != null ) {
            candidateHitRef = outHitRef;
            shouldStoreRay = outHitRef.shouldStoreRay();
        }
        else {
            candidateHitRef = new RayHit(RayHit.DETAIL_NONE, false);
        }
        candidateHitRef.setStoreRay(false);

        double baseT = NO_HIT;
        candidateHitRef.resetForDistanceOnly();
        if ( baseCylinder.doIntersectionFirstHit(inRay, candidateHitRef) ) {
            baseT = candidateHitRef.getHitDistance();
        }

        double headT = NO_HIT;
        candidateHitRef.resetForDistanceOnly();
        if ( headCone.doIntersectionFirstHit(shiftedHeadRay, candidateHitRef) ) {
            headT = candidateHitRef.getHitDistance();
        }

        double winnerT = baseT < headT ? baseT : headT;
        if ( winnerT == NO_HIT ) {
            return false;
        }

        if ( outHitRef != null ) {
            if ( shouldStoreRay ) {
                outHitRef.setRay(inRay.withT(winnerT));
            }
            else {
                outHitRef.setHitDistance(winnerT);
            }
            outHitRef.setStoreRay(shouldStoreRay);
        }
        return true;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        if ( outHitRef == null || !outHitRef.needsAnySurfaceData() ) {
            return doIntersectionDistanceOnly(inRay, outHitRef);
        }

        Vector3Dd tr = new Vector3Dd(0, 0, -baseLength);
        Ray shiftedHeadRay = new Ray(inRay.getOrigin().add(tr), inRay.getDirection(), inRay.getT());

        RayHit baseHit = new RayHit(outHitRef.getRequiredDetailMask());
        RayHit headHit = new RayHit(outHitRef.getRequiredDetailMask());
        boolean hasBase = baseCylinder.doIntersectionFirstHit(inRay, baseHit);
        boolean hasHead = headCone.doIntersectionFirstHit(shiftedHeadRay, headHit);

        if ( !hasBase && !hasHead ) {
            return false;
        }

        double baseT =
            hasBase ? (baseHit.getRay() != null ? baseHit.getRay().getT() : baseHit.getHitDistance()) :
            NO_HIT;
        double headT =
            hasHead ? (headHit.getRay() != null ? headHit.getRay().getT() : headHit.getHitDistance()) :
            NO_HIT;

        if ( hasBase && (!hasHead || baseT < headT) ) {
            outHitRef.clone(baseHit);
            outHitRef.setRay(inRay.withT(baseT));
        }
        else {
            outHitRef.clone(headHit);
            outHitRef.setRay(inRay.withT(headT));
            if ( outHitRef.getPoint() != null ) {
                outHitRef.setPoint(new Vector3Dd(outHitRef.getPoint().x(), outHitRef.getPoint().y(), outHitRef.getPoint().z() + baseLength));
            }
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.
    @param inRay
    @param inT
    @param outDataRef
    */
    /// BORROW: `outDataRef`: valid during the call.
    public void
    doExtraInformation(Ray inRay, double inT, 
           RayHit outDataRef) {
        if ( outDataRef == null ) {
            return;
        }
        // The distance may be that of any surface that the ray crosses: the
        // part is the one that has the point. On a tie the head wins, as in
        // the hits
        Vector3Dd tr = new Vector3Dd(0, 0, -baseLength);
        Vector3Dd p = inRay.getOrigin().add(inRay.getDirection().multiply(inT));
        if ( baseCylinder.distanceToSurface(p) < headCone.distanceToSurface(p.add(tr)) ) {
            baseCylinder.doExtraInformation(inRay, inT, outDataRef);
            return;
        }
        headCone.doExtraInformation(
            new Ray(inRay.getOrigin().add(tr), inRay.getDirection()), inT, outDataRef);
        outDataRef.setRay(inRay.withT(inT));
        if ( outDataRef.needsPoint() && outDataRef.getPoint() != null ) {
            outDataRef.setPoint(new Vector3Dd(outDataRef.getPoint().x(), outDataRef.getPoint().y(), outDataRef.getPoint().z() + baseLength));
        }
    }

    @Override
    public void getBounds(GeometryBounds result)
    {
        final double r = Math.max(baseRadius, headRadius);
        result.setFinite(new Vector3Dd(-r, -r, 0), new Vector3Dd(r, r, baseLength + headLength));
    }

    /**
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller holds it.
    @Override
    public double[] getMinMax()
    {
        double [] minmax = new double[6];
        double r = Math.max(baseRadius, headRadius);

        minmax[0] = -r;
        minmax[1] = -r;
        minmax[2] = 0;
        minmax[3] = r;
        minmax[4] = r;
        minmax[5] = baseLength + headLength;

        return minmax;
    }

    /// OWN (return): new solid or null; the caller holds it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    @Override
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        return buildPolyhedralBoundedSolid(
            DEFAULT_CIRCUMFERENCE_DIVISIONS, DEFAULT_HEIGHT_DIVISIONS);
    }

    /// OWN (return): new solid; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid(
        int circumferenceDivisions, int heightDivisions)
    {
        int normalizedCircumferenceDivisions = Math.max(
            MIN_CIRCUMFERENCE_DIVISIONS, circumferenceDivisions);
        int normalizedHeightDivisions = Math.max(
            MIN_HEIGHT_DIVISIONS, heightDivisions);

        if ( normalizedCircumferenceDivisions ==
                 DEFAULT_CIRCUMFERENCE_DIVISIONS &&
             normalizedHeightDivisions == DEFAULT_HEIGHT_DIVISIONS ) {
            return exportToPolyhedralBoundedSolid();
        }

        return buildPolyhedralBoundedSolid(normalizedCircumferenceDivisions,
            normalizedHeightDivisions);
    }

    /**
    Current implementation of the cylinder follows the idea suggested on
    section [MANT1988].12.3.1 and program [MANT1988].12.4, where the
    cylinder is built upon a circular lamina base and an extrusion 
    (translational sweep) operation. The cone case is done manually,
    */
    /// OWN (return): new solid; the caller holds it.
    private PolyhedralBoundedSolid buildPolyhedralBoundedSolid(int nsides,
        int heightDivisions)
    {
        /// OWN: new solid; returned to the caller.
        PolyhedralBoundedSolid solid;
        Matrix4x4d T, S, M;

        solid = PolyhedralBoundedSolidEulerConstructions.createCircularLamina(
            0.0, 0.0, baseRadius, 0.0, nsides
        );

        // Cylinder case
        double cylinderZStep = baseLength / ((double)heightDivisions);
        int i;
        for ( i = 0; i < heightDivisions; i++ ) {
            T = new Matrix4x4d();
            T = T.translation(0.0, 0.0, cylinderZStep);
            PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
                solid, solid.findFace(1), T);
        }

        if ( Math.abs(headRadius - baseRadius) > VSDK.EPSILON ) {
            // Ring between the cylinder and the base of the head
            double f = headRadius / baseRadius;
            S = new Matrix4x4d();
            S = S.scale(f, f, 1);
            PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
                solid, solid.findFace(1), S);
        }

        // Cone case
        double prevRadius = headRadius;
        double coneZStep = headLength / ((double)heightDivisions);
        for ( i = 1; i < heightDivisions; i++ ) {
            double nextRadius = headRadius *
                (1.0 - (((double)i) / ((double)heightDivisions)));
            double coneScale = prevRadius > VSDK.EPSILON ?
                nextRadius / prevRadius : 0.0;
            T = new Matrix4x4d();
            T = T.translation(0.0, 0.0, coneZStep);
            S = new Matrix4x4d();
            S = S.scale(coneScale, coneScale, 1.0);
            M = T.multiply(S);
            PolyhedralBoundedSolidEulerConstructions.translationalSweepExtrudeFacePlanar(
                solid, solid.findFace(1), M);
            prevRadius = nextRadius;
        }

        Tube.splitFaceIntoFan(solid, 1,
            new Vector3Dd(0.0, 0.0, baseLength + headLength));

        return solid;
    }

}
