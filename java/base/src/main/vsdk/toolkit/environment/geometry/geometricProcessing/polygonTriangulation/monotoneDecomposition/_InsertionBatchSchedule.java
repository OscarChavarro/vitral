package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

/**
Number of segments of each part of the algorithm of [SEID1991].3.
*/
final class _InsertionBatchSchedule {
    private _InsertionBatchSchedule() {}

    private static double log2Value(double x) {
        return Math.log(x) / Math.log(2.0);
    }

    /**
    @return log* n: the largest h such that the logarithm applied h times to n is
    not less than 1
    */
    static int mathLogStarN(int n) {
        int i;
        double v;
        for (i = 0, v = (double)n; v >= 1; i++) v = log2Value(v);
        return (i - 1);
    }

    /**
    @return N(h): n divided by the logarithm applied h times to n, rounded up
    */
    static int mathN(int n, int h) {
        int i;
        double v;
        for (i = 0, v = (double)n; i < h; i++) v = log2Value(v);
        return (int)Math.ceil(n / v);
    }
}
