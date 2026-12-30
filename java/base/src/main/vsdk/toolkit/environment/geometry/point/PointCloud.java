package vsdk.toolkit.environment.geometry.point;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSink;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element._RayPickIntervals;
import vsdk.toolkit.environment.geometry.element._RayPickVolumes;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

/**
A set of points, with a color each or none, as the VRML 97 `PointSet`
(6.36).

A point has no size: for ray queries each one is the sphere of radius
`pickRadius` around it. A ray hits the boundary of the union of the
spheres, with the normal of the sphere it hits; the surface index of a hit
is the index of its point. The bounds include the spheres.

The boundary representation has one shell per point, each one a single
vertex (`mvfs`). The cloud is immutable.
*/
public class PointCloud extends Geometry implements _RayPickVolumes {
    private ArrayList<Vector3Dd> points;

    private ArrayList<ColorRgb> colors;

    private double pickRadius;

    private boolean valid;

    private Vector3Dd minimum;

    private Vector3Dd maximum;

    @Override
    public int getPickVolumeCount()
    {
        return (int)points.size();
    }

    /// BORROW: `startRef`, `endRef`: valid during the call.
    @Override
    public boolean pickInterval(int index, Ray ray, double[] startRef, double[] endRef)
    {
        return _RayPickIntervals.sphere(ray, points.get(index), pickRadius, startRef, endRef);
    }

    @Override
    public Vector3Dd pickNormal(int index, Vector3Dd p)
    {
        return p.subtract(points.get(index));
    }

    @Override
    public boolean isPickable()
    {
        return valid;
    }

    /**
    @param colors one per point, or empty for none
    @param pickRadius size of the points for ray queries, positive
    */
    public PointCloud(ArrayList<Vector3Dd> points, ArrayList<ColorRgb> colors, double pickRadius)
    {
        this.points = new ArrayList<Vector3Dd>(points);
        this.colors = new ArrayList<ColorRgb>(colors);
        this.pickRadius = pickRadius;
        this.valid = pickRadius > 0 && Double.isFinite(pickRadius) && points.size() > 0 &&
        (colors.size() == 0 || colors.size() == points.size());
        for ( int i = 0; valid && i < points.size(); i++ ) {
            Vector3Dd v = points.get(i);
            valid = Double.isFinite(v.x()) && Double.isFinite(v.y()) &&
                Double.isFinite(v.z());
        }
        for ( int i = 0; valid && i < points.size(); i++ ) {
            Vector3Dd v = points.get(i);
            Vector3Dd low = new Vector3Dd(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
            Vector3Dd high = new Vector3Dd(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
            minimum = i == 0 ? low : new Vector3Dd(Math.min(minimum.x(), low.x()),
                Math.min(minimum.y(), low.y()), Math.min(minimum.z(), low.z()));
            maximum = i == 0 ? high : new Vector3Dd(Math.max(maximum.x(), high.x()),
                Math.max(maximum.y(), high.y()), Math.max(maximum.z(), high.z()));
        }
    }


    public ArrayList<Vector3Dd> getPoints()
    {
        return points;
    }

    public ArrayList<ColorRgb> getColors()
    {
        return colors;
    }

    public double getPickRadius()
    {
        return pickRadius;
    }

    /**
    @return false when the cloud has no points, a point is not finite, the
    colors do not match or the pick radius is not positive; then its bounds
    are indeterminate and it has no hits
    */
    public boolean isValid()
    {
        return valid;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        RayHit local = new RayHit();
        return queryFirstHit(inRay,
            new RayCrossingQuery(VSDK.EPSILON, Double.POSITIVE_INFINITY),
            outHitRef != null ? outHitRef : local) == RayFirstHitStatus.Hit;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public void doExtraInformation(Ray inRay, double inT, RayHit outHitRef)
    {
        if ( outHitRef != null ) {
            queryFirstHit(inRay, new RayCrossingQuery(inT, inT), outHitRef);
        }
    }

    @Override
    public RayCrossingSupport emitRayCrossings(Ray ray, RayCrossingQuery query, RayCrossingSink sink)
    {
        return emitPickCrossings(this, ray, query, sink);
    }

    /// BORROW: `resultRef`, `boundaryRef`: valid during the call.
    @Override
    public RayFirstHitStatus queryFirstHit(Ray ray, RayCrossingQuery query, RayHit resultRef, RayBoundary boundaryRef)
    {
        return queryPickFirstHit(this, ray, query, resultRef, boundaryRef);
    }

    /// BORROW: `hitRef`: valid during the call.
    @Override
    public RayFirstHitStatus querySurfaceDetail(Ray ray, RayBoundary boundary, RayHit hitRef)
    {
        return queryPickSurfaceDetail(this, ray, boundary, hitRef);
    }

    @Override
    public void getBounds(GeometryBounds result)
    {
        if ( !valid || !result.setFinite(minimum, maximum) ) {
            result.setIndeterminate();
        }
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public double[] getMinMax()
    {
        /// OWN: returned to the caller.
        double[] m = new double[6];
        m[0] = minimum.x();
        m[1] = minimum.y();
        m[2] = minimum.z();
        m[3] = maximum.x();
        m[4] = maximum.y();
        m[5] = maximum.z();
        return m;
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public Geometry copyGeometry()
    {
        return new PointCloud(points, colors, pickRadius);
    }

    /**
    @return the boundary representation (see the class), owned by the
    caller, or nullptr when the cloud is not valid
    */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        if ( !valid ) {
            return null;
        }
        /// OWN: handed to `parentSolidRef`, returned to the caller.
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        for ( int i = 0; i < (int)points.size(); i++ ) {
            PolyhedralBoundedSolidEulerOperators.mvfs(solid, points.get(i), i + 1, i + 1);
        }
        return solid;
    }
}
