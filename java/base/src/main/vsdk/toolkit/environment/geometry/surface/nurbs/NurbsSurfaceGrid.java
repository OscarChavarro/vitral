package vsdk.toolkit.environment.geometry.surface.nurbs;

import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;

import vsdk.toolkit.common.dataStructures.RangedArrayOfDoubles;
import vsdk.toolkit.common.dataStructures.RangedArrayOfInts;
import vsdk.toolkit.environment.geometry.surface.PolygonMesh;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
 * Points and normals of a complete NURBS surface on lines of constant u and v,
 * as close as its curvature needs (see `SurfaceGridSampler`). It is what the
 * surface is drawn with, and the vertices of its boundary representation.
 *
 * It keeps nothing of the surface.
 */
public class NurbsSurfaceGrid
{
    /** Largest angle that the normal turns between two lines, in radians: 10 degrees. */
    public static final double ANGULAR_DEFLECTION = 0.17453292519943295;
    /** Largest distance to the surface, as a fraction of the diagonal of its box. */
    public static final double RELATIVE_DEFLECTION = 0.002;

    /** Distance between points on the same place, as a fraction of the diagonal of the box. */
    private static final double RELATIVE_COINCIDENCE = 1.0e-9;

    private final List<Double> uParameters;
    private final List<Double> vParameters;
    private final ArrayList<Vector3Dd> points = new ArrayList<>();
    private final ArrayList<Vector3Dd> normals = new ArrayList<>();
    /** Points closer than this are on the same place. */
    private final double coincidenceDistance;

    /** With ANGULAR_DEFLECTION and RELATIVE_DEFLECTION. */
    public NurbsSurfaceGrid(NurbsSurface surface)
    {
        this(surface, ANGULAR_DEFLECTION, RELATIVE_DEFLECTION);
    }

    /**
     * @param angularDeflection largest angle that the normal turns between two lines, in radians
     * @param relativeDeflection largest distance to the surface, as a fraction of the diagonal of its box
     * @throws IllegalArgumentException if a deflection is not positive
     */
    public NurbsSurfaceGrid(NurbsSurface surface, double angularDeflection, double relativeDeflection)
    {
        if (!(angularDeflection > 0.0) || !(relativeDeflection > 0.0)) {
            throw new IllegalArgumentException("NurbsSurfaceGrid: the deflections must be positive");
        }
        double[] minMax = surface.getMinMax();
        double size = new Vector3Dd(minMax[3] - minMax[0], minMax[4] - minMax[1], minMax[5] - minMax[2]).length();
        coincidenceDistance = RELATIVE_COINCIDENCE * size;

        double[] uFirst = new double[1];
        double[] uLast = new double[1];
        double[] vFirst = new double[1];
        double[] vLast = new double[1];
        surface.computeBounds(uFirst, uLast, vFirst, vLast);
        SurfaceGridSampler sampler = new SurfaceGridSampler(surface, angularDeflection, relativeDeflection * size);
        sampler.setRange(uFirst[0], uLast[0], vFirst[0], vLast[0]);
        sampler.divide(findCorners(surface.getUKnots(), surface.getUMultiplicities(), surface.getUDegree()),
            findCorners(surface.getVKnots(), surface.getVMultiplicities(), surface.getVDegree()));
        sampler.refineCells();

        uParameters = List.copyOf(sampler.getULines());
        vParameters = List.copyOf(sampler.getVLines());
        for (double u : uParameters) {
            for (double v : vParameters) {
                points.add(surface.evaluatePoint(u, v));
                normals.add(sampler.evaluateNormal(u, v));
            }
        }
    }

    /** Lines of constant u, at least 2. */
    public int getUCount()
    {
        return uParameters.size();
    }

    /** Lines of constant v, at least 2. */
    public int getVCount()
    {
        return vParameters.size();
    }

    public double getUParameter(int uIndex)
    {
        return uParameters.get(uIndex);
    }

    public double getVParameter(int vIndex)
    {
        return vParameters.get(vIndex);
    }

    public Vector3Dd getPoint(int uIndex, int vIndex)
    {
        return points.get(indexOf(uIndex, vIndex));
    }

    /** Unit normal, in the direction of the derivative in u by the one in v. */
    public Vector3Dd getNormal(int uIndex, int vIndex)
    {
        return normals.get(indexOf(uIndex, vIndex));
    }

    /**
     * Builds the boundary representation of the surface, with two triangles per
     * cell. Points of opposite borders on the same place are one vertex, and so
     * are all the ones of a border that is a point (the pole of a sphere):
     * - A surface without border (a sphere, a torus) is a solid, with its
     *   faces counterclockwise from the exterior.
     * - Any other one is a lamina: two sheets on the same place joined at the
     *   border, as in `PolygonMesh.exportToPolyhedralBoundedSolid`.
     * @return a new solid, or null if the triangles do not make an oriented
     * 2-manifold (a surface that is a line, or folded on itself)
     */
    /// OWN (return): new solid, null when it can not be built; the caller holds it.
    public PolyhedralBoundedSolid createPolyhedralBoundedSolid()
    {
        ArrayList<Vector3Dd> positions = new ArrayList<>();
        int[] vertices = assignVertices(positions);

        ArrayList<ArrayList<Integer>> faces = new ArrayList<>();
        for (int i = 0; i + 1 < getUCount(); i++) {
            for (int j = 0; j + 1 < getVCount(); j++) {
                int origin = vertices[indexOf(i, j)];
                int opposite = vertices[indexOf(i + 1, j + 1)];
                addTriangle(faces, origin, vertices[indexOf(i + 1, j)], opposite);
                addTriangle(faces, origin, opposite, vertices[indexOf(i, j + 1)]);
            }
        }
        if (faces.isEmpty()) {
            return null;
        }
        if (!hasBorder(faces, positions.size()) && calculateVolume(positions, faces) < 0.0) {
            for (ArrayList<Integer> face : faces) {
                face.set(1, face.set(2, face.get(1)));
            }
        }
        return new PolygonMesh(positions, faces).exportToPolyhedralBoundedSolid();
    }

    private int indexOf(int uIndex, int vIndex)
    {
        return uIndex * vParameters.size() + vIndex;
    }

    /** Returns the knots where the first derivative may not be continuous. */
    private static List<Double> findCorners(RangedArrayOfDoubles knots, RangedArrayOfInts multiplicities, int degree)
    {
        List<Double> result = new ArrayList<>();
        for (int i = knots.getLower(); i <= knots.getUpper(); i++) {
            if (multiplicities.getValue(i) >= degree) {
                result.add(knots.getValue(i));
            }
        }
        return result;
    }

    /** Returns true if all the points of a line of the grid are on the same place. */
    private boolean isLineCollapsed(boolean constantU, int lineIndex)
    {
        int count = constantU ? getVCount() : getUCount();
        Vector3Dd first = constantU ? getPoint(lineIndex, 0) : getPoint(0, lineIndex);
        for (int k = 1; k < count; k++) {
            Vector3Dd point = constantU ? getPoint(lineIndex, k) : getPoint(k, lineIndex);
            if (point.distance(first) > coincidenceDistance) {
                return false;
            }
        }
        return true;
    }

    /** Returns true if the first line and the last one are on the same place. */
    private boolean areBordersJoined(boolean constantU)
    {
        int count = constantU ? getVCount() : getUCount();
        for (int k = 0; k < count; k++) {
            Vector3Dd first = constantU ? getPoint(0, k) : getPoint(k, 0);
            Vector3Dd last = constantU ? getPoint(getUCount() - 1, k) : getPoint(k, getVCount() - 1);
            if (first.distance(last) > coincidenceDistance) {
                return false;
            }
        }
        return true;
    }

    /**
     * @param outPositions receives the positions of the vertices
     * @return the vertex of each point of the grid
     */
    private int[] assignVertices(ArrayList<Vector3Dd> outPositions)
    {
        int[] vertices = new int[points.size()];
        int uLast = getUCount() - 1;
        int vLast = getVCount() - 1;
        boolean uJoined = areBordersJoined(true);
        boolean vJoined = areBordersJoined(false);
        boolean[] uCollapsed = {isLineCollapsed(true, 0), isLineCollapsed(true, uLast)};
        boolean[] vCollapsed = {isLineCollapsed(false, 0), isLineCollapsed(false, vLast)};
        for (int i = 0; i <= uLast; i++) {
            for (int j = 0; j <= vLast; j++) {
                // The point of the grid, not after this one, that has the same vertex
                int uSame = uJoined && i == uLast ? 0 : i;
                int vSame = vJoined && j == vLast ? 0 : j;
                if ((uSame == 0 && uCollapsed[0]) || (uSame == uLast && uCollapsed[1])) {
                    vSame = 0;
                }
                if ((vSame == 0 && vCollapsed[0]) || (vSame == vLast && vCollapsed[1])) {
                    uSame = 0;
                }
                if (uSame != i || vSame != j) {
                    vertices[indexOf(i, j)] = vertices[indexOf(uSame, vSame)];
                    continue;
                }
                vertices[indexOf(i, j)] = outPositions.size();
                outPositions.add(getPoint(i, j));
            }
        }
        return vertices;
    }

    /** Adds a triangle, unless two of its vertices are the same one. */
    private static void addTriangle(ArrayList<ArrayList<Integer>> faces, int first, int second, int third)
    {
        if (first == second || second == third || third == first) {
            return;
        }
        faces.add(new ArrayList<>(List.of(first, second, third)));
    }

    /** Returns true if a side of a triangle has no triangle at the other side. */
    private static boolean hasBorder(ArrayList<ArrayList<Integer>> faces, long vertexCount)
    {
        HashSet<Long> sides = new HashSet<>();
        for (ArrayList<Integer> face : faces) {
            for (int k = 0; k < 3; k++) {
                sides.add(face.get(k) * vertexCount + face.get((k + 1) % 3));
            }
        }
        for (ArrayList<Integer> face : faces) {
            for (int k = 0; k < 3; k++) {
                if (!sides.contains(face.get((k + 1) % 3) * vertexCount + face.get(k))) {
                    return true;
                }
            }
        }
        return false;
    }

    /** Returns the volume inside of closed faces, negative if their exterior is inside. */
    private static double calculateVolume(ArrayList<Vector3Dd> positions, ArrayList<ArrayList<Integer>> faces)
    {
        Vector3Dd origin = positions.get(0);
        double volume = 0.0;
        for (ArrayList<Integer> face : faces) {
            Vector3Dd first = positions.get(face.get(0)).subtract(origin);
            Vector3Dd second = positions.get(face.get(1)).subtract(origin);
            Vector3Dd third = positions.get(face.get(2)).subtract(origin);
            volume += first.dotProduct(second.crossProduct(third)) / 6.0;
        }
        return volume;
    }
}
