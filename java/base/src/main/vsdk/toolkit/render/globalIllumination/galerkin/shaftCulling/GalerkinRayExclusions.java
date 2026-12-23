package vsdk.toolkit.render.globalIllumination.galerkin.shaftCulling;

/**
Faces and geometry nodes that a visibility test of a Galerkin solve must
ignore, typically the source and receiver of a form factor (and their twins),
to avoid immediate self-intersections.

Up to four faces (face indices of the GalerkinFaceTable, -1 for none) and up
to two nodes of the GalerkinGeometryTable (-1 for none), each one with the
interval of the face indices below it (empty when first > last): a face of
that interval is excluded wherever the visibility test finds it.

Shared, read-only: it has no setters.
*/
public final class GalerkinRayExclusions {
    private static final int MAXIMUM_EXCLUDED_FACES = 4;

    private final int excludedFace0;
    private final int excludedFace1;
    private final int excludedFace2;
    private final int excludedFace3;
    private final int excludedNode1;
    private final int excludedNode2;
    // Face index intervals of the excluded nodes, empty when first > last
    private final int excludedFirstFace1;
    private final int excludedLastFace1;
    private final int excludedFirstFace2;
    private final int excludedLastFace2;

    /** Excludes nothing */
    public GalerkinRayExclusions() {
        this(-1, -1, -1, -1, -1, 0, -1, -1, 0, -1);
    }

    public GalerkinRayExclusions(
        int face0,
        int face1,
        int face2,
        int face3,
        int node1,
        int firstFace1,
        int lastFace1,
        int node2,
        int firstFace2,
        int lastFace2)
    {
        excludedFace0 = face0;
        excludedFace1 = face1;
        excludedFace2 = face2;
        excludedFace3 = face3;
        excludedNode1 = node1;
        excludedNode2 = node2;
        excludedFirstFace1 = firstFace1;
        excludedLastFace1 = lastFace1;
        excludedFirstFace2 = firstFace2;
        excludedLastFace2 = lastFace2;
    }

    /** True when the face is one of the excluded faces or lies below an excluded node */
    public boolean excludesFace(int faceIndex) {
        if ( excludedFace0 == faceIndex || excludedFace1 == faceIndex
          || excludedFace2 == faceIndex || excludedFace3 == faceIndex ) {
            return true;
        }
        return (faceIndex >= excludedFirstFace1 && faceIndex <= excludedLastFace1)
            || (faceIndex >= excludedFirstFace2 && faceIndex <= excludedLastFace2);
    }

    /** True when the node is one of the excluded nodes */
    public boolean excludesNode(int node) {
        return node >= 0 && (node == excludedNode1 || node == excludedNode2);
    }

    public static int getMaximumExcludedFaces() {
        return MAXIMUM_EXCLUDED_FACES;
    }

    /** The excluded face at the index (0 to 3), or -1 */
    public int getExcludedFace(int index) {
        switch ( index ) {
            case 0:
                return excludedFace0;
            case 1:
                return excludedFace1;
            case 2:
                return excludedFace2;
            default:
                return excludedFace3;
        }
    }

    public int getExcludedNode1() {
        return excludedNode1;
    }

    public int getExcludedNode2() {
        return excludedNode2;
    }

    public int getExcludedFirstFace1() {
        return excludedFirstFace1;
    }

    public int getExcludedLastFace1() {
        return excludedLastFace1;
    }

    public int getExcludedFirstFace2() {
        return excludedFirstFace2;
    }

    public int getExcludedLastFace2() {
        return excludedLastFace2;
    }
}
