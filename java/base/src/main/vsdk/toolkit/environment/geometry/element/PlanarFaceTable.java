package vsdk.toolkit.environment.geometry.element;

import java.util.Arrays;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
What the ray test of a `PlanarFace` reads, for many faces, in one contiguous
table of numbers: the plane and the vertices projected along the dominant
axis. `rangeHit` gives the answers of `PlanarFace.rayHit`, bit for bit, for
consecutive faces and without visiting the face objects.

Filled with `addFace`, closed with `close`, and then only read, by any number
of threads. It has no pointers, so it can be copied as it is to a buffer of a
compute shader.

Java adaptation: where cpp has templates on the kind of the faces, `runHit`
and `faceHit` receive it as a parameter; the switch is still one per run, with
a constant in each call.
*/
public final class PlanarFaceTable {
    /** Values per face: normal, plane constant and four projected vertices */
    public static final int STRIDE = 12;

    private static final int PLANE_VALUES = 4;

    // Kinds of face, the tag of the switch of `rangeHit`
    private static final int TRIANGLE_YZ = 0;
    private static final int TRIANGLE_XZ = 1;
    private static final int TRIANGLE_XY = 2;
    private static final int QUADRILATERAL_YZ = 3;
    private static final int QUADRILATERAL_XZ = 4;
    private static final int QUADRILATERAL_XY = 5;

    private double[] values;
    private int[] kinds;
    private int[] runEnds; // Of the run of faces of the same kind that contains each face
    private int numberOfFaces;

    /** Whether a face that is hit counts, for `rangeHit` (cpp: a functor) */
    public interface Filter {
        boolean accepts(int face);
    }

    /**
    Scratch of `rangeHit`, of one thread: the hit under test, that cpp has on
    the stack (Java only)
    */
    public static final class Scratch {
        /// OWN: part of this object; released with it.
        private final PlanarFace.RayHit candidate = new PlanarFace.RayHit();
        private final Vector2Dd candidateUv = new Vector2Dd();

        public Scratch()
        {
        }
    }

    public PlanarFaceTable()
    {
        values = new double[0];
        kinds = new int[0];
        runEnds = new int[0];
        numberOfFaces = 0;
    }

    /** @return the index of the face in the table */
    public int addFace(PlanarFace face)
    {
        if ( numberOfFaces == kinds.length ) {
            final int capacity = numberOfFaces > 0 ? 2 * numberOfFaces : 16;
            values = Arrays.copyOf(values, STRIDE * capacity);
            kinds = Arrays.copyOf(kinds, capacity);
            runEnds = Arrays.copyOf(runEnds, capacity);
        }
        int next = STRIDE * numberOfFaces;
        final Vector3Dd normal = face.getNormal();
        values[next++] = normal.x();
        values[next++] = normal.y();
        values[next++] = normal.z();
        values[next++] = face.getPlaneConstant();
        final int numberOfVertices = face.getNumberOfVertices();
        final double[] ab = new double[2];
        for ( int i = 0; i < 4; i++ ) {
            ab[0] = 0.0;
            ab[1] = 0.0;
            if ( i < numberOfVertices ) {
                face.projectedPosition(i, ab);
            }
            values[next++] = ab[0];
            values[next++] = ab[1];
        }
        kinds[numberOfFaces] = (numberOfVertices == 3 ? TRIANGLE_YZ : QUADRILATERAL_YZ) + face.getDominantAxis();
        numberOfFaces++;
        runEnds[numberOfFaces - 1] = numberOfFaces;
        return numberOfFaces - 1;
    }

    /** Call it after the last face: finds the runs */
    public void close()
    {
        values = Arrays.copyOf(values, STRIDE * numberOfFaces);
        kinds = Arrays.copyOf(kinds, numberOfFaces);
        runEnds = Arrays.copyOf(runEnds, numberOfFaces);
        for ( int i = numberOfFaces - 2; i >= 0; i-- ) {
            runEnds[i] = kinds[i] == kinds[i + 1] ? runEnds[i + 1] : i + 1;
        }
    }

    public int getNumberOfFaces()
    {
        return numberOfFaces;
    }

    /** @param index 0 to STRIDE - 1: normal, plane constant and four projected
    vertices (two values each) */
    public double getValue(int face, int index)
    {
        return values[STRIDE * face + index];
    }

    /** @return 0 to 2 for a triangle, 3 to 5 for a quadrilateral: the dominant
    axis (x, y, z) in each case */
    public int getKind(int face)
    {
        return kinds[face];
    }

    /**
    Tests the faces [first, first + count) in this order: two levels of
    dispatch, one switch per run of faces of the same kind and then a loop
    without branches on the kind. The interval shrinks with every hit, so of
    several at the same distance the last one is taken.
    @param inOutBestDistance one-element input/output holder
    @param anyHit ends at the first hit
    @param filter whether a face that is hit counts
    @param hitRef only written with an accepted hit
    @param scratch scratch of the calling thread
    @return the face of the accepted hit, or -1
    */
    /// BORROW: `hitRef`: output record of the caller, may be null; only written during the call.
    public int rangeHit(int first, int count, Vector3Dd origin, Vector3Dd direction, boolean acceptFront,
        boolean acceptBack, double minimumDistance, double[] inOutBestDistance, boolean anyHit, Filter filter,
        PlanarFace.RayHit hitRef, Scratch scratch)
    {
        int found = -1;
        final int end = first + count;
        for ( int i = first; i < end && !(anyHit && found >= 0); ) {
            final int runEnd = runEnds[i] < end ? runEnds[i] : end;
            final int face = switch ( kinds[i] ) {
                case TRIANGLE_YZ -> runHit(TRIANGLE_YZ, i, runEnd, origin, direction, acceptFront, acceptBack,
                    minimumDistance, inOutBestDistance, anyHit, filter, hitRef, scratch);
                case TRIANGLE_XZ -> runHit(TRIANGLE_XZ, i, runEnd, origin, direction, acceptFront, acceptBack,
                    minimumDistance, inOutBestDistance, anyHit, filter, hitRef, scratch);
                case TRIANGLE_XY -> runHit(TRIANGLE_XY, i, runEnd, origin, direction, acceptFront, acceptBack,
                    minimumDistance, inOutBestDistance, anyHit, filter, hitRef, scratch);
                case QUADRILATERAL_YZ -> runHit(QUADRILATERAL_YZ, i, runEnd, origin, direction, acceptFront,
                    acceptBack, minimumDistance, inOutBestDistance, anyHit, filter, hitRef, scratch);
                case QUADRILATERAL_XZ -> runHit(QUADRILATERAL_XZ, i, runEnd, origin, direction, acceptFront,
                    acceptBack, minimumDistance, inOutBestDistance, anyHit, filter, hitRef, scratch);
                case QUADRILATERAL_XY -> runHit(QUADRILATERAL_XY, i, runEnd, origin, direction, acceptFront,
                    acceptBack, minimumDistance, inOutBestDistance, anyHit, filter, hitRef, scratch);
                default -> -1;
            };
            found = face >= 0 ? face : found;
            i = runEnd;
        }
        return found;
    }

    /// BORROW: `hitRef`: valid during the call.
    private int runHit(int kind, int first, int end, Vector3Dd origin, Vector3Dd direction, boolean acceptFront,
        boolean acceptBack, double minimumDistance, double[] inOutBestDistance, boolean anyHit, Filter filter,
        PlanarFace.RayHit hitRef, Scratch scratch)
    {
        int found = -1;
        final PlanarFace.RayHit candidate = scratch.candidate;
        int value = STRIDE * first;
        for ( int i = first; i < end; i++, value += STRIDE ) {
            if ( faceHit(kind, values, value, origin, direction, acceptFront, acceptBack, minimumDistance,
                     inOutBestDistance[0], candidate, scratch.candidateUv) && filter.accepts(i) ) {
                found = i;
                hitRef.assign(candidate);
                inOutBestDistance[0] = candidate.getDistance();
                if ( anyHit ) {
                    break;
                }
            }
        }
        return found;
    }

    /**
    @param value index in `table` of the first value of the face
    @param uv scratch
    */
    /// BORROW: `hitRef`: valid during the call.
    private static boolean faceHit(int kind, double[] table, int value, Vector3Dd origin, Vector3Dd direction,
        boolean acceptFront, boolean acceptBack, double minimumDistance, double maximumDistance,
        PlanarFace.RayHit hitRef, Vector2Dd uv)
    {
        final double normalDotDirection =
            table[value] * direction.x() + table[value + 1] * direction.y() + table[value + 2] * direction.z();
        final boolean back = normalDotDirection > PlanarFaceParametrization.EPSILON;
        final boolean front = normalDotDirection < -PlanarFaceParametrization.EPSILON;
        if ( !((back && acceptBack) || (front && acceptFront)) ) {
            return false;
        }
        final double distance =
            -(table[value] * origin.x() + table[value + 1] * origin.y() + table[value + 2] * origin.z() +
              table[value + 3]) / normalDotDirection;
        if ( distance > maximumDistance || distance < minimumDistance ) {
            return false;
        }
        final double x = origin.x() + distance * direction.x();
        final double y = origin.y() + distance * direction.y();
        final double z = origin.z() + distance * direction.z();
        final boolean isTriangle = kind < QUADRILATERAL_YZ;
        final int axis = isTriangle ? kind : kind - QUADRILATERAL_YZ;
        final double a = axis == 0 ? y : x;
        final double b = axis == 2 ? y : z;
        if ( !(isTriangle ? PlanarFaceParametrization.triangle(a, b, table, value + PLANE_VALUES, uv)
                          : PlanarFaceParametrization.quadrilateral(a, b, table, value + PLANE_VALUES, uv)) ) {
            return false;
        }
        hitRef.setSide(back ? PlanarFace.Side.BACK : PlanarFace.Side.FRONT);
        hitRef.setDistance(distance);
        hitRef.setPointX(x);
        hitRef.setPointY(y);
        hitRef.setPointZ(z);
        hitRef.setU(uv.x());
        hitRef.setV(uv.y());
        return true;
    }
}
