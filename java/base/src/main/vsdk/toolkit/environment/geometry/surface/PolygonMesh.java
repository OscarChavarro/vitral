//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [HORM2006] Hormann Kai, Floater Michael S. "Mean value coordinates for  =
//=     arbitrary planar polygons", ACM Transactions on Graphics 25(4),     =
//=     2006.                                                               =

package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;
import java.util.HashMap;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayBoundary;
import vsdk.toolkit.environment.geometry.element.RayCrossing;
import vsdk.toolkit.environment.geometry.element.RayCrossingKind;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayCrossingSink;
import vsdk.toolkit.environment.geometry.element.RayCrossingSupport;
import vsdk.toolkit.environment.geometry.element.RayFirstHitStatus;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidMeshConstructions;

/**
A mesh of planar polygons with any number of sides, convex or not, as the
VRML 97 `IndexedFaceSet` gives them when its faces are not all triangles or
all quadrilaterals. The polygons are kept as they are: they are never split
into triangles.

Each face is a list of vertex indexes, counterclockwise seen from its front.
Optionally each vertex has a normal, a color and texture coordinates (an
empty list means none). The mesh also keeps three hints of its source:
- `convex`: every face is convex (queries do not depend on it);
- `solid`: only the front of the faces is meant to be seen (rays hit both
sides anyway);
- `creaseAngle`, in radians: where shading normals are smoothed when there
are no vertex normals. Not applied yet: without vertex normals the faces
are shaded flat.

A mesh is valid when every face has at least 3 vertices, every index refers
to a vertex, and every attribute list is empty or has one element per
vertex. An invalid mesh is not hit by rays and has indeterminate bounds.

It is a surface: it bounds no volume by itself, and takes part in CSG only
through its boundary representation (see `exportToPolyhedralBoundedSolid`).
The mesh is immutable.
*/
public class PolygonMesh extends Surface {
    private ArrayList<Vector3Dd> positions;

    private ArrayList<ArrayList<Integer> > faces;

    private ArrayList<Vector3Dd> normals;

    private ArrayList<ColorRgb> colors;

    private ArrayList<Vector2Dd> uvs;

    private boolean convex;

    private boolean solid;

    private double creaseAngle;

    private boolean valid;

    /**
    Unit normal of each face (Newell's), zero for a degenerate face
    */
    private ArrayList<Vector3Dd> faceNormals = new ArrayList<Vector3Dd>();

    private Vector3Dd minimum;

    private Vector3Dd maximum;

    private void computeDerivedData()
    {
        int n = positions.size();
        valid = (normals.size() == 0 || normals.size() == n) &&
            (colors.size() == 0 || colors.size() == n) &&
            (uvs.size() == 0 || uvs.size() == n);
        boolean first = true;
        for ( int f = 0; f < faces.size(); f++ ) {
            ArrayList<Integer> face = faces.get(f);
            // Newell's normal, right for any planar polygon, convex or not
            double nx = 0;
            double ny = 0;
            double nz = 0;
            boolean faceValid = face.size() >= 3;
            for ( int i = 0; faceValid && i < face.size(); i++ ) {
                int a = face.get(i);
                int b = face.get((i + 1) % face.size());
                if ( a < 0 || a >= n || b < 0 || b >= n ) {
                    faceValid = false;
                    break;
                }
                Vector3Dd p = positions.get(a);
                Vector3Dd q = positions.get(b);
                nx += (p.y() - q.y()) * (p.z() + q.z());
                ny += (p.z() - q.z()) * (p.x() + q.x());
                nz += (p.x() - q.x()) * (p.y() + q.y());
                if ( first ) {
                    minimum = p;
                    maximum = p;
                    first = false;
                }
                minimum = new Vector3Dd(Math.min(minimum.x(), p.x()),
                    Math.min(minimum.y(), p.y()), Math.min(minimum.z(), p.z()));
                maximum = new Vector3Dd(Math.max(maximum.x(), p.x()),
                    Math.max(maximum.y(), p.y()), Math.max(maximum.z(), p.z()));
            }
            valid = valid && faceValid;
            Vector3Dd normal = new Vector3Dd(nx, ny, nz);
            double length = normal.length();
            faceNormals.add(faceValid && length > 0 && Double.isFinite(length) ?
                normal.multiply(1.0 / length) : new Vector3Dd(0, 0, 0));
        }
    }

    /**
    Parameter of the hit of the ray with face `face`, edges and vertices
    included, if it is in [minT, maxT].
    */
    private boolean faceHit(int face, Ray ray, double minT, double maxT, double[] t)
    {
        Vector3Dd normal = faceNormals.get(face);
        double denominator = normal.dotProduct(ray.getDirection());
        // A ray on the plane of the face does not cross it
        if ( denominator == 0 || (normal.x() == 0 && normal.y() == 0 && normal.z() == 0) ) {
            return false;
        }
        Vector3Dd p0 = positions.get(faces.get(face).get(0));
        t[0] = normal.dotProduct(p0.subtract(ray.getOrigin())) / denominator;
        if ( !(t[0] >= minT && t[0] <= maxT) ) {
            return false;
        }
        return containsPoint(face, ray.getOrigin().add(ray.getDirection().multiply(t[0])));
    }

    /**
    @return true when `p`, on the plane of face `face`, is inside the face
    or on its border (crossing number test in the projection on the
    coordinate plane most parallel to the face)
    */
    private boolean containsPoint(int face, Vector3Dd p)
    {
        ArrayList<Integer> indexes = faces.get(face);
        Vector3Dd normal = faceNormals.get(face);
        // Coordinates on the plane most parallel to the face
        double ax = Math.abs(normal.x());
        double ay = Math.abs(normal.y());
        double az = Math.abs(normal.z());
        int dropped = ax >= ay && ax >= az ? 0 : ay >= az ? 1 : 2;
        double px = dropped == 0 ? p.y() : p.x();
        double py = dropped == 2 ? p.y() : p.z();
        double tolerance = VSDK.EPSILON * (1.0 + Math.abs(px) + Math.abs(py));
        boolean inside = false;
        int k = indexes.size();

        for ( int i = 0, j = k - 1; i < k; j = i++ ) {
            Vector3Dd a = positions.get(indexes.get(i));
            Vector3Dd b = positions.get(indexes.get(j));
            double xi = dropped == 0 ? a.y() : a.x();
            double yi = dropped == 2 ? a.y() : a.z();
            double xj = dropped == 0 ? b.y() : b.x();
            double yj = dropped == 2 ? b.y() : b.z();

            // On the edge: included, so neighbouring faces leave no gap
            double ex = xj - xi;
            double ey = yj - yi;
            double lengthSquared = ex * ex + ey * ey;
            double s = lengthSquared > 0 ? ((px - xi) * ex + (py - yi) * ey) / lengthSquared : 0;
            s = s < 0 ? 0 : s > 1 ? 1 : s;
            double dx = xi + s * ex - px;
            double dy = yi + s * ey - py;
            if ( dx * dx + dy * dy <= tolerance * tolerance ) {
                return true;
            }
            if ( (yi > py) != (yj > py) && px < ex * (py - yi) / ey + xi ) {
                inside = !inside;
            }
        }
        return inside;
    }

    /**
    Mean value coordinates of `p` on face `face` ([HORM2006]): one weight
    per vertex of the face, summing 1, also for concave faces.
    */
    private void meanValueWeights(int face, Vector3Dd p, ArrayList<Double> weights)
    {
        ArrayList<Integer> indexes = faces.get(face);
        Vector3Dd normal = faceNormals.get(face);
        int k = (int)indexes.size();
        ArrayList<Vector3Dd> s = new ArrayList<Vector3Dd>();
        ArrayList<Double> r = new ArrayList<Double>();
        ArrayList<Double> area = new ArrayList<Double>();
        ArrayList<Double> dot = new ArrayList<Double>();

        weights.clear();
        for ( int i = 0; i < k; i++ ) {
            weights.add(0.0);
            s.add(positions.get(indexes.get(i)).subtract(p));
            r.add(s.get(i).length());
        }
        for ( int i = 0; i < k; i++ ) {
            if ( r.get(i) == 0 ) {
                weights.set(i, 1.0);
                return;
            }
        }
        for ( int i = 0; i < k; i++ ) {
            int j = (i + 1) % k;
            area.add(s.get(i).crossProduct(s.get(j)).dotProduct(normal) / 2.0);
            dot.add(s.get(i).dotProduct(s.get(j)));
            // On the edge from vertex i to j: linear between both
            if ( area.get(i) == 0 && dot.get(i) < 0 ) {
                weights.set(i, r.get(j) / (r.get(i) + r.get(j)));
                weights.set(j, r.get(i) / (r.get(i) + r.get(j)));
                return;
            }
        }
        double total = 0;
        for ( int i = 0; i < k; i++ ) {
            int previous = (i + k - 1) % k;
            int next = (i + 1) % k;
            double w = 0;
            if ( area.get(previous) != 0 ) {
                w += (r.get(previous) - dot.get(previous) / r.get(i)) / area.get(previous);
            }
            if ( area.get(i) != 0 ) {
                w += (r.get(next) - dot.get(i) / r.get(i)) / area.get(i);
            }
            weights.set(i, w);
            total += w;
        }
        for ( int i = 0; i < k; i++ ) {
            weights.set(i, total != 0 ? weights.get(i) / total : 1.0 / k);
        }
    }

    /**
    Point, normal (interpolated from the vertex normals when there are any)
    and texture coordinates of the hit at `t` on face `face`.
    */
    /// BORROW: `hitRef`: valid during the call.
    private void fillDetail(Ray ray, double t, int face, boolean normalReversed, RayHit hitRef)
    {
        if ( hitRef == null || !hitRef.needsAnySurfaceData() ) {
            return;
        }
        hitRef.beginDetailEvaluation();
        Vector3Dd p = ray.getOrigin().add(ray.getDirection().multiply(t));
        if ( hitRef.needsPoint() ) {
            hitRef.setPoint(p);
            hitRef.markDetailAvailable(RayHit.DETAIL_POINT);
        }
        ArrayList<Double> weights = new ArrayList<Double>();
        boolean interpolate = (hitRef.needsNormal() && hasNormals()) ||
            (hitRef.needsTextureCoordinates() && hasUvs());
        if ( interpolate ) {
            meanValueWeights(face, p, weights);
        }
        ArrayList<Integer> indexes = faces.get(face);
        if ( hitRef.needsNormal() ) {
            Vector3Dd normal = faceNormals.get(face);
            if ( hasNormals() ) {
                Vector3Dd sum = new Vector3Dd(0, 0, 0);
                for ( int i = 0; i < indexes.size(); i++ ) {
                    sum = sum.add(normals.get(indexes.get(i)).multiply(weights.get(i)));
                }
                normal = sum.length() > 0 ? sum.normalized() : normal;
            }
            if ( normal.length() > 0 && Double.isFinite(normal.length()) ) {
                hitRef.setNormal(normalReversed ? normal.multiply(-1) : normal);
                hitRef.markDetailAvailable(RayHit.DETAIL_NORMAL);
            }
        }
        if ( hitRef.needsTextureCoordinates() && hasUvs() ) {
            double u = 0;
            double v = 0;
            for ( int i = 0; i < indexes.size(); i++ ) {
                u += uvs.get(indexes.get(i)).x() * weights.get(i);
                v += uvs.get(indexes.get(i)).y() * weights.get(i);
            }
            if ( Double.isFinite(u) && Double.isFinite(v) ) {
                hitRef.setU(u);
                hitRef.setV(v);
                hitRef.markDetailAvailable(RayHit.DETAIL_UV);
            }
        }
    }

    /**
    @return the status of a query that cannot be answered, or `Hit` when it
    can
    */
    private RayFirstHitStatus validateQuery(Ray ray, RayCrossingQuery query)
    {
        Vector3Dd p = ray.getOrigin();
        Vector3Dd d = ray.getDirection();
        if ( Double.isNaN(query.getMinT()) || Double.isNaN(query.getMaxT()) ||
             query.getMinT() > query.getMaxT() ||
             !Double.isFinite(query.getMinimumChordSquared()) ||
             query.getMinimumChordSquared() < 0 ||
             Double.isNaN(query.getMinimumExteriorApproach()) ||
             !Double.isFinite(p.x()) || !Double.isFinite(p.y()) ||
             !Double.isFinite(p.z()) || !Double.isFinite(d.x()) ||
             !Double.isFinite(d.y()) || !Double.isFinite(d.z()) ||
             (d.x() == 0 && d.y() == 0 && d.z() == 0) || !valid ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if ( query.getMinimumChordSquared() != 0 ||
             query.getMinimumExteriorApproach() != Double.NEGATIVE_INFINITY ) {
            return RayFirstHitStatus.Unsupported;
        }
        return RayFirstHitStatus.Hit;
    }

    /**
    The mesh as a closed polygon mesh: itself when every edge has a face on
    each side, else two sheets of opposite orientation joined at its border
    (see `exportToPolyhedralBoundedSolid`).
    @return false when the mesh is not an oriented 2-manifold
    */
    private boolean closedPolygonMesh(ArrayList<Vector3Dd> outPositions, ArrayList<ArrayList<Integer> > outFaces)
    {
        long n = positions.size();
        HashMap<Long, Integer> directed = new HashMap<Long, Integer>();

        for ( int f = 0; f < faces.size(); f++ ) {
            ArrayList<Integer> face = faces.get(f);
            for ( int i = 0; i < face.size(); i++ ) {
                int a = face.get(i);
                int b = face.get((i + 1) % face.size());
                // A repeated directed edge: two faces on one side, or a face
                // folded on itself
                if ( a == b || directed.containsKey(a * n + b) ) {
                    return false;
                }
                directed.put(a * n + b, (int)f);
            }
        }

        // The border: directed edges without their reverse
        ArrayList<Boolean> onBorder = new ArrayList<Boolean>();
        boolean closed = true;
        for ( int v = 0; v < n; v++ ) {
            onBorder.add(false);
        }
        for ( int f = 0; f < faces.size(); f++ ) {
            ArrayList<Integer> face = faces.get(f);
            for ( int i = 0; i < face.size(); i++ ) {
                int a = face.get(i);
                int b = face.get((i + 1) % face.size());
                if ( !directed.containsKey(b * n + a) ) {
                    onBorder.set(a, true);
                    onBorder.set(b, true);
                    closed = false;
                }
            }
        }
        outPositions.clear();
        outPositions.addAll(positions);
        outFaces.clear();
        for ( int f = 0; f < faces.size(); f++ ) {
            outFaces.add(new ArrayList<Integer>(faces.get(f)));
        }
        if ( closed ) {
            return true;
        }

        // The back sheet: its own copy of the inner vertices, and a middle
        // vertex on each chord
        ArrayList<Integer> back = new ArrayList<Integer>();
        for ( int v = 0; v < n; v++ ) {
            if ( onBorder.get(v) ) {
                back.add((int)v);
            }
            else {
                back.add((int)outPositions.size());
                outPositions.add(positions.get(v));
            }
        }
        HashMap<Long, Integer> middles = new HashMap<Long, Integer>();
        for ( int f = 0; f < faces.size(); f++ ) {
            ArrayList<Integer> face = faces.get(f);
            ArrayList<Integer> reversed = new ArrayList<Integer>();
            for ( int i = face.size() - 1; i >= 0; i-- ) {
                int a = face.get(i);
                int b = face.get((i + face.size() - 1) % face.size());
                reversed.add(back.get(a));
                boolean chord = onBorder.get(a) && onBorder.get(b) &&
                    directed.containsKey(a * n + b) && directed.containsKey(b * n + a);
                if ( chord ) {
                    long key = a < b ? a * n + b : b * n + a;
                    if ( !middles.containsKey(key) ) {
                        middles.put(key, (int)outPositions.size());
                        outPositions.add(positions.get(a).add(positions.get(b)).multiply(0.5));
                    }
                    reversed.add(middles.get(key));
                }
            }
            outFaces.add(reversed);
        }
        return true;
    }

    /**
    A mesh without vertex attributes, convex and solid false, crease angle 0
    (the defaults of VRML 97 are convex and solid true).
    */
    public PolygonMesh(ArrayList<Vector3Dd> positions, ArrayList<ArrayList<Integer> > faces)
    {
        this(positions, faces, new ArrayList<Vector3Dd>(),
        new ArrayList<ColorRgb>(), new ArrayList<Vector2Dd>(), false, false,
        0.0);
        
    }

    public PolygonMesh(ArrayList<Vector3Dd> positions, ArrayList<ArrayList<Integer> > faces, ArrayList<Vector3Dd> normals, ArrayList<ColorRgb> colors, ArrayList<Vector2Dd> uvs, boolean convex, boolean solid, double creaseAngle)
    {
        this.positions = new ArrayList<Vector3Dd>(positions);
        this.faces = new ArrayList<ArrayList<Integer> >();
        for ( int i = 0; i < faces.size(); i++ ) {
            this.faces.add(new ArrayList<Integer>(faces.get(i)));
        }
        this.normals = new ArrayList<Vector3Dd>(normals);
        this.colors = new ArrayList<ColorRgb>(colors);
        this.uvs = new ArrayList<Vector2Dd>(uvs);
        this.convex = convex;
        this.solid = solid;
        this.creaseAngle = creaseAngle;
        this.valid = false;
        computeDerivedData();
    }


    public int getVertexCount()
    {
        return (int)positions.size();
    }

    public int getFaceCount()
    {
        return (int)faces.size();
    }

    public Vector3Dd getPosition(int vertex)
    {
        return positions.get(vertex);
    }

    public ArrayList<Integer> getFace(int face)
    {
        return faces.get(face);
    }

    public boolean hasNormals()
    {
        return normals.size() > 0;
    }

    public boolean hasColors()
    {
        return colors.size() > 0;
    }

    public boolean hasUvs()
    {
        return uvs.size() > 0;
    }

    public Vector3Dd getNormal(int vertex)
    {
        return normals.get(vertex);
    }

    public ColorRgb getColor(int vertex)
    {
        return colors.get(vertex);
    }

    public Vector2Dd getUv(int vertex)
    {
        return uvs.get(vertex);
    }

    public boolean isConvex()
    {
        return convex;
    }

    public boolean isSolid()
    {
        return solid;
    }

    public double getCreaseAngle()
    {
        return creaseAngle;
    }

    public boolean isValid()
    {
        return valid;
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public Geometry copyGeometry()
    {
        return new PolygonMesh(positions, faces, normals, colors, uvs, convex,
            solid, creaseAngle);
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        RayHit local = new RayHit();
        RayFirstHitStatus status = queryFirstHit(inRay,
            new RayCrossingQuery(VSDK.EPSILON, Double.POSITIVE_INFINITY),
            outHitRef != null ? outHitRef : local);
        return status == RayFirstHitStatus.Hit;
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public void doExtraInformation(Ray inRay, double inT, RayHit outHitRef)
    {
        if ( outHitRef == null || !valid ) {
            return;
        }
        double[] t = {0};
        int face = getFaceNear(inRay, inT, t);
        if ( face >= 0 ) {
            fillDetail(inRay, t[0], face, false, outHitRef);
        }
    }

    /**
    The face that a ray crosses at a distance known up to its rounding.
    @param ray
    @param nearT the distance
    @param t its first element receives the exact distance of the face
    @return index of the face, or -1 when there is none there
    */
    public int getFaceNear(Ray ray, double nearT, double[] t)
    {
        if ( !valid ) {
            return -1;
        }
        // The distance has gone through the placement of a body, with its
        // rounding
        double tolerance = VSDK.EPSILON * Math.max(1.0, Math.abs(nearT));
        int best = -1;
        double[] faceT = {0};
        for ( int face = 0; face < (int)faces.size(); face++ ) {
            if ( faceHit(face, ray, nearT - tolerance, nearT + tolerance, faceT) &&
                 (best < 0 || Math.abs(faceT[0] - nearT) < Math.abs(t[0] - nearT)) ) {
                best = face;
                t[0] = faceT[0];
            }
        }
        return best;
    }

    /**
    Every hit with a face, in order of the parameter, `Unclassified` (the
    mesh has no interior), with the index of the face as surface index.
    */
    @Override
    public RayCrossingSupport emitRayCrossings(Ray ray, RayCrossingQuery query, RayCrossingSink sink)
    {
        RayFirstHitStatus status = validateQuery(ray, query);
        if ( status == RayFirstHitStatus.Unsupported ) {
            return RayCrossingSupport.Unsupported;
        }
        if ( status != RayFirstHitStatus.Hit ) {
            return RayCrossingSupport.InvalidInput;
        }
        ArrayList<Double> depths = new ArrayList<Double>();
        ArrayList<Integer> hitFaces = new ArrayList<Integer>();
        double[] t = {0};
        for ( int face = 0; face < (int)faces.size(); face++ ) {
            if ( !faceHit(face, ray, query.getMinT(), query.getMaxT(), t) ) {
                continue;
            }
            if ( !Double.isFinite(t[0]) ) {
                return RayCrossingSupport.Indeterminate;
            }
            int at = 0;
            while ( at < depths.size() && depths.get(at) <= t[0] ) {
                at++;
            }
            depths.add(at, t[0]);
            hitFaces.add(at, face);
        }
        for ( int i = 0; i < depths.size(); i++ ) {
            RayCrossing event = new RayCrossing(depths.get(i), this, RayCrossingKind.Unclassified);
            event.setSurfaceIndex(hitFaces.get(i));
            sink.crossing(event);
        }
        return RayCrossingSupport.Supported;
    }

    /// BORROW: `resultRef`, `boundaryRef`: valid during the call.
    @Override
    public RayFirstHitStatus queryFirstHit(Ray ray, RayCrossingQuery query, RayHit resultRef, RayBoundary boundaryRef)
    {
        if ( resultRef != null ) {
            resultRef.clear();
        }
        if ( boundaryRef != null ) {
            boundaryRef.assign(new RayBoundary());
        }
        RayFirstHitStatus status = validateQuery(ray, query);
        if ( status != RayFirstHitStatus.Hit ) {
            return status;
        }
        int best = -1;
        double bestT = 0;
        double[] t = {0};
        for ( int face = 0; face < (int)faces.size(); face++ ) {
            if ( faceHit(face, ray, query.getMinT(), query.getMaxT(), t) &&
                 (best < 0 || t[0] < bestT) ) {
                best = face;
                bestT = t[0];
            }
        }
        if ( best < 0 ) {
            return RayFirstHitStatus.Miss;
        }
        if ( !Double.isFinite(bestT) ) {
            return RayFirstHitStatus.Indeterminate;
        }
        if ( boundaryRef != null ) {
            boundaryRef.assign(new RayBoundary(bestT, this, false, best));
        }
        if ( resultRef != null ) {
            resultRef.setHitDistance(bestT);
            if ( resultRef.shouldStoreRay() ) {
                resultRef.setRay(ray.withT(bestT));
            }
            fillDetail(ray, bestT, best, false, resultRef);
        }
        return RayFirstHitStatus.Hit;
    }

    /// BORROW: `hitRef`: valid during the call.
    @Override
    public RayFirstHitStatus querySurfaceDetail(Ray ray, RayBoundary boundary, RayHit hitRef)
    {
        if ( hitRef != null ) {
            hitRef.clear();
        }
        if ( hitRef == null || boundary.getGeometry() != this ||
             boundary.getSurfaceIndex() < 0 || boundary.getSurfaceIndex() >= faces.size() ||
             !Double.isFinite(boundary.getT()) ) {
            return RayFirstHitStatus.InvalidInput;
        }
        if ( boundary.getInstanceCount() != 0 ) {
            return RayFirstHitStatus.Unsupported;
        }
        RayFirstHitStatus status = validateQuery(ray,
            new RayCrossingQuery(boundary.getT(), boundary.getT()));
        if ( status != RayFirstHitStatus.Hit ) {
            return status;
        }
        int face = (int)boundary.getSurfaceIndex();
        double[] t = {0};
        if ( !faceHit(face, ray, boundary.getT(), boundary.getT(), t) ) {
            return RayFirstHitStatus.Miss;
        }
        hitRef.setHitDistance(t[0]);
        if ( hitRef.shouldStoreRay() ) {
            hitRef.setRay(ray.withT(t[0]));
        }
        fillDetail(ray, t[0], face, boundary.isNormalReversed(), hitRef);
        return RayFirstHitStatus.Hit;
    }

    /** Bounds of the vertices used by the faces. */
    @Override
    public void getBounds(GeometryBounds result)
    {
        if ( !valid ) {
            result.setIndeterminate();
        }
        else if ( faces.size() == 0 ) {
            result.setEmpty();
        }
        else if ( !result.setFinite(minimum, maximum) ) {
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

    /**
    Boundary representation of the mesh, built by
    `PolyhedralBoundedSolidMeshConstructions` with the same polygons:
    - When every edge has a face on each side (a closed mesh) it is the
    solid it bounds, one shell per connected part.
    - Otherwise it is a lamina ([MANT1988] 12.2): the faces as they are
    (the front sheet) plus their copies reversed (the back sheet), on
    the same places. Both sheets share the vertices on the border of the
    mesh, where they are joined, and the back sheet has its own copy of
    the other vertices. An edge between two border vertices that is not
    on the border (a chord) cannot be in both sheets: on the back sheet
    it is split at its middle by a new vertex.
    The faces must be planar.
    @return a new solid, owned by the caller, or nullptr when the mesh is
    not valid, has no faces or is not an oriented 2-manifold (with or
    without border)
    */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        if ( !valid || faces.size() == 0 ) {
            return null;
        }
        ArrayList<Vector3Dd> meshPositions = new ArrayList<Vector3Dd>();
        ArrayList<ArrayList<Integer> > meshFaces = new ArrayList<ArrayList<Integer> >();
        if ( !closedPolygonMesh(meshPositions, meshFaces) ) {
            return null;
        }
        ArrayList<int[]> faceArrays = new ArrayList<int[]>();
        for ( int f = 0; f < meshFaces.size(); f++ ) {
            int[] face = new int[meshFaces.get(f).size()];
            for ( int i = 0; i < face.length; i++ ) {
                face[i] = meshFaces.get(f).get(i);
            }
            faceArrays.add(face);
        }
        try {
            return PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(
                meshPositions, faceArrays);
        }
        catch (IllegalArgumentException e) {
            return null;
        }
        catch (IllegalStateException e) {
            return null;
        }
    }
}
