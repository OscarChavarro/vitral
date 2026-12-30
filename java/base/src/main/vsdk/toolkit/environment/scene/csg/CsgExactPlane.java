package vsdk.toolkit.environment.scene.csg;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;

/**
Exact sufficient conversion of a local oriented plane to world coefficients.
Returns false when any binary64 intermediate is not exactly representable.
*/
public class CsgExactPlane {
    /// BORROW: `localRef`, `resultRef`: valid during the call.
    public static boolean world(double[] localRef, Matrix4x4d forward, double[] resultRef) {
        if (localRef == null || resultRef == null) return false;
        for (int i=0;i<4;++i) if (!Double.isFinite(localRef[i])) return false;
        if (localRef[0]==0 && localRef[1]==0 && localRef[2]==0) return false;
        double[][] inverse = new double[4][4];
        if (!CsgExactTransform.inverseNumerator(forward,inverse)) return false;
        double[] candidate = new double[4];
        for (int i=0;i<4;++i) {
            final double[] column={inverse[0][i],inverse[1][i],inverse[2][i],inverse[3][i]};
            if (!CsgExactTransform.exactSum(column,localRef,4,candidate,i)) return false;
        }
        final double sign=inverse[3][3]<0 ? -1 : 1;
        for (int i=0;i<4;++i) resultRef[i]=sign*candidate[i];
        return true;
    }
}
