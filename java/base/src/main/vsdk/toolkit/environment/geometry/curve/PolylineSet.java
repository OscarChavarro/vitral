package vsdk.toolkit.environment.geometry.curve;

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
import vsdk.toolkit.media.calligraphic.Calligraphic3DBuffer;

/**
A set of polylines over shared points, as the VRML 97 `IndexedLineSet`
(6.24). Each polyline is a list of point indexes; it is closed when its
last index is its first one. Colors are given per point or per polyline,
or not at all.

A line has no thickness: for ray queries each segment is the capsule of
radius `pickRadius` around it (a polyline of one point is a sphere). A ray
hits the boundary of the union of the capsules, with the normal of the
capsule it hits; the surface index of a hit is the index of its segment,
counting the segments of the polylines in order. The bounds include the
capsules.

The boundary representation is a wire: each polyline is a shell of its own,
its points joined by edges (`mvfs` and `smev`); a closed polyline also
closes its loop (`smef`). The set is immutable.
*/
public class PolylineSet extends Curve implements _RayPickVolumes {
    private ArrayList<Vector3Dd> points;

    private ArrayList<ArrayList<Integer> > polylines;

    private ArrayList<ColorRgb> colors;

    private boolean colorPerVertex;

    private double pickRadius;

    private boolean valid;

    private ArrayList<Integer> segmentStarts = new ArrayList<Integer>();

    private ArrayList<Integer> segmentEnds = new ArrayList<Integer>();

    private Vector3Dd minimum;

    private Vector3Dd maximum;

    private static boolean isValid(ArrayList<Vector3Dd> points, ArrayList<ArrayList<Integer> > polylines, ArrayList<ColorRgb> colors, boolean colorPerVertex, double pickRadius)
    {
        if ( !(pickRadius > 0) || !Double.isFinite(pickRadius) || polylines.size() == 0 ) {
            return false;
        }
        long expectedColors = colorPerVertex ? points.size() : polylines.size();
        if ( colors.size() != 0 && colors.size() != expectedColors ) {
            return false;
        }
        for ( int p = 0; p < polylines.size(); p++ ) {
            ArrayList<Integer> line = polylines.get(p);
            if ( line.size() == 0 ) {
                return false;
            }
            for ( int j = 0; j < line.size(); j++ ) {
                if ( line.get(j) < 0 || line.get(j) >= points.size() ) {
                    return false;
                }
            }
        }
        for ( int i = 0; i < points.size(); i++ ) {
            Vector3Dd v = points.get(i);
            if ( !Double.isFinite(v.x()) || !Double.isFinite(v.y()) ||
                 !Double.isFinite(v.z()) ) {
                return false;
            }
        }
        return true;
    }

    @Override
    public int getPickVolumeCount()
    {
        return (int)segmentStarts.size();
    }

    /// BORROW: `startRef`, `endRef`: valid during the call.
    @Override
    public boolean pickInterval(int index, Ray ray, double[] startRef, double[] endRef)
    {
        return _RayPickIntervals.capsule(ray, points.get(segmentStarts.get(index)),
            points.get(segmentEnds.get(index)), pickRadius, startRef, endRef);
    }

    @Override
    public Vector3Dd pickNormal(int index, Vector3Dd p)
    {
        // From the nearest point of the segment
        Vector3Dd a = points.get(segmentStarts.get(index));
        Vector3Dd b = points.get(segmentEnds.get(index));
        Vector3Dd axis = b.subtract(a);
        double lengthSquared = axis.dotProduct(axis);
        double s = lengthSquared > 0 ? p.subtract(a).dotProduct(axis) / lengthSquared : 0;
        s = s < 0 ? 0 : s > 1 ? 1 : s;
        return p.subtract(a.add(axis.multiply(s)));
    }

    @Override
    public boolean isPickable()
    {
        return valid;
    }

    /**
    @param colors one per point when `colorPerVertex`, else one per
    polyline; empty for none
    @param pickRadius thickness of the lines for ray queries, positive
    */
    public PolylineSet(ArrayList<Vector3Dd> points, ArrayList<ArrayList<Integer> > polylines, ArrayList<ColorRgb> colors, boolean colorPerVertex, double pickRadius)
    {
        this.points = new ArrayList<Vector3Dd>(points);
        this.polylines = new ArrayList<ArrayList<Integer> >();
        for ( int i = 0; i < polylines.size(); i++ ) {
            this.polylines.add(new ArrayList<Integer>(polylines.get(i)));
        }
        this.colors = new ArrayList<ColorRgb>(colors);
        this.colorPerVertex = colorPerVertex;
        this.pickRadius = pickRadius;
        this.valid = isValid(points, polylines, colors, colorPerVertex, pickRadius);
        if ( !valid ) {
            return;
        }
        for ( int p = 0; p < polylines.size(); p++ ) {
            ArrayList<Integer> line = polylines.get(p);
            if ( line.size() == 1 ) {
                // A single point: a segment of no length, picked as a sphere
                segmentStarts.add(line.get(0));
                segmentEnds.add(line.get(0));
            }
            for ( int j = 0; j + 1 < line.size(); j++ ) {
                segmentStarts.add(line.get(j));
                segmentEnds.add(line.get(j + 1));
            }
            for ( int j = 0; j < line.size(); j++ ) {
                Vector3Dd v = points.get(line.get(j));
                Vector3Dd low = new Vector3Dd(v.x() - pickRadius, v.y() - pickRadius, v.z() - pickRadius);
                Vector3Dd high = new Vector3Dd(v.x() + pickRadius, v.y() + pickRadius, v.z() + pickRadius);
                boolean first = p == 0 && j == 0;
                minimum = first ? low : new Vector3Dd(Math.min(minimum.x(), low.x()),
                    Math.min(minimum.y(), low.y()), Math.min(minimum.z(), low.z()));
                maximum = first ? high : new Vector3Dd(Math.max(maximum.x(), high.x()),
                    Math.max(maximum.y(), high.y()), Math.max(maximum.z(), high.z()));
            }
        }
    }


    public ArrayList<Vector3Dd> getPoints()
    {
        return points;
    }

    public ArrayList<ArrayList<Integer> > getPolylines()
    {
        return polylines;
    }

    public ArrayList<ColorRgb> getColors()
    {
        return colors;
    }

    public boolean isColorPerVertex()
    {
        return colorPerVertex;
    }

    public double getPickRadius()
    {
        return pickRadius;
    }

    public int getSegmentCount()
    {
        return (int)segmentStarts.size();
    }

    /**
    @return false when an index is out of range, a polyline is empty, the
    colors do not match or the pick radius is not positive; then the set
    has no segments and its bounds are indeterminate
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
        return new PolylineSet(points, polylines, colors, colorPerVertex, pickRadius);
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public Calligraphic3DBuffer exportToCalligraphic3DBuffer()
    {
        /// OWN: returned to the caller.
        Calligraphic3DBuffer lines = new Calligraphic3DBuffer();
        for ( int i = 0; i < getSegmentCount(); i++ ) {
            if ( segmentStarts.get(i).intValue() != segmentEnds.get(i).intValue() ) {
                lines.add3DLine(points.get(segmentStarts.get(i)), points.get(segmentEnds.get(i)));
            }
        }
        return lines;
    }

    /**
    @return the wire boundary representation (see the class), owned by the
    caller, or nullptr when the set is not valid
    */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        if ( !valid ) {
            return null;
        }
        /// OWN: handed to `parentSolidRef`, returned to the caller.
        PolyhedralBoundedSolid solid = new PolyhedralBoundedSolid();
        int vertexId = 0;
        int faceId = 0;
        for ( int p = 0; p < polylines.size(); p++ ) {
            ArrayList<Integer> line = polylines.get(p);
            // Closed: 3 or more points and back to the first one
            boolean closed = line.size() >= 4 && line.get(0).intValue() == line.get(line.size() - 1).intValue();
            int corners = closed ? line.size() - 1 : line.size();
            int face = ++faceId;
            int first = ++vertexId;
            PolyhedralBoundedSolidEulerOperators.mvfs(solid, points.get(line.get(0)), first, face);
            for ( int j = 1; j < corners; j++ ) {
                vertexId++;
                PolyhedralBoundedSolidEulerOperators.smev(solid, face, vertexId - 1, vertexId,
                    points.get(line.get(j)));
            }
            if ( closed ) {
                PolyhedralBoundedSolidEulerOperators.smef(solid, face, vertexId, first, ++faceId);
            }
        }
        return solid;
    }
}
