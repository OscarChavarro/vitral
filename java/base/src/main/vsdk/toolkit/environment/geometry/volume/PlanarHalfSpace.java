//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.numerics.FloatingInterval;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossing;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSink;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidBoundary;
import vsdk.toolkit.environment.geometry.element.RaySolidClassification;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;

/**
The closed solid n dot p + d <= 0. The plane owns its mathematical
coefficients; placement and complement are independent scene operations.
*/
public class PlanarHalfSpace extends Solid {
    private final InfinitePlane plane;

    public PlanarHalfSpace(double a, double b, double c, double d) {
        plane = new InfinitePlane(a,b,c,d);
        addControlSpecifications();
    }

    public PlanarHalfSpace(InfinitePlane boundary) {
        plane = new InfinitePlane(boundary);
        addControlSpecifications();
    }

    /**
    The state is the equation ax + by + cz + d = 0 of the boundary plane, with
    its raw (not normalized) coefficients. Any real value is valid for each
    one, but (a, b, c) must not be all zero.
    */
    private void addControlSpecifications() {
        getControlSpecifications().add("double;a;(-INFINITE, INFINITE)");
        getControlSpecifications().add("double;b;(-INFINITE, INFINITE)");
        getControlSpecifications().add("double;c;(-INFINITE, INFINITE)");
        getControlSpecifications().add("double;d;(-INFINITE, INFINITE)");
    }

    public double getA() { return plane.getA(); }

    public double getB() { return plane.getB(); }

    public double getC() { return plane.getC(); }

    public double getD() { return plane.getD(); }

    public void setA(double a) { plane.setA(a); }

    public void setB(double b) { plane.setB(b); }

    public void setC(double c) { plane.setC(c); }

    public void setD(double d) { plane.setD(d); }

    /// OWN (return): new object; the caller holds it.
    @Override
    public Geometry copyGeometry() { return new PlanarHalfSpace(plane); }

    public InfinitePlane getBoundaryPlane() { return plane; }

    @Override
    public void getBounds(GeometryBounds result) { plane.getBounds(result); }

    @Override
    public GeometryContainment classifyPoint(Vector3Dd point, double tolerance) {
    final double a = plane.getA(), b = plane.getB(), c = plane.getC(), d = plane.getD();
    if (!Double.isFinite(a) || !Double.isFinite(b) || !Double.isFinite(c) ||
        !Double.isFinite(d) || (a == 0 && b == 0 && c == 0) ||
        !Double.isFinite(point.x()) || !Double.isFinite(point.y()) ||
        !Double.isFinite(point.z()) || !Double.isFinite(tolerance) || tolerance < 0)
        return GeometryContainment.InvalidInput;
    if (tolerance > 0) return classifyPointCertified(point, tolerance);
    final double squared = a*a + b*b + c*c;
    final double value = plane.pointDistance(point);
    if (!Double.isFinite(squared) || squared == 0 || !Double.isFinite(value))
        return GeometryContainment.Indeterminate;
    if (value == 0 &&
        ((a != 0 && point.x() != 0 && a * point.x() == 0) ||
         (b != 0 && point.y() != 0 && b * point.y() == 0) ||
         (c != 0 && point.z() != 0 && c * point.z() == 0)))
        return GeometryContainment.Indeterminate;
    final double signedDistance = value / Math.sqrt(squared);
    if (!Double.isFinite(signedDistance) || (value != 0 && signedDistance == 0))
        return GeometryContainment.Indeterminate;
    if (signedDistance < -tolerance) return GeometryContainment.Inside;
    if (signedDistance > tolerance) return GeometryContainment.Outside;
    return GeometryContainment.Boundary;
}

    @Override
    public GeometryContainment classifyPointCertified(Vector3Dd point, double tolerance) {
    final double a = plane.getA(), b = plane.getB(), c = plane.getC(), d = plane.getD();
    if (!Double.isFinite(a) || !Double.isFinite(b) || !Double.isFinite(c) ||
        !Double.isFinite(d) || (a == 0 && b == 0 && c == 0) ||
        !Double.isFinite(point.x()) || !Double.isFinite(point.y()) ||
        !Double.isFinite(point.z()) || !Double.isFinite(tolerance) || tolerance < 0)
        return GeometryContainment.InvalidInput;
    if (!FloatingInterval.isSupportedEnvironment()) return GeometryContainment.Unsupported;
    final FloatingInterval A = FloatingInterval.exact(a), B = FloatingInterval.exact(b),
        C = FloatingInterval.exact(c);
    final FloatingInterval value = A.multiply(FloatingInterval.exact(point.x()))
        .add(B.multiply(FloatingInterval.exact(point.y())))
        .add(C.multiply(FloatingInterval.exact(point.z()))).add(FloatingInterval.exact(d));
    final FloatingInterval norm = A.square().add(B.square()).add(C.square()).squareRoot();
    if (!value.isValid() || !norm.isValid() || !(norm.getLower() > 0)) return GeometryContainment.Indeterminate;
    final FloatingInterval signedDistance = value.divide(norm);
    if (!signedDistance.isValid()) return GeometryContainment.Indeterminate;
    if (signedDistance.getUpper() < -tolerance) return GeometryContainment.Inside;
    if (signedDistance.getLower() > tolerance) return GeometryContainment.Outside;
    if (signedDistance.getLower() >= -tolerance && signedDistance.getUpper() <= tolerance)
        return GeometryContainment.Boundary;
    return GeometryContainment.Indeterminate;
}

    @Override
    public GeometryContainment classifyBoxCertified(Vector3Dd center, Vector3Dd halfWidths) {
    final double a = plane.getA(), b = plane.getB(), c = plane.getC(), d = plane.getD();
    if (!Double.isFinite(a) || !Double.isFinite(b) || !Double.isFinite(c) ||
        !Double.isFinite(d) || (a == 0 && b == 0 && c == 0))
        return GeometryContainment.InvalidInput;
    if (!FloatingInterval.isSupportedEnvironment()) return GeometryContainment.Unsupported;
    final FloatingInterval x = FloatingInterval.around(center.x(), halfWidths.x());
    final FloatingInterval y = FloatingInterval.around(center.y(), halfWidths.y());
    final FloatingInterval z = FloatingInterval.around(center.z(), halfWidths.z());
    if (!x.isValid() || !y.isValid() || !z.isValid()) return GeometryContainment.InvalidInput;
    final FloatingInterval value = FloatingInterval.exact(a).multiply(x)
        .add(FloatingInterval.exact(b).multiply(y))
        .add(FloatingInterval.exact(c).multiply(z)).add(FloatingInterval.exact(d));
    if (!value.isValid()) return GeometryContainment.Indeterminate;
    if (value.getUpper() < 0) return GeometryContainment.Inside;
    if (value.getLower() > 0) return GeometryContainment.Outside;
    return GeometryContainment.Indeterminate;
}

    @Override
    public int doContainmentTest(Vector3Dd point, double tolerance) {
    final GeometryContainment result = classifyPoint(point, tolerance);
    if (result == GeometryContainment.Inside) return INSIDE;
    if (result == GeometryContainment.Outside) return OUTSIDE;
    if (result == GeometryContainment.Boundary) return LIMIT;
    throw new IllegalStateException("Planar half-space containment is indeterminate or invalid");
}

    @Override
    public RayCrossingSupport emitRayCrossings(Ray ray, RayCrossingQuery query, RayCrossingSink sink) {
    RayHit hit = new RayHit(RayHit.DETAIL_NONE, false);
    final RayFirstHitStatus status = plane.queryFirstHit(ray, query, hit);
    if (status == RayFirstHitStatus.Unsupported) return RayCrossingSupport.Unsupported;
    if (status == RayFirstHitStatus.InvalidInput) return RayCrossingSupport.InvalidInput;
    if (status == RayFirstHitStatus.Indeterminate) return RayCrossingSupport.Indeterminate;
    if (status == RayFirstHitStatus.Hit) {
        final Vector3Dd normal = new Vector3Dd(plane.getA(), plane.getB(), plane.getC());
        final double slope = normal.dotProduct(ray.getDirection());
        if (!Double.isFinite(slope) || slope == 0) return RayCrossingSupport.Indeterminate;
        sink.crossing(new RayCrossing(hit.getHitDistance(), this,
            slope < 0 ? RayCrossingKind.Entering : RayCrossingKind.Leaving));
    }
    return RayCrossingSupport.Supported;
}

    /// BORROW: `hitRef`: valid during the call.
    @Override
    public RayFirstHitStatus querySurfaceDetail(Ray ray, RayBoundary boundary, RayHit hitRef) {
    if (hitRef != null) hitRef.clear();
    if (hitRef == null || boundary.getGeometry() != this || !Double.isFinite(boundary.getT()))
        return RayFirstHitStatus.InvalidInput;
    if (boundary.getInstanceCount() != 0) return RayFirstHitStatus.Unsupported;
    return plane.querySurfaceDetail(ray, new RayBoundary(boundary.getT(), plane, boundary.isNormalReversed()), hitRef);
}

    /// BORROW: `hitRef`, `boundaryRef`: valid during the call.
    @Override
    public RayFirstHitStatus queryFirstHit(Ray ray, RayCrossingQuery query, RayHit hitRef, RayBoundary boundaryRef) {
    if (boundaryRef != null) boundaryRef.assign(new RayBoundary());
    RayBoundary planeBoundary = new RayBoundary();
    final RayFirstHitStatus status = plane.queryFirstHit(ray, query, hitRef,
        boundaryRef != null ? planeBoundary : null);
    if (status == RayFirstHitStatus.Hit && boundaryRef != null) boundaryRef.assign(new RayBoundary(planeBoundary.getT(), this));
    return status;
}

    @Override
    public RaySolidQueryStatus classifyRay(Ray ray, RayCrossingQuery query, RaySolidClassification result) {
    result.clear();
    if (Double.isNaN(query.getMinT()) || Double.isNaN(query.getMaxT()) || query.getMinT() >= query.getMaxT())
        return RaySolidQueryStatus.InvalidInput;
    final RayCrossingQuery full = new RayCrossingQuery(Double.NEGATIVE_INFINITY, Double.POSITIVE_INFINITY,
        query.getMinimumChordSquared(), query.getMinimumExteriorApproach());
    RayHit hit = new RayHit(RayHit.DETAIL_NONE, false);
    final RayFirstHitStatus status = plane.queryFirstHit(ray, full, hit);
    if (status == RayFirstHitStatus.Unsupported) return RaySolidQueryStatus.Unsupported;
    if (status == RayFirstHitStatus.InvalidInput) return RaySolidQueryStatus.InvalidInput;
    if (status == RayFirstHitStatus.Indeterminate) return RaySolidQueryStatus.Indeterminate;
    if (status == RayFirstHitStatus.Miss) {
        final double value = plane.pointDistance(ray.getOrigin());
        if (!Double.isFinite(value) || value == 0) return RaySolidQueryStatus.Indeterminate;
        return result.getInsideSegments().add(value < 0) ? RaySolidQueryStatus.Supported :
            RaySolidQueryStatus.Indeterminate;
    }
    final Vector3Dd normal = new Vector3Dd(plane.getA(), plane.getB(), plane.getC());
    final double slope = normal.dotProduct(ray.getDirection());
    final double t = hit.getHitDistance();
    if (!Double.isFinite(slope) || slope == 0 || !Double.isFinite(t))
        return RaySolidQueryStatus.Indeterminate;
    final boolean before = slope > 0;
    final boolean initial = query.getMinT() <= t ? before : !before;
    if (!result.getInsideSegments().add(initial)) return RaySolidQueryStatus.Indeterminate;
    if (t >= query.getMinT() && t <= query.getMaxT()) {
        if (!result.getBoundaries().add(new RaySolidBoundary(t, this)) || !result.getInsideSegments().add(!before)) {
            result.clear(); return RaySolidQueryStatus.Indeterminate;
        }
    }
    return RaySolidQueryStatus.Supported;
}

    /// BORROW: `hitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray ray, RayHit hitRef) {
    return queryFirstHit(ray, new RayCrossingQuery(0, Double.POSITIVE_INFINITY), hitRef) == RayFirstHitStatus.Hit;
}

    /// BORROW: `hitRef`: valid during the call.
    @Override
    public void doExtraInformation(Ray ray, double t, RayHit hitRef) {
    plane.doExtraInformation(ray, t, hitRef);
}

    /// OWN (return): new object; the caller holds it.
    @Override
    public double[] getMinMax() { return plane.getMinMax(); }

    //= Boundary representation =============================================

    /// Default half side of the square of the plane kept by the export
    public static final double DEFAULT_EXPORT_HALF_SIZE = 2.0;
    /// Default thickness of the slab kept by the export
    public static final double DEFAULT_EXPORT_DEPTH = 0.5;

    /**
    Bounded part of the half space with the default size (see
    `exportToPolyhedralBoundedSolid(double, double)`).
    */
    /// OWN (return): new solid or null; the caller holds it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    @Override
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        return exportToPolyhedralBoundedSolid(DEFAULT_EXPORT_HALF_SIZE,
            DEFAULT_EXPORT_DEPTH);
    }

    /**
    The half space is unbounded, so its boundary representation is a bounded
    part of it: the slab under a square of its plane, centered at the point
    of the plane nearest to the origin. It is the boundary representation of
    a `Box` (built with Euler operators, [MANT1988].12.4) placed in the frame
    of the plane: its top face on the plane, its outward normal along the
    normal of the plane.
    @param halfSize half the side of the square of the plane
    @param depth thickness of the slab, below the plane
    @return a new polyhedral solid, or null if the plane is not valid
    */
    /// OWN (return): new solid; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid(double halfSize,
        double depth)
    {
        Vector3Dd n = new Vector3Dd(plane.getA(), plane.getB(), plane.getC());
        double length = n.length();
        if ( !(length > 0) || !Double.isFinite(length) ||
             !Double.isFinite(plane.getD()) || !(halfSize > 0) || !(depth > 0) ) {
            return null;
        }
        Vector3Dd u = n.multiply(1.0 / length);
        Vector3Dd center = u.multiply(-plane.getD() / length);
        // Tangents of the plane: (t1, t2, u) is a right handed frame
        Vector3Dd axis = Math.abs(u.x()) < 0.9 ? new Vector3Dd(1, 0, 0) :
            new Vector3Dd(0, 1, 0);
        Vector3Dd t1 = axis.subtract(u.multiply(axis.dotProduct(u))).normalized();
        Vector3Dd t2 = u.crossProduct(t1);
        Matrix4x4d frame = new Matrix4x4d(new double[][] {
            {t1.x(), t2.x(), u.x(), center.x()},
            {t1.y(), t2.y(), u.y(), center.y()},
            {t1.z(), t2.z(), u.z(), center.z()},
            {0, 0, 0, 1}
        });

        /// OWN: new solid; returned to the caller.
        PolyhedralBoundedSolid solid = new Box(
            new Vector3Dd(-halfSize, -halfSize, -depth),
            new Vector3Dd(halfSize, halfSize, 0)).exportToPolyhedralBoundedSolid();
        int i;
        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            solid.getVerticesList().get(i).setPosition(
                frame.multiply(solid.getVerticesList().get(i).getPosition()));
        }
        return solid;
    }
}
