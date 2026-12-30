package vsdk.toolkit.environment.geometry.surface;

import java.util.ArrayList;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;

/**
A cross section swept along a spine, as the VRML 97 `Extrusion` (6.18).

At each spine point i the cross section, a polyline in the XZ plane, is
scaled by scale i (x and z), rotated by orientation i (an axis and an
angle), and placed in the spine-aligned cross-section plane (SCP) of the
point:
- Y follows the spine: s(i + 1) - s(i - 1), or the first or last segment
at the ends of an open spine. A spine is closed when its first and last
points are the same; then both ends use s(1) - s(n - 2).
- Z is (s(i + 1) - s(i)) x (s(i - 1) - s(i)), the end points of an open
spine take the Z of their neighbour, a point where the spine is
straight takes the previous Z, and a Z opposite to the previous one is
reversed. Z is then made orthogonal to Y.
- X is Y x Z.
- On a straight spine, the SCP is the rotation of +Y to the direction of
the spine applied to the XYZ axes.

Consecutive cross sections are joined by quadrilaterals, each one the two
triangles split along its diagonal from (i, k) to (i + 1, k + 1), so the
surface is exact also when they are not planar. Optional caps close the
first (`beginCap`) and last (`endCap`) cross section with a polygon, which
may be concave; a closed cross section (first point = last) leaves out its
repeated point. With `ccw` true, the front of the faces looks out of a
counterclockwise cross section (seen from +Y) and the caps look along -Y
and +Y of their SCP.

Texture coordinates follow VRML: on the side, s goes from 0 to 1 along the
cross section and t along the spine, both by length; on the caps, the
bounding square of the cross section maps to [0, 1]. `convex`, `solid` and
`creaseAngle` (radians, not applied: the faces are shaded flat) are kept.

The surface indexes of a hit are: the side triangles, 2 per quadrilateral,
cross section by cross section; then the begin cap and the end cap.

The boundary representation joins the vertices of a closed cross section
and, when its first and last cross sections are on the same places, of a
closed spine: a closed spine and cross section, or an open spine with both
caps on a closed cross section, export a solid. VRML makes the caps also
on a closed spine; when joined, both caps are on the same place looking to
opposite sides, and the boundary representation leaves the pair out (the
surface keeps them for ray queries). The surface is immutable.
*/
public class ExtrusionSurface extends PolygonalSurface {
    private ArrayList<Vector2Dd> crossSection;

    private ArrayList<Vector3Dd> spine;

    private ArrayList<Vector2Dd> scales;

    private ArrayList<Vector3Dd> orientationAxes;

    private ArrayList<Double> orientationAngles;

    private boolean beginCap;

    private boolean endCap;

    private boolean ccw;

    private boolean convex;

    private boolean solid;

    private double creaseAngle;

    /**
    Points of every cross section, n x m, cross section by cross section.
    */
    private static ArrayList<Vector3Dd> computePoints(ArrayList<Vector2Dd> crossSection, ArrayList<Vector3Dd> spine, ArrayList<Vector2Dd> scales, ArrayList<Vector3Dd> orientationAxes, ArrayList<Double> orientationAngles)
    {
        ArrayList<Vector3Dd> xs = new ArrayList<Vector3Dd>();
        ArrayList<Vector3Dd> ys = new ArrayList<Vector3Dd>();
        ArrayList<Vector3Dd> zs = new ArrayList<Vector3Dd>();
        ArrayList<Vector3Dd> points = new ArrayList<Vector3Dd>();
        computeFrames(spine, xs, ys, zs);
        int rotations = orientationAxes.size() < orientationAngles.size() ?
            orientationAxes.size() : orientationAngles.size();

        for ( int i = 0; i < spine.size(); i++ ) {
            // One value for all the spine, or one per point (the last one for
            // the points beyond a shorter list)
            Vector2Dd scale = scales.size() == 0 ? new Vector2Dd(1, 1) :
                scales.get(i < scales.size() ? i : scales.size() - 1);
            Matrix4x4d rotation = new Matrix4x4d();
            if ( rotations > 0 ) {
                int r = i < rotations ? i : rotations - 1;
                Vector3Dd axis = orientationAxes.get(r);
                if ( axis.length() > 0 ) {
                    rotation = rotation.axisRotation(orientationAngles.get(r), axis.normalized());
                }
            }
            for ( int k = 0; k < crossSection.size(); k++ ) {
                Vector2Dd c = crossSection.get(k);
                Vector3Dd q = rotation.multiply(new Vector3Dd(scale.x() * c.x(), 0, scale.y() * c.y()));
                points.add(spine.get(i).add(xs.get(i).multiply(q.x()))
                    .add(ys.get(i).multiply(q.y())).add(zs.get(i).multiply(q.z())));
            }
        }
        return points;
    }

    /** The X, Y and Z axes of the SCP at each spine point. */
    private static void computeFrames(ArrayList<Vector3Dd> spine, ArrayList<Vector3Dd> xs, ArrayList<Vector3Dd> ys, ArrayList<Vector3Dd> zs)
    {
        int n = (int)spine.size();
        boolean closed = isClosed(spine);
        xs.clear();
        ys.clear();
        zs.clear();

        //- Y: the direction of the spine, from a neighbour where it is null ----
        int firstY = -1;
        for ( int i = 0; i < n; i++ ) {
            Vector3Dd y = new Vector3Dd();
            if ( n < 2 ) {
                y = new Vector3Dd(0, 0, 0);
            } else if ( closed && (i == 0 || i == n - 1) ) {
                y = spine.get(1).subtract(spine.get(n - 2));
            } else if ( i == 0 ) {
                y = spine.get(1).subtract(spine.get(0));
            } else if ( i == n - 1 ) {
                y = spine.get(n - 1).subtract(spine.get(n - 2));
            } else {
                y = spine.get(i + 1).subtract(spine.get(i - 1));
            }
            if ( y.length() > 0 && firstY < 0 ) {
                firstY = i;
            }
            ys.add(y);
        }
        if ( firstY < 0 ) {
            // Every spine point at the same place: the axes of the space
            for ( int i = 0; i < n; i++ ) {
                xs.add(new Vector3Dd(1, 0, 0));
                ys.set(i, new Vector3Dd(0, 1, 0));
                zs.add(new Vector3Dd(0, 0, 1));
            }
            return;
        }
        Vector3Dd last = ys.get(firstY);
        for ( int i = 0; i < n; i++ ) {
            if ( ys.get(i).length() > 0 ) {
                last = ys.get(i);
            }
            ys.set(i, last.normalized());
        }

        //- Z: normal of the plane of the spine at each point -----------------
        for ( int i = 0; i < n; i++ ) {
            Vector3Dd z = new Vector3Dd(0, 0, 0);
            if ( closed && (i == 0 || i == n - 1) ) {
                z = spine.get(1).subtract(spine.get(0)).crossProduct(
                    spine.get(n - 2).subtract(spine.get(0)));
            } else if ( i > 0 && i < n - 1 ) {
                z = spine.get(i + 1).subtract(spine.get(i)).crossProduct(
                    spine.get(i - 1).subtract(spine.get(i)));
            }
            zs.add(z);
        }
        if ( !closed && n > 2 ) {
            zs.set(0, zs.get(1));
            zs.set(n - 1, zs.get(n - 2));
        }
        int firstZ = -1;
        for ( int i = 0; i < n && firstZ < 0; i++ ) {
            if ( zs.get(i).length() > 0 ) {
                firstZ = i;
            }
        }

        if ( firstZ < 0 ) {
            // A straight spine: +Y rotated to its direction
            Vector3Dd d = ys.get(firstY);
            Vector3Dd axis = new Vector3Dd(0, 1, 0).crossProduct(d);
            Matrix4x4d r = new Matrix4x4d();
            if ( axis.length() > 0 ) {
                double cosine = d.y() < -1 ? -1 : d.y() > 1 ? 1 : d.y();
                r = r.axisRotation(Math.acos(cosine), axis.normalized());
            } else if ( d.y() < 0 ) {
                r = r.axisRotation(Math.PI, new Vector3Dd(1, 0, 0));
            }
            Vector3Dd x = r.multiply(new Vector3Dd(1, 0, 0));
            Vector3Dd y = r.multiply(new Vector3Dd(0, 1, 0));
            Vector3Dd z = r.multiply(new Vector3Dd(0, 0, 1));
            for ( int i = 0; i < n; i++ ) {
                xs.add(x);
                ys.set(i, y);
                zs.set(i, z);
            }
            return;
        }

        Vector3Dd previous = zs.get(firstZ);
        for ( int i = 0; i < n; i++ ) {
            Vector3Dd z = zs.get(i);
            if ( !(z.length() > 0) ) {
                z = previous;
            } else if ( z.dotProduct(previous) < 0 ) {
                z = z.multiply(-1);
            }
            previous = z;
            // Orthogonal to Y; it already is where the spine bends
            Vector3Dd y = ys.get(i);
            Vector3Dd orthogonal = z.subtract(y.multiply(z.dotProduct(y)));
            if ( orthogonal.length() > 0 ) {
                z = orthogonal;
            }
            z = z.normalized();
            zs.set(i, z);
            xs.add(y.crossProduct(z));
        }
    }

    private static boolean isClosed(ArrayList<Vector3Dd> spine)
    {
        if ( spine.size() < 3 ) {
            return false;
        }
        Vector3Dd first = spine.get(0);
        Vector3Dd last = spine.get(spine.size() - 1);
        return first.x() == last.x() && first.y() == last.y() && first.z() == last.z();
    }

    // C++ port note: an overload of isClosed there; both have the same
    // erasure here
    private static boolean isClosedSection(ArrayList<Vector2Dd> crossSection)
    {
        if ( crossSection.size() < 3 ) {
            return false;
        }
        Vector2Dd first = crossSection.get(0);
        Vector2Dd last = crossSection.get(crossSection.size() - 1);
        return first.x() == last.x() && first.y() == last.y();
    }

    /**
    Vertex index map: each point (i, k) of the grid to its vertex. With
    `welded` the repeated points of a closed cross section and of a closed
    spine (when on the same places) share a vertex.
    */
    private static ArrayList<Integer> vertexMap(ArrayList<Vector3Dd> points, int n, int m, boolean welded, boolean closedSpine, boolean closedSection)
    {
        ArrayList<Integer> map = new ArrayList<Integer>();
        boolean weldSection = welded && closedSection;
        boolean weldSpine = welded && closedSpine && n > 1;
        for ( int k = 0; weldSpine && k < m; k++ ) {
            Vector3Dd a = points.get(k);
            Vector3Dd b = points.get((n - 1) * m + k);
            weldSpine = a.subtract(b).length() <= 1.0e-9 * (1.0 + a.length());
        }
        int columns = weldSection ? m - 1 : m;
        for ( int i = 0; i < n; i++ ) {
            for ( int k = 0; k < m; k++ ) {
                int row = weldSpine && i == n - 1 ? 0 : i;
                int column = weldSection && k == m - 1 ? 0 : k;
                map.add(welded ? row * columns + column : i * m + k);
            }
        }
        return map;
    }

    /**
    Side triangles and caps over the grid points, through `map`.
    */
    private static ArrayList<ArrayList<Integer> > buildFaces(int n, int m, ArrayList<Integer> map, ArrayList<Integer> capMap, boolean closedSection, boolean beginCap, boolean endCap, boolean ccw)
    {
        ArrayList<ArrayList<Integer> > faces = new ArrayList<ArrayList<Integer> >();
        for ( int i = 0; i + 1 < n; i++ ) {
            for ( int k = 0; k + 1 < m; k++ ) {
                // a, b, c, d looks out of a counterclockwise cross section
                int a = map.get(i * m + k);
                int b = map.get(i * m + k + 1);
                int c = map.get((i + 1) * m + k + 1);
                int d = map.get((i + 1) * m + k);
                int[] first = { a, b, c };
                int[] second = { a, c, d };
                ArrayList<Integer> t1 = new ArrayList<Integer>();
                ArrayList<Integer> t2 = new ArrayList<Integer>();
                for ( int j = 0; j < 3; j++ ) {
                    t1.add(ccw ? first[j] : first[2 - j]);
                    t2.add(ccw ? second[j] : second[2 - j]);
                }
                faces.add(t1);
                faces.add(t2);
            }
        }
        int capSize = closedSection ? m - 1 : m;
        if ( n < 1 || capSize < 3 ) {
            return faces;
        }
        // In cross section order a cap looks along +Y of its SCP
        for ( int cap = 0; cap < 2; cap++ ) {
            if ( (cap == 0 && !beginCap) || (cap == 1 && !endCap) ) {
                continue;
            }
            boolean alongY = (cap == 1) == ccw;
            ArrayList<Integer> polygon = new ArrayList<Integer>();
            for ( int j = 0; j < capSize; j++ ) {
                int k = alongY ? j : capSize - 1 - j;
                polygon.add(capMap.get(cap * capSize + k));
            }
            faces.add(polygon);
        }
        return faces;
    }

    private static PolygonMesh buildMesh(ArrayList<Vector2Dd> crossSection, ArrayList<Vector3Dd> spine, ArrayList<Vector2Dd> scales, ArrayList<Vector3Dd> orientationAxes, ArrayList<Double> orientationAngles, boolean beginCap, boolean endCap, boolean ccw, boolean convex)
    {
        ArrayList<Vector3Dd> positions = computePoints(crossSection, spine,
            scales, orientationAxes, orientationAngles);
        int n = (int)spine.size();
        int m = (int)crossSection.size();
        boolean closedSection = isClosedSection(crossSection);
        ArrayList<Integer> map = vertexMap(positions, n, m, false, false, false);

        //- Side texture coordinates, by length -----------------------------------
        ArrayList<Double> s = new ArrayList<Double>();
        ArrayList<Double> t = new ArrayList<Double>();
        s.add(0.0);
        t.add(0.0);
        for ( int k = 1; k < m; k++ ) {
            s.add(s.get(k - 1) + crossSection.get(k).subtract(crossSection.get(k - 1)).length());
        }
        for ( int i = 1; i < n; i++ ) {
            t.add(t.get(i - 1) + spine.get(i).subtract(spine.get(i - 1)).length());
        }
        ArrayList<Vector2Dd> uvs = new ArrayList<Vector2Dd>();
        for ( int i = 0; i < n; i++ ) {
            for ( int k = 0; k < m; k++ ) {
                double sk = s.get(m - 1) > 0 ? s.get(k) / s.get(m - 1) : 0;
                double ti = t.get(n - 1) > 0 ? t.get(i) / t.get(n - 1) : 0;
                uvs.add(new Vector2Dd(sk, ti));
            }
        }

        //- Caps: their own vertices, mapped from the bounding square ---------------
        ArrayList<Integer> capMap = new ArrayList<Integer>();
        int capSize = closedSection ? m - 1 : m;
        if ( n > 0 && capSize >= 3 ) {
            double minX = crossSection.get(0).x();
            double minZ = crossSection.get(0).y();
            double maxX = minX;
            double maxZ = minZ;
            for ( int k = 0; k < capSize; k++ ) {
                minX = Math.min(minX, crossSection.get(k).x());
                maxX = Math.max(maxX, crossSection.get(k).x());
                minZ = Math.min(minZ, crossSection.get(k).y());
                maxZ = Math.max(maxZ, crossSection.get(k).y());
            }
            double size = Math.max(maxX - minX, maxZ - minZ);
            size = size > 0 ? size : 1.0;
            for ( int cap = 0; cap < 2; cap++ ) {
                int row = cap == 0 ? 0 : n - 1;
                for ( int k = 0; k < capSize; k++ ) {
                    capMap.add((int)positions.size());
                    positions.add(positions.get(row * m + k));
                    uvs.add(new Vector2Dd((crossSection.get(k).x() - minX) / size,
                        (crossSection.get(k).y() - minZ) / size));
                }
            }
        }
        ArrayList<ArrayList<Integer> > faces = buildFaces(n, m, map,
            capMap, closedSection, beginCap, endCap, ccw);
        return new PolygonMesh(positions, faces, new ArrayList<Vector3Dd>(),
            new ArrayList<ColorRgb>(), uvs, convex, false, 0.0);
    }

    /**
    `scales` and `orientations` give one value for all the spine, or one
    per spine point; empty means 1 1 and no rotation. The defaults of VRML
    97 are a unit square [1 1, 1 -1, -1 -1, -1 1, 1 1] along the spine
    [0 0 0, 0 1 0], with both caps, `ccw`, `convex` and `solid` true and
    crease angle 0.
    */
    public ExtrusionSurface(ArrayList<Vector2Dd> crossSection, ArrayList<Vector3Dd> spine, ArrayList<Vector2Dd> scales, ArrayList<Vector3Dd> orientationAxes, ArrayList<Double> orientationAngles, boolean beginCap, boolean endCap, boolean ccw, boolean convex, boolean solid, double creaseAngle)
    {
        super(buildMesh(crossSection, spine, scales, orientationAxes,
        orientationAngles, beginCap, endCap, ccw, convex));
        this.crossSection = new ArrayList<Vector2Dd>(crossSection);
        this.spine = new ArrayList<Vector3Dd>(spine);
        this.scales = new ArrayList<Vector2Dd>(scales);
        this.orientationAxes = new ArrayList<Vector3Dd>(orientationAxes);
        this.orientationAngles = new ArrayList<Double>(orientationAngles);
        this.beginCap = beginCap;
        this.endCap = endCap;
        this.ccw = ccw;
        this.convex = convex;
        this.solid = solid;
        this.creaseAngle = creaseAngle;
        
    }


    public ArrayList<Vector2Dd> getCrossSection()
    {
        return crossSection;
    }

    public ArrayList<Vector3Dd> getSpine()
    {
        return spine;
    }

    public ArrayList<Vector2Dd> getScales()
    {
        return scales;
    }

    public ArrayList<Vector3Dd> getOrientationAxes()
    {
        return orientationAxes;
    }

    public ArrayList<Double> getOrientationAngles()
    {
        return orientationAngles;
    }

    public boolean hasBeginCap()
    {
        return beginCap;
    }

    public boolean hasEndCap()
    {
        return endCap;
    }

    public boolean isCcw()
    {
        return ccw;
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

    /// OWN (return): new object; the caller holds it.
    @Override
    public Geometry copyGeometry()
    {
        return new ExtrusionSurface(crossSection, spine, scales, orientationAxes,
            orientationAngles, beginCap, endCap, ccw, convex, solid, creaseAngle);
    }

    /**
    @return the boundary representation, with the repeated points joined
    (see the class), owned by the caller, or nullptr when the faces are
    degenerate or do not make an oriented 2-manifold
    */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    @Override
    public PolyhedralBoundedSolid exportToPolyhedralBoundedSolid()
    {
        ArrayList<Vector3Dd> points = computePoints(crossSection, spine,
            scales, orientationAxes, orientationAngles);
        int n = (int)spine.size();
        int m = (int)crossSection.size();
        boolean closedSection = isClosedSection(crossSection);
        ArrayList<Integer> map = vertexMap(points, n, m, true, isClosed(spine),
            closedSection);
        int count = 0;
        for ( int v = 0; v < map.size(); v++ ) {
            count = map.get(v) + 1 > count ? map.get(v) + 1 : count;
        }
        ArrayList<Vector3Dd> positions = new ArrayList<Vector3Dd>();
        ArrayList<Boolean> filled = new ArrayList<Boolean>();
        for ( int v = 0; v < count; v++ ) {
            positions.add(new Vector3Dd());
            filled.add(false);
        }
        for ( int v = 0; v < map.size(); v++ ) {
            if ( !filled.get(map.get(v)) ) {
                positions.set(map.get(v), points.get(v));
                filled.set(map.get(v), true);
            }
        }
        // The caps share the vertices of the first and last cross sections
        ArrayList<Integer> capMap = new ArrayList<Integer>();
        int capSize = closedSection ? m - 1 : m;
        for ( int cap = 0; n > 0 && cap < 2; cap++ ) {
            for ( int k = 0; k < capSize; k++ ) {
                capMap.add(map.get((cap == 0 ? 0 : n - 1) * m + k));
            }
        }
        // On a joined closed spine both caps are on the same place, looking to
        // opposite sides: they cancel out
        boolean joinedSpine = n > 1 && map.get((n - 1) * m).intValue() == map.get(0).intValue();
        boolean caps = !(joinedSpine && beginCap && endCap);
        PolygonMesh welded = new PolygonMesh(positions, buildFaces(n, m, map, capMap, closedSection, caps && beginCap, caps && endCap, ccw));
        return welded.exportToPolyhedralBoundedSolid();
    }
}
