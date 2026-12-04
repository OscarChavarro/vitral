package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.ArrayList;

/**
Step 1 of [SEID1991].3: random order of the segments.
*/
public final class _RandomSegmentOrder {
    private static final long INITIAL_SEED = 19910308L;

    private static int nextPermutationIndex;
    private static ArrayList<Integer> segmentPermutation = new ArrayList<>();
    private static long seed = INITIAL_SEED;

    private _RandomSegmentOrder() {}

    private static double randomUnit() {
        // Park-Miller "minimal standard" sequence, the same in every port.
        seed = (16807L * seed) % 2147483647L;
        return (double) seed / (double) 2147483647L;
    }

    /**
    Every order is equally likely, as far as the generator allows ([SEID1991].4).
    The sequence starts again for each polygon, so that the triangles of a
    polygon do not depend on the ones triangulated before.
    */
    public static int generateRandomOrdering(int n) {
        seed = INITIAL_SEED;
        nextPermutationIndex = 1;
        segmentPermutation.clear();
        for (int i = 0; i <= n; i++) segmentPermutation.add(i);

        for (int i = 1; i < n; i++) {
            int other = i + (int)Math.floor(randomUnit() * (n + 1 - i));
            int segment = segmentPermutation.get(other);
            segmentPermutation.set(other, segmentPermutation.get(i));
            segmentPermutation.set(i, segment);
        }
        return 0;
    }

    public static int chooseSegment() {
        return segmentPermutation.get(nextPermutationIndex++);
    }
}
