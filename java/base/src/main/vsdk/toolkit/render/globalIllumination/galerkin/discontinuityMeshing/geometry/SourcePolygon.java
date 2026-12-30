package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import java.util.ArrayList;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
A source of discontinuities (doc/discontinuityMeshing.md, "Sources"): the
union of adjacent coplanar patches of one material and one source level,
as its boundary loops in space (counter clockwise around the normal for an
outer loop), with no collinear vertices, so that its vertices and edges are
the ones that cast discontinuities. Immutable.
*/
public final class SourcePolygon {
    private final int index;
    private final int level;
    private final Vector3Dd normal;
    private final double constant;
    private final ArrayList<Vector3Dd> vertices;
    private final ArrayList<Integer> loopStarts; // First vertex of each loop
    private final ArrayList<Integer> members; // Mesh indices of the patches
    private Vector3Dd minimum;
    private Vector3Dd maximum;

    public SourcePolygon(
        int inIndex,
        int inLevel,
        Vector3Dd inNormal,
        double inConstant,
        ArrayList<Vector3Dd> inVertices,
        ArrayList<Integer> inLoopStarts,
        ArrayList<Integer> inMembers) {
        index = inIndex;
        level = inLevel;
        normal = inNormal;
        constant = inConstant;
        vertices = new ArrayList<>(inVertices);
        loopStarts = new ArrayList<>(inLoopStarts);
        members = new ArrayList<>(inMembers);
        minimum = new Vector3Dd();
        maximum = new Vector3Dd();
        if ( vertices.size() > 0 ) {
            final double[] lo = {vertices.get(0).x(), vertices.get(0).y(), vertices.get(0).z()};
            final double[] hi = {lo[0], lo[1], lo[2]};
            for ( int i = 1; i < vertices.size(); i++ ) {
                for ( int k = 0; k < 3; k++ ) {
                    final double c = vertices.get(i).component(k);
                    lo[k] = c < lo[k] ? c : lo[k];
                    hi[k] = c > hi[k] ? c : hi[k];
                }
            }
            minimum = new Vector3Dd(lo[0], lo[1], lo[2]);
            maximum = new Vector3Dd(hi[0], hi[1], hi[2]);
        }
    }

    public int getIndex() {
        return index;
    }

    public int getLevel() {
        return level;
    }

    public Vector3Dd getNormal() {
        return normal;
    }

    public double getConstant() {
        return constant;
    }

    public int getNumberOfVertices() {
        return vertices.size();
    }

    public Vector3Dd getVertex(int i) {
        return vertices.get(i);
    }

    /** The vertex after vertex i in its loop */
    public int nextInLoop(int i) {
        for ( int l = 0; l < loopStarts.size(); l++ ) {
            final int start = loopStarts.get(l);
            final int end = l + 1 < loopStarts.size() ? loopStarts.get(l + 1) : vertices.size();
            if ( i >= start && i < end ) {
                return i + 1 < end ? i + 1 : start;
            }
        }
        return i;
    }

    public int getNumberOfMembers() {
        return members.size();
    }

    public int getMember(int i) {
        return members.get(i);
    }

    public Vector3Dd getMinimum() {
        return minimum;
    }

    public Vector3Dd getMaximum() {
        return maximum;
    }
}
