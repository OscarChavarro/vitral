//= References:                                                             =
//= [WAYN1990] Knapp Wayne. "Ray with Bicubic Patch Intersection Problem",  =
//=            Ray Tracing News, volume 3, number 3, july 13 1990.          =
//=            available at                                                 =
//=         http://jedi.ks.uiuc.edu/~johns/raytracer/rtn/rtnv3n3.html#art19 =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics, princi-   =
//=            ples and practice" - second edition, Addison Wesley, 1992.   =

package vsdk.toolkit.environment.geometry.surface;
import java.io.Serial;


import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.environment.geometry.element.RayHit;

public class ParametricBiCubicPatch extends Surface {
    @Serial private static final long serialVersionUID = 20060502L;

    private Matrix4x4d geometryMatrixX = new Matrix4x4d();
    private Matrix4x4d geometryMatrixY = new Matrix4x4d();
    private Matrix4x4d geometryMatrixZ = new Matrix4x4d();

    private Matrix4x4d sParameterMatrix;
    private Matrix4x4d tParameterMatrix;
    private Matrix4x4d sDerivativeParameterMatrix;
    private Matrix4x4d tDerivativeParameterMatrix;
    private Matrix4x4d basisMatrix;
    private Matrix4x4d transposedBasisMatrix;
    private Matrix4x4d coefficientMatrixX;
    private Matrix4x4d coefficientMatrixY;
    private Matrix4x4d coefficientMatrixZ;

    public static final int FERGUSON = 7;

    /// Note that the contourCurve must have 4 points with its respective
    /// control parameters.
    /// OWN: released with this patch, or when it is replaced; may be null.
    private ParametricCurve contourCurve;
    private Vector3Dd controlMeshPoints[][];
    private int type;

    // Number of steps for curve approximation
    private static final int INITIAL_APPROXIMATION_STEPS = 12;
    private int approximationSteps;

    // Ray intersection structures, built with the patch matrices (never by a
    // query: queries only read the patch). Java only: rebuilt after
    // deserialization (readObject)
    private transient _ParametricBiCubicPatchIntersector rayIntersector;

    public ParametricBiCubicPatch() {
        approximationSteps = INITIAL_APPROXIMATION_STEPS;
        this.type = ParametricCurve.HERMITE;
        contourCurve = null;
        sParameterMatrix = null;
        tParameterMatrix = null;
        sDerivativeParameterMatrix = null;
        tDerivativeParameterMatrix = null;
        basisMatrix = null;
        transposedBasisMatrix = null;
        coefficientMatrixX = null;
        coefficientMatrixY = null;
        coefficientMatrixZ = null;
    }

    /**
    Given a contour curve, this constructor builds a corresponding
    FERGUSON type patch.

    PRE: Contour curve must has at least 4 control points. The first
    4 control points (the only one used) must be of type HERMITE.

    Note that a Ferguson patch is an Hermite patch with zero valued
    twist vectors.
    @param curve
    */
    /// OWN: `curve`: kept in attribute `contourCurve`; released with this patch.
    public void buildFergusonPatch(ParametricCurve curve) {
        setContourCurve(curve);
        approximationSteps = INITIAL_APPROXIMATION_STEPS;
        this.type = FERGUSON;
        calculateMatrices();
    }

    /// BORROW: `controlMeshPointsRef`: array of the caller, kept in attribute `controlMeshPoints`;
    /// the caller must not change it later.
    public void buildBezierPatch(Vector3Dd controlMeshPointsRef[][])
    {
        this.controlMeshPoints = controlMeshPointsRef;
        approximationSteps = INITIAL_APPROXIMATION_STEPS;
        this.type = ParametricCurve.BEZIER;
        calculateMatrices();
    }

    /**
    PRE: Some of the "build*Patch" methods should be called before calling
    this method.
    */
    private void calculateMatrices()
    {
        //- Build matrices M, Gx, Gy, Gz and Mt ---------------------------
        if ( this.type == ParametricCurve.BEZIER ) {
            buildGeometryMatricesXYZ_Bezier();
            basisMatrix = ParametricCurve.BEZIER_MATRIX;
        }
        else if ( this.type == ParametricCurve.HERMITE ) {
            buildGeometryMatricesXYZ_Hermite();
            basisMatrix = ParametricCurve.HERMITE_MATRIX;
        }
        else if ( this.type == ParametricBiCubicPatch.FERGUSON ) {
            buildGeometryMatricesXYZ_Ferguson();
            basisMatrix = ParametricCurve.HERMITE_MATRIX;
        }
        transposedBasisMatrix = new Matrix4x4d(basisMatrix);
        transposedBasisMatrix = transposedBasisMatrix.transpose();
        coefficientMatrixX = basisMatrix.multiply(geometryMatrixX).multiply(transposedBasisMatrix);
        coefficientMatrixY = basisMatrix.multiply(geometryMatrixY).multiply(transposedBasisMatrix);
        coefficientMatrixZ = basisMatrix.multiply(geometryMatrixZ).multiply(transposedBasisMatrix);
        sParameterMatrix = new Matrix4x4d();
        tParameterMatrix = new Matrix4x4d();
        sDerivativeParameterMatrix = new Matrix4x4d();
        tDerivativeParameterMatrix = new Matrix4x4d();
        rayIntersector = new _ParametricBiCubicPatchIntersector(
            coefficientMatrixX, coefficientMatrixY, coefficientMatrixZ);
    }

    /**
    Returns the ray intersection structures of the patch, built with its
    matrices.
    @return intersector, or null if the patch has not been built yet
    */
    /// BORROW (return): the intersector of this patch.
    private _ParametricBiCubicPatchIntersector getRayIntersector()
    {
        return rayIntersector;
    }

    /**
    Java only: the intersector is not serialized; it is rebuilt here, as the
    patch matrices would build it.
    */
    @Serial
    private void readObject(java.io.ObjectInputStream in)
        throws java.io.IOException, ClassNotFoundException
    {
        in.defaultReadObject();
        if ( coefficientMatrixX != null && coefficientMatrixY != null &&
             coefficientMatrixZ != null ) {
            rayIntersector = new _ParametricBiCubicPatchIntersector(
                coefficientMatrixX, coefficientMatrixY, coefficientMatrixZ);
        }
    }

    /**
    Returns the control point of the Bezier patch equivalent to current
    patch (for Bezier patches, this is the original control mesh point).
    PRE: Some of the "build*Patch" methods should be called before calling
    this method.
    @param i control point index on the s direction, in [0, 3]
    @param j control point index on the t direction, in [0, 3]
    @return the Bezier control point (i, j), or null if the patch has not been
    built
    */
    public Vector3Dd getBezierControlPoint(int i, int j)
    {
        /// BORROW: result of `ParametricBiCubicPatch.getRayIntersector`; valid in this method.
        _ParametricBiCubicPatchIntersector intersectorRef = getRayIntersector();
        if ( intersectorRef == null ) {
            return null;
        }
        return intersectorRef.getBezierControlPoint(i, j);
    }

    public int getApproximationSteps() {
        return approximationSteps;
    }

    public void setApproximationSteps(int n) {
        approximationSteps = n;
    }

    public int getType() {
        return type;
    }

    public void setType(int type) {
        this.type = type;
    }

    private void buildGeometryMatricesXYZ_Bezier() {
        double[][] mx = new double[4][4];
        double[][] my = new double[4][4];
        double[][] mz = new double[4][4];
        int i;
        int j;

        for ( i = 0; i < 4; i++ ) {
            for ( j = 0; j < 4; j++ ) {
                Vector3Dd vp = controlMeshPoints[i][j];
                mx[i][j] = vp.x();
                my[i][j] = vp.y();
                mz[i][j] = vp.z();
            }
        }
        geometryMatrixX = Matrix4x4d.copyOf(mx);
        geometryMatrixY = Matrix4x4d.copyOf(my);
        geometryMatrixZ = Matrix4x4d.copyOf(mz);
        //printGeometryMatrices();
    }

    private void buildGeometryMatricesXYZ_Hermite() {
        double[][] mx = new double[4][4];
        double[][] my = new double[4][4];
        double[][] mz = new double[4][4];

        /* The upper-left 2x2 matrix portion of Gh contains the x coordinates
           of the four corners of the patch.
           The upper-right and lower-left 2x2 matrix portion of Gh contains
           the x coordiates of the tangent vectors four corners of the patch.
        */
        int p = 0;
        int i = 0;
        for (int j = 0; j < 2; j++) {
            /// BORROW: result of `ParametricCurve.getPoint`; valid in this method.
            Vector3Dd[] vpRef = contourCurve.getPoint(p);

            mx[i][j] = vpRef[0].x();
            my[i][j] = vpRef[0].y();
            mz[i][j] = vpRef[0].z();

            mx[i][j + 2] = vpRef[2 - j].x();
            my[i][j + 2] = vpRef[2 - j].y();
            mz[i][j + 2] = vpRef[2 - j].z();

            mx[i + 2][j] = vpRef[1 + j].x();
            my[i + 2][j] = vpRef[1 + j].y();
            mz[i + 2][j] = vpRef[1 + j].z();

            Vector3Dd vn = new Vector3Dd(0, 0, 0);

            mx[i + 2][j + 2] = vn.x();
            my[i + 2][j + 2] = vn.y();
            mz[i + 2][j + 2] = vn.z();
            p++;
        }
        p = 2;
        i = 1;
        for (int j = 0; j < 2; j++) {
            /// BORROW: result of `ParametricCurve.getPoint`; valid in this method.
            Vector3Dd[] vpRef = contourCurve.getPoint(p);

            mx[i][j] = vpRef[0].x();
            my[i][j] = vpRef[0].y();
            mz[i][j] = vpRef[0].z();

            mx[i][j + 2] = vpRef[j + 1].x();
            my[i][j + 2] = vpRef[j + 1].y();
            mz[i][j + 2] = vpRef[j + 1].z();

            mx[i + 2][j] = vpRef[2 - j].x();
            my[i + 2][j] = vpRef[2 - j].y();
            mz[i + 2][j] = vpRef[2 - j].z();

            Vector3Dd vn = new Vector3Dd(0, 0, 0);

            mx[i + 2][j + 2] = vn.x();
            my[i + 2][j + 2] = vn.y();
            mz[i + 2][j + 2] = vn.z();
            p++;

        }

        geometryMatrixX = Matrix4x4d.copyOf(mx);
        geometryMatrixY = Matrix4x4d.copyOf(my);
        geometryMatrixZ = Matrix4x4d.copyOf(mz);
    }

    public void printGeometryMatrices()
    {
        /// OWN: used only in this method; released at its end.
        double[][] mx = geometryMatrixX.toArrayCopy();
        /// OWN: used only in this method; released at its end.
        double[][] my = geometryMatrixY.toArrayCopy();
        /// OWN: used only in this method; released at its end.
        double[][] mz = geometryMatrixZ.toArrayCopy();

        System.out.println(
            "[ <"   + VSDK.formatDouble(mx[0][0]) + 
            ", "    + VSDK.formatDouble(my[0][0]) +
            ", "    + VSDK.formatDouble(mz[0][0]) +
            "> | <" + VSDK.formatDouble(mx[0][1]) +
            ", "    + VSDK.formatDouble(my[0][1]) +
            ", "    + VSDK.formatDouble(mz[0][1]) +
            "> | <" + VSDK.formatDouble(mx[0][2]) +
            ", "    + VSDK.formatDouble(my[0][2]) + 
            ", "    + VSDK.formatDouble(mz[0][2]) +
            "> | <" + VSDK.formatDouble(mx[0][3]) + 
            ", "    + VSDK.formatDouble(my[0][3]) + 
            ", "    + VSDK.formatDouble(mz[0][3]) +
            "> ]");

        System.out.println(
            "[ <"   + VSDK.formatDouble(mx[1][0]) + 
            ", "    + VSDK.formatDouble(my[1][0]) +
            ", "    + VSDK.formatDouble(mz[1][0]) +
            "> | <" + VSDK.formatDouble(mx[1][1]) +
            ", "    + VSDK.formatDouble(my[1][1]) +
            ", "    + VSDK.formatDouble(mz[1][1]) +
            "> | <" + VSDK.formatDouble(mx[1][2]) +
            ", "    + VSDK.formatDouble(my[1][2]) + 
            ", "    + VSDK.formatDouble(mz[1][2]) +
            "> | <" + VSDK.formatDouble(mx[1][3]) + 
            ", "    + VSDK.formatDouble(my[1][3]) + 
            ", "    + VSDK.formatDouble(mz[1][3]) +
            "> ]");
        
        System.out.println(
            "[ <"   + VSDK.formatDouble(mx[2][0]) + 
            ", "    + VSDK.formatDouble(my[2][0]) +
            ", "    + VSDK.formatDouble(mz[2][0]) +
            "> | <" + VSDK.formatDouble(mx[2][1]) +
            ", "    + VSDK.formatDouble(my[2][1]) +
            ", "    + VSDK.formatDouble(mz[2][1]) +
            "> | <" + VSDK.formatDouble(mx[2][2]) +
            ", "    + VSDK.formatDouble(my[2][2]) + 
            ", "    + VSDK.formatDouble(mz[2][2]) +
            "> | <" + VSDK.formatDouble(mx[2][3]) + 
            ", "    + VSDK.formatDouble(my[2][3]) + 
            ", "    + VSDK.formatDouble(mz[2][3]) +
            "> ]");

        System.out.println(
            "[ <"   + VSDK.formatDouble(mx[3][0]) + 
            ", "    + VSDK.formatDouble(my[3][0]) +
            ", "    + VSDK.formatDouble(mz[3][0]) +
            "> | <" + VSDK.formatDouble(mx[3][1]) +
            ", "    + VSDK.formatDouble(my[3][1]) +
            ", "    + VSDK.formatDouble(mz[3][1]) +
            "> | <" + VSDK.formatDouble(mx[3][2]) +
            ", "    + VSDK.formatDouble(my[3][2]) + 
            ", "    + VSDK.formatDouble(mz[3][2]) +
            "> | <" + VSDK.formatDouble(mx[3][3]) + 
            ", "    + VSDK.formatDouble(my[3][3]) + 
            ", "    + VSDK.formatDouble(mz[3][3]) +
            "> ]");

    }

    /**
    \todo  verify that current contour curve have at least 4 control points
    and that first 4 control points are of type HERMITE.
    */
    private void buildGeometryMatricesXYZ_Ferguson() {
        double[][] mx = new double[4][4];
        double[][] my = new double[4][4];
        double[][] mz = new double[4][4];
        /// BORROW: result of `ParametricCurve.getPoint`; valid in this method.
        Vector3Dd[] vp00Ref = contourCurve.getPoint(0);
        /// BORROW: result of `ParametricCurve.getPoint`; valid in this method.
        Vector3Dd[] vp10Ref = contourCurve.getPoint(1);
        /// BORROW: result of `ParametricCurve.getPoint`; valid in this method.
        Vector3Dd[] vp11Ref = contourCurve.getPoint(2);
        /// BORROW: result of `ParametricCurve.getPoint`; valid in this method.
        Vector3Dd[] vp01Ref = contourCurve.getPoint(3);

        // Positions with respect to contour curve
        mx[0][0] = vp00Ref[0].x();
        my[0][0] = vp00Ref[0].y();
        mz[0][0] = vp00Ref[0].z();
        mx[0][1] = vp01Ref[0].x();
        my[0][1] = vp01Ref[0].y();
        mz[0][1] = vp01Ref[0].z();
        mx[1][0] = vp10Ref[0].x();
        my[1][0] = vp10Ref[0].y();
        mz[1][0] = vp10Ref[0].z();
        mx[1][1] = vp11Ref[0].x();
        my[1][1] = vp11Ref[0].y();
        mz[1][1] = vp11Ref[0].z();

        // Partial derivatives with respect to S direction
        // For Hermite contour
        mx[2][0] = (vp00Ref[2].x());
        my[2][0] = (vp00Ref[2].y());
        mz[2][0] = (vp00Ref[2].z());
        mx[2][1] = -(vp01Ref[1].x());
        my[2][1] = -(vp01Ref[1].y());
        mz[2][1] = -(vp01Ref[1].z());
        mx[3][0] = (vp10Ref[1].x());
        my[3][0] = (vp10Ref[1].y());
        mz[3][0] = (vp10Ref[1].z());
        mx[3][1] = -(vp11Ref[2].x());
        my[3][1] = -(vp11Ref[2].y());
        mz[3][1] = -(vp11Ref[2].z());

        // Partial derivatives with respect to T direction
        // For Hermite contour
        mx[0][2] = -(vp00Ref[1].x());
        my[0][2] = -(vp00Ref[1].y());
        mz[0][2] = -(vp00Ref[1].z());
        mx[0][3] = -(vp01Ref[2].x());
        my[0][3] = -(vp01Ref[2].y());
        mz[0][3] = -(vp01Ref[2].z());
        mx[1][2] = (vp10Ref[2].x());
        my[1][2] = (vp10Ref[2].y());
        mz[1][2] = (vp10Ref[2].z());
        mx[1][3] = (vp11Ref[1].x());
        my[1][3] = (vp11Ref[1].y());
        mz[1][3] = (vp11Ref[1].z());

        // Ferguson patch: twist vectors (second order partial derivatives)
        // are all 0, as noted on [FOLE1992].11.3.1, equation [FOLE1992].11.84
        mx[2][2] = 0;
        my[2][2] = 0;
        mz[2][2] = 0;
        mx[2][3] = 0;
        my[2][3] = 0;
        mz[2][3] = 0;
        mx[3][2] = 0;
        my[3][2] = 0;
        mz[3][2] = 0;
        mx[3][3] = 0;
        my[3][3] = 0;
        mz[3][3] = 0;

        // Final result
        geometryMatrixX = Matrix4x4d.copyOf(mx);
        geometryMatrixY = Matrix4x4d.copyOf(my);
        geometryMatrixZ = Matrix4x4d.copyOf(mz);
        //printGeometryMatrices();
    }

    /**
    This method evaluates current patch position in the parameter space 
    position (s, t), computing the equation set 11.76 in [FOLE1992].

    The following class attributes are used:
    <UL>
      <LI> sParameterMatrix  Column vector for storing s parameter polynomial as
      explain in section [FOLE1992].11.3
      <LI> tParameterMatrix Row vector for storing t parameter polynomial
      <LI> basisMatrix  Patch's blending function
      <LI> transposedBasisMatrix M's transpose
      <LI> geometryMatrixX Geometry matrix for x
      <LI> geometryMatrixY Geometry matrix for y
      <LI> geometryMatrixZ Geometry matrix for z
    </UL>

    PRE: calculateMAtrices() should be called before calling this method.
    @param s parameter in the first direction, in [0, 1]
    @param t parameter in the second direction, in [0, 1]
    @return the point of the patch at (s, t)
    */
    public Vector3Dd evaluate(double s, double t)
    {
        sParameterMatrix = sParameterMatrix
            .withVal(0, 0, s * s * s)
            .withVal(0, 1, s * s)
            .withVal(0, 2, s)
            .withVal(0, 3, 1);

        tParameterMatrix = tParameterMatrix
            .withVal(0, 0, t * t * t)
            .withVal(1, 0, t * t)
            .withVal(2, 0, t)
            .withVal(3, 0, 1);

        Matrix4x4d S_M_Gx_Mt_MATRIX = sParameterMatrix.multiply(coefficientMatrixX);
        Matrix4x4d S_M_Gy_Mt_MATRIX = sParameterMatrix.multiply(coefficientMatrixY);
        Matrix4x4d S_M_Gz_Mt_MATRIX = sParameterMatrix.multiply(coefficientMatrixZ);
        Matrix4x4d Qx_MATRIX = S_M_Gx_Mt_MATRIX.multiply(tParameterMatrix);
        Matrix4x4d Qy_MATRIX = S_M_Gy_Mt_MATRIX.multiply(tParameterMatrix);
        Matrix4x4d Qz_MATRIX = S_M_Gz_Mt_MATRIX.multiply(tParameterMatrix);

        // The result is a 1x1 matrix.
        return new Vector3Dd(Qx_MATRIX.get(0, 0), Qy_MATRIX.get(0, 0), Qz_MATRIX.get(0, 0));
    }

    /**
    Former output parameter form of `evaluate(double, double)`. `Vector3Dd` is
    immutable, so the given vector can not receive the point: use the returned
    one (as the TypeScript port does).
    @param p ignored
    @param s parameter in the first direction, in [0, 1]
    @param t parameter in the second direction, in [0, 1]
    @return the point of the patch at (s, t)
    @deprecated use `evaluate(double, double)`
    */
    @Deprecated
    public Vector3Dd evaluate(Vector3Dd p, double s, double t)
    {
        return evaluate(s, t);
    }

    public Vector3Dd evaluateTangent(double s, double t)
    {
        sDerivativeParameterMatrix = sDerivativeParameterMatrix
            .withVal(0, 0, 3 * s * s)
            .withVal(0, 1, 2 * s)
            .withVal(0, 2, 1)
            .withVal(0, 3, 0);
        tParameterMatrix = tParameterMatrix
            .withVal(0, 0, t * t * t)
            .withVal(1, 0, t * t)
            .withVal(2, 0, t)
            .withVal(3, 0, 1);

        Matrix4x4d S_M_Gx_Mt_MATRIX = sDerivativeParameterMatrix.multiply(coefficientMatrixX);
        Matrix4x4d S_M_Gy_Mt_MATRIX = sDerivativeParameterMatrix.multiply(coefficientMatrixY);
        Matrix4x4d S_M_Gz_Mt_MATRIX = sDerivativeParameterMatrix.multiply(coefficientMatrixZ);
        Matrix4x4d Qx_MATRIX = S_M_Gx_Mt_MATRIX.multiply(tParameterMatrix);
        Matrix4x4d Qy_MATRIX = S_M_Gy_Mt_MATRIX.multiply(tParameterMatrix);
        Matrix4x4d Qz_MATRIX = S_M_Gz_Mt_MATRIX.multiply(tParameterMatrix);

        // The result is a 1x1 matrix.
        Vector3Dd result = new Vector3Dd();

        result = new Vector3Dd(Qx_MATRIX.get(0, 0), Qy_MATRIX.get(0, 0), Qz_MATRIX.get(0, 0));
        result = result.normalized();

        return result;
    }

    public Vector3Dd evaluateBinormal(double s, double t)
    {
        sParameterMatrix = sParameterMatrix
            .withVal(0, 0, s * s * s)
            .withVal(0, 1, s * s)
            .withVal(0, 2, s)
            .withVal(0, 3, 1);

        tDerivativeParameterMatrix = tDerivativeParameterMatrix
            .withVal(0, 0, 3 * t * t)
            .withVal(1, 0, 2 * t)
            .withVal(2, 0, 1)
            .withVal(3, 0, 0);

        Matrix4x4d S_M_Gx_Mt_MATRIX = sParameterMatrix.multiply(coefficientMatrixX);
        Matrix4x4d S_M_Gy_Mt_MATRIX = sParameterMatrix.multiply(coefficientMatrixY);
        Matrix4x4d S_M_Gz_Mt_MATRIX = sParameterMatrix.multiply(coefficientMatrixZ);
        Matrix4x4d Qx_MATRIX = S_M_Gx_Mt_MATRIX.multiply(tDerivativeParameterMatrix);
        Matrix4x4d Qy_MATRIX = S_M_Gy_Mt_MATRIX.multiply(tDerivativeParameterMatrix);
        Matrix4x4d Qz_MATRIX = S_M_Gz_Mt_MATRIX.multiply(tDerivativeParameterMatrix);

        // The results are 1x1 matrices.
        Vector3Dd result = new Vector3Dd();
        result = new Vector3Dd(Qx_MATRIX.get(0, 0), Qy_MATRIX.get(0, 0), Qz_MATRIX.get(0, 0));
        result = result.normalized();

        return result;
    }

    /**
    This method evaluates current patch gradient in the parameter space 
    position (s, t), computing the patch normal as explain in section 
    [FOLE1992].11.3.4.

    The following class attributes are used:
    <UL>
      <LI> sParameterMatrix  Column vector for storing s parameter polynomial as
      explain in section [FOLE1992].11.3
      <LI> tParameterMatrix Row vector for storing t parameter polynomial
      <LI> basisMatrix  Patch's blending function
      <LI> transposedBasisMatrix M's transpose
      <LI> geometryMatrixX Geometry matrix for x
      <LI> geometryMatrixY Geometry matrix for y
      <LI> geometryMatrixZ Geometry matrix for z
    </UL>

    PRE: calculateMAtrices() should be called before calling this method.
    @param n
    @param s
    @param t
    */
    public Vector3Dd evaluateNormal(double s, double t)
    {
        Vector3Dd dQds;
        Vector3Dd dQdt;

        dQds = evaluateTangent(s, t);
        dQdt = evaluateBinormal(s, t);

        Vector3Dd nn = dQds.crossProduct(dQdt);
        nn = nn.normalized();

        return nn;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doIntersectionFirstHit.

    Check the discusion in [WAYN1990] about solving this problem. This
    implementation follows the subdivision strategy of POV-Ray's
    bicubic_patch (as replicated on povCpp): the patch is converted to Bezier
    form and recursively subdivided into nearly flat sub-patches, organized on
    a tree of bounding spheres. Hits against the flat sub-patches are then
    refined with Newton iterations over the exact surface.
    @param r ray to test
    @return a copy of given ray with its t set at the nearest intersection,
    or null if the ray misses the patch
    */
    /// OWN (return): new object; the caller holds it.
    public Ray doIntersectionFirstHit(Ray r) {
        /// BORROW: result of `ParametricBiCubicPatch.getRayIntersector`; valid in this method.
        _ParametricBiCubicPatchIntersector intersectorRef = getRayIntersector();
        if ( r == null || intersectorRef == null ) {
            return null;
        }
        _ParametricBiCubicPatchIntersector.PatchHit hit = intersectorRef.intersect(r);
        if ( hit == null ) {
            return null;
        }
        return r.withT(hit.getT());
    }

    /// BORROW: `outHitRef`: valid during the call.
    @Override
    public boolean doIntersectionFirstHit(Ray inRay, RayHit outHitRef)
    {
        /// BORROW: result of `ParametricBiCubicPatch.getRayIntersector`; valid in this method.
        _ParametricBiCubicPatchIntersector intersectorRef = getRayIntersector();
        if ( inRay == null || intersectorRef == null ) {
            return false;
        }
        _ParametricBiCubicPatchIntersector.PatchHit hit =
            intersectorRef.intersect(inRay);
        if ( hit == null ) {
            return false;
        }

        if ( outHitRef != null ) {
            if ( outHitRef.shouldStoreRay() || outHitRef.needsAnySurfaceData() ) {
                Ray hitRay = inRay.withT(hit.getT());
                outHitRef.setRay(hitRay);
                if ( outHitRef.needsAnySurfaceData() ) {
                    fillHitInformation(intersectorRef, hit, inRay, outHitRef);
                }
            }
            else {
                outHitRef.setHitDistance(hit.getT());
            }
        }
        return true;
    }

    /**
    Check the general interface contract in superclass method
    Geometry.doExtraInformation.

    Since a patch surface point can not be mapped back to its (s, t)
    parameters in closed form, the ray is intersected again and the
    information reported is the one for the nearest hit.
    @param inRay ray that intersects current patch
    @param intT ray parameter at the intersection point
    @param outDataRef receives the intersection details
    */
    /// BORROW: `outDataRef`: valid during the call.
    @Override
    public void
    doExtraInformation(Ray inRay, double intT,
                                   RayHit outDataRef) {
        /// BORROW: result of `ParametricBiCubicPatch.getRayIntersector`; valid in this method.
        _ParametricBiCubicPatchIntersector intersectorRef = getRayIntersector();
        if ( inRay == null || outDataRef == null || intersectorRef == null ) {
            return;
        }
        _ParametricBiCubicPatchIntersector.PatchHit hit =
            intersectorRef.intersect(inRay);
        if ( hit == null ) {
            if ( outDataRef.needsPoint() ) {
                outDataRef.setPoint(new Vector3Dd(
                    inRay.getOrigin().x() + intT*inRay.getDirection().x(),
                    inRay.getOrigin().y() + intT*inRay.getDirection().y(),
                    inRay.getOrigin().z() + intT*inRay.getDirection().z()));
            }
            return;
        }
        fillHitInformation(intersectorRef, hit, inRay, outDataRef);
    }

    /**
    Fills point, normal, tangent and (s, t) texture coordinates for a hit.
    The normal is oriented against the ray direction, as the patch is an
    open surface.
    */
    /// BORROW: `outDataRef`: valid during the call.
    private static void fillHitInformation(
        _ParametricBiCubicPatchIntersector intersector,
        _ParametricBiCubicPatchIntersector.PatchHit hit,
        Ray inRay,
        RayHit outDataRef)
    {
        if ( outDataRef.needsPoint() ) {
            outDataRef.setPoint(new Vector3Dd(hit.getPointX(), hit.getPointY(), hit.getPointZ()));
        }
        if ( !outDataRef.needsNormal() && !outDataRef.needsTangent() &&
             !outDataRef.needsTextureCoordinates() ) {
            return;
        }

        double[] derivatives = new double[9];
        intersector.evaluate(hit.getU(), hit.getV(), derivatives);
        Vector3Dd dQds = new Vector3Dd(
            derivatives[3], derivatives[4], derivatives[5]);
        Vector3Dd dQdt = new Vector3Dd(
            derivatives[6], derivatives[7], derivatives[8]);
        Vector3Dd triangleNormal = new Vector3Dd(
            hit.getTriangleNx(), hit.getTriangleNy(), hit.getTriangleNz());

        Vector3Dd normal = dQds.crossProduct(dQdt);
        if ( normal.length() <= VSDK.EPSILON * VSDK.EPSILON ) {
            // Degenerated parameterization (i.e. collapsed patch border)
            normal = triangleNormal;
        }
        normal = normal.normalized();
        if ( normal.dotProduct(inRay.getDirection()) > 0 ) {
            normal = normal.multiply(-1);
        }

        if ( outDataRef.needsNormal() ) {
            outDataRef.setNormal(normal);
        }
        if ( outDataRef.needsTangent() ) {
            Vector3Dd tangent = dQds;
            if ( tangent.length() <= VSDK.EPSILON * VSDK.EPSILON ) {
                tangent = dQdt;
            }
            outDataRef.setTangent(tangent.normalized());
        }
        if ( outDataRef.needsTextureCoordinates() ) {
            outDataRef.setU(hit.getU());
            outDataRef.setV(hit.getV());
        }
    }

    @Override
    public void getBounds(GeometryBounds result)
    {
        /// BORROW: result of `ParametricBiCubicPatch.getRayIntersector`; valid in this method.
        final _ParametricBiCubicPatchIntersector intersectorRef = getRayIntersector();
        if ( intersectorRef == null ) {
            result.setEmpty();
            return;
        }
        intersectorRef.getBounds(result);
    }

    /** 
    Returns a bounding volume minmax for current patch. When the patch has
    been built, this is the minmax of its equivalent Bezier control net, which
    contains the whole patch by the convex hull property.
    @return a new 6 valued double array containing the coordinates of a min-max
    bounding box for current geometry.
    */
    /// OWN (return): new object; the caller holds it.
    @Override
    public double[] getMinMax() {
        /// BORROW: result of `ParametricBiCubicPatch.getRayIntersector`; valid in this method.
        _ParametricBiCubicPatchIntersector intersectorRef = getRayIntersector();
        if ( intersectorRef != null ) {
            return intersectorRef.getMinMax();
        }
        else if ( contourCurve != null ) {
            return contourCurve.getMinMax();
        }
        else {
            // This gives convex hull's minmax
            double minX = Double.MAX_VALUE;
            double minY = Double.MAX_VALUE;
            double minZ = Double.MAX_VALUE;
            double maxX = -Double.MAX_VALUE;
            double maxY = -Double.MAX_VALUE;
            double maxZ = -Double.MAX_VALUE;
            /// OWN: returned to the caller.
            double minMax[] = new double[6];
            int i, j;

            for ( i = 0; i < 4; i++ ) {
                for ( j = 0; j < 4; j++ ) {
                    Vector3Dd p = controlMeshPoints[i][j];

                    if ( p.x() < minX ) minX = p.x();
                    if ( p.y() < minY ) minY = p.y();
                    if ( p.z() < minZ ) minZ = p.z();
                    if ( p.x() > maxX ) maxX = p.x();
                    if ( p.y() > maxY ) maxY = p.y();
                    if ( p.z() > maxZ ) maxZ = p.z();
                }
            }
            minMax[0] = minX;
            minMax[1] = minY;
            minMax[2] = minZ;
            minMax[3] = maxX;
            minMax[4] = maxY;
            minMax[5] = maxZ;
            return minMax;
        }
    }


    /**
    Exports an approximation of the patch as a mesh of quadrilaterals: the
    patch is evaluated on a grid of `getApproximationSteps()` x
    `getApproximationSteps()` cells of its parameters (s, t) in [0, 1] x
    [0, 1], so the lines of the mesh are isoparametric lines of the patch.
    @return a new mesh
    */
    /// OWN (return): new object; the caller holds it.
    public QuadMesh exportToQuadMesh()
    {
        int steps = Math.max(1, getApproximationSteps());
        int n = steps + 1;
        /// OWN: returned to the caller.
        QuadMesh mesh = new QuadMesh();
        double[] positions;
        int i;
        int j;
        int index;

        mesh.initVertexPositionsArray(n*n);
        positions = mesh.getVertexPositions();
        for ( i = 0; i < n; i++ ) {
            double s = (double)i / steps;
            for ( j = 0; j < n; j++ ) {
                Vector3Dd p = evaluate(s, (double)j / steps);
                index = i*n + j;
                positions[3*index] = p.x();
                positions[3*index+1] = p.y();
                positions[3*index+2] = p.z();
            }
        }
        mesh.initQuadArrays(steps*steps);
        index = 0;
        for ( i = 0; i < steps; i++ ) {
            for ( j = 0; j < steps; j++ ) {
                mesh.setQuadAt(index, i*n + j, (i+1)*n + j, (i+1)*n + j+1,
                    i*n + j+1);
                index++;
            }
        }
        return mesh;
    }

    public Matrix4x4d getGeometryMatrixX()
    {
        return geometryMatrixX;
    }

    public Matrix4x4d getGeometryMatrixY()
    {
        return geometryMatrixY;
    }

    public Matrix4x4d getGeometryMatrixZ()
    {
        return geometryMatrixZ;
    }

    /// BORROW (return): attribute `contourCurve`.
    public ParametricCurve getContourCurve()
    {
        return contourCurve;
    }

    /// OWN: `value`: kept in attribute `contourCurve`; released with this patch; may be null.
    public void setContourCurve(ParametricCurve value)
    {
        contourCurve = value;
    }
}
