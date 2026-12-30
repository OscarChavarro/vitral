/**
Higher order approximations for Galerkin radiosity
*/

package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix2x2;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinIterationMethod;

/**
All bases are orthonormal on their standard domain
*/
public class GalerkinBasis {
    public static final int MAX_BASIS_SIZE = 10;

    public interface BasisFunction {
        double evaluate(double u, double v);
    }

    private String description; // For debugging
    private int size; // Number of basis functions

    // function[alpha](u,v) evaluates phi_\alpha at (u, v)
    /// SHARED: functions without state; immutable after construction.
    private BasisFunction[] function = new BasisFunction[MAX_BASIS_SIZE];

    // Push-pull filter coefficients for regular subdivision.
    // regular_filter[sigma][alpha][beta] is the filter coefficient
    // relating basis function alpha on the parent element with
    // basis function beta on the regular sub-element with index
    // sigma. See PushRadiance() and PullRadiance() in basis.c
    private double[][][] regularFilter = new double[4][MAX_BASIS_SIZE][MAX_BASIS_SIZE];

    public GalerkinBasis(String description, int size, BasisFunction[] inFunction) {
        this.description = description;
        this.size = size;
        for ( int alpha = 0; alpha < MAX_BASIS_SIZE; alpha++ ) {
            function[alpha] = inFunction[alpha];
        }
    }

    public String getDescription() {
        return description;
    }

    public int getSize() {
        return size;
    }

    public BasisFunction getFunction(int alpha) {
        return function[alpha];
    }

    public double getRegularFilter(int sigma, int alpha, int beta) {
        return regularFilter[sigma][alpha][beta];
    }

    /// BORROW: `elementRef`, `coefficientsRef`: valid during the call.
    public static ColorRgb radianceAtPoint(
        GalerkinElement elementRef,
        ColorRgbCell[] coefficientsRef,
        double u,
        double v)
    {
        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this method.
        GalerkinBasis basisRef = GalerkinBasis.basisForVertexCount(elementRef.getFace().getNumberOfVertices());

        double radR = 0.0;
        double radG = 0.0;
        double radB = 0.0;
        if ( coefficientsRef == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        for ( int i = 0; i < elementRef.getBasisSize(); i++ ) {
            double evaluatedTerm = (double)basisRef.function[i].evaluate(u, v);
            radR += evaluatedTerm * coefficientsRef[i].getR();
            radG += evaluatedTerm * coefficientsRef[i].getG();
            radB += evaluatedTerm * coefficientsRef[i].getB();
        }
        return new ColorRgb(radR, radG, radB);
    }

    /// BORROW: `elementRef`, `parentCoefficientsRef`, `childRef`, `childCoefficientsRef`: valid
    /// during the call.
    public static void push(
        GalerkinElement elementRef,
        ColorRgbCell[] parentCoefficientsRef,
        GalerkinElement childRef,
        ColorRgbCell[] childCoefficientsRef,
        double epsilon)
    {
        int sigma = childRef.getChildNumber() & 0xFF;

        if ( elementRef.isCluster() ) {
            // Clusters have only irregular sub-elements and a constant
            // approximation is used on them
            ColorRgbMath.arrayClear(childCoefficientsRef, childRef.getBasisSize());
            childCoefficientsRef[0].set(parentCoefficientsRef[0]);
            return;
        }

        if ( sigma < 0 || sigma > 3 ) {
            Logger.reportMessage(null, Logger.ERROR, "stochasticJacobiPush", "Not yet implemented for non-regular subdivision");
            ColorRgbMath.arrayClear(childCoefficientsRef, childRef.getBasisSize());
            childCoefficientsRef[0].set(parentCoefficientsRef[0]);
            return;
        }

        // Parent and child basis should be the same
        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this method.
        GalerkinBasis basisRef = GalerkinBasis.basisForVertexCount(childRef.getFace().getNumberOfVertices());
        for ( int beta = 0; beta < childRef.getBasisSize(); beta++ ) {
            childCoefficientsRef[beta].clear();
            for ( int alpha = 0; alpha < elementRef.getBasisSize(); alpha++ ) {
                double f = basisRef.regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon ) {
                    childCoefficientsRef[beta].set(childCoefficientsRef[beta].addScaled((double)f, parentCoefficientsRef[alpha]));
                }
            }
        }
    }

    /// BORROW: `topRef`, `galerkinStateRef`: valid during the call.
    public static void pushPullRadiance(GalerkinElement topRef, GalerkinState galerkinStateRef, double epsilon) {
        ColorRgbCell[] bdown = ColorRgbCell.newArray(MAX_BASIS_SIZE);
        ColorRgbCell[] bup = ColorRgbCell.newArray(MAX_BASIS_SIZE);
        ColorRgbMath.arrayClear(bdown, topRef.getBasisSize());
        pushPullRadianceRecursive(topRef, bdown, bup, galerkinStateRef, epsilon);
    }

    /// BORROW: `basisRef`, `upTransformRef`, `cubaRuleRef`: valid during the call.
    public static void computeRegularFilterCoefficients(
        GalerkinBasis basisRef,
        Matrix2x2[] upTransformRef,
        CubatureRule cubaRuleRef)
    {
        for ( int sigma = 0; sigma < 4; sigma++ ) {
            computeFilterCoefficients(
                basisRef,
                basisRef.size,
                basisRef,
                basisRef.size,
                upTransformRef[sigma],
                cubaRuleRef,
                basisRef.regularFilter[sigma]);
        }
    }

    /// BORROW (return): attribute `instance`.
    public static GalerkinBasis basisForVertexCount(int numberOfVertices) {
        if ( numberOfVertices == 3 ) {
            return BasisTriGalerkin.instance();
        }
        return BasisQuadGalerkin.instance();
    }

    /// BORROW (return): result of `GalerkinBasis.basisForVertexCount`.
    public static GalerkinBasis mutableBasisForVertexCount(int numberOfVertices) {
        return basisForVertexCount(numberOfVertices);
    }

    /// BORROW: `parentRef`, `parentCoefficientsRef`, `childRef`, `childCoefficientsRef`: valid
    /// during the call.
    private static void pull(
        GalerkinElement parentRef,
        ColorRgbCell[] parentCoefficientsRef,
        GalerkinElement childRef,
        ColorRgbCell[] childCoefficientsRef,
        double epsilon)
    {
        int sigma = childRef.getChildNumber() & 0xFF;

        if ( parentRef.isCluster() ) {
            // Clusters only have irregular sub-elements and a constant
            // radiance approximation is used on them
            ColorRgbMath.arrayClear(parentCoefficientsRef, parentRef.getBasisSize());
            parentCoefficientsRef[0].set(childCoefficientsRef[0].multiply(childRef.getArea() / parentRef.getArea()));
            return;
        }

        if ( sigma < 0 || sigma > 3 ) {
            Logger.reportMessage(null, Logger.ERROR, "stochasticJacobiPull", "Not yet implemented for non-regular subdivision");
            ColorRgbMath.arrayClear(parentCoefficientsRef, parentRef.getBasisSize());
            parentCoefficientsRef[0].set(childCoefficientsRef[0]);
            return;
        }

        // Parent and child basis should be the same
        /// BORROW: result of `GalerkinBasis.basisForVertexCount`; valid in this method.
        GalerkinBasis basisRef = GalerkinBasis.basisForVertexCount(childRef.getFace().getNumberOfVertices());
        for ( int alpha = 0; alpha < parentRef.getBasisSize(); alpha++ ) {
            parentCoefficientsRef[alpha].clear();
            for ( int beta = 0; beta < childRef.getBasisSize(); beta++ ) {
                double f = basisRef.regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon ) {
                    parentCoefficientsRef[alpha].set(parentCoefficientsRef[alpha].addScaled((double)f, childCoefficientsRef[beta]));
                }
            }
            parentCoefficientsRef[alpha].set(parentCoefficientsRef[alpha].multiply(0.25));
        }
    }

    /// BORROW: `elementRef`, `galerkinStateRef`: valid during the call.
    private static void pushPullRadianceRecursive(
        GalerkinElement elementRef,
        ColorRgbCell[] bdown,
        ColorRgbCell[] bup,
        GalerkinState galerkinStateRef,
        double epsilon)
    {
        // Re-normalize the received radiance at this level and add to Bdown
        for ( int i = 0; i < elementRef.getBasisSize(); i++ ) {
            bdown[i].set(bdown[i].addScaled(1.0 / elementRef.getArea(), elementRef.getReceivedRadiance()[i]));
            elementRef.getReceivedRadiance()[i].clear();
        }

        ColorRgbMath.arrayClear(bup, elementRef.getBasisSize());

        if ( elementRef.getRegularSubElements() == null && elementRef.getIrregularSubElements() == null ) {
            // Leaf-element, multiply with reflectivity at the lowest level
            ColorRgb rho = elementRef.getGalerkinState().topLevelElement(elementRef.getFaceIndex()).getRd().toColorRgb();
            for ( int i = 0; i < elementRef.getBasisSize(); i++ ) {
                bup[i].set(rho.multiply(bdown[i].toColorRgb()));
            }

            if ( galerkinStateRef.isJacobi()
                || galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ) {
                // Add self-emitted radiance. Bup is a new approximation of the total radiance
                // add this leaf element
                ColorRgb Ed = elementRef.getGalerkinState().topLevelElement(elementRef.getFaceIndex()).getEd().toColorRgb();
                bup[0].set(bup[0].add(Ed));
            }
        }

        if ( elementRef.getRegularSubElements() != null ) {
            // Regularly subdivided surface element
            for ( int i = 0; i < 4; i++ ) {
                /// ARENA: regular child of `elementRef`; released with its patch mesh.
                GalerkinElement childRef = elementRef.getRegularSubElements()[i];
                ColorRgbCell[] btmp = freshColorArray();
                ColorRgbCell[] bdown2 = freshColorArray();
                ColorRgbCell[] bup2 = freshColorArray();

                // 1. Push B-down to the i-th sub-element
                push(elementRef, bdown, childRef, bdown2, epsilon);

                // 2. Recursive call the push-pull for the sub-element
                pushPullRadianceRecursive(childRef, bdown2, btmp, galerkinStateRef, epsilon);

                // 3. Pull the radiance of the sub-element up to this level again
                pull(elementRef, bup2, childRef, btmp, epsilon);

                // 4. Add to Bup
                ColorRgbMath.arrayAdd(bup, bup2, elementRef.getBasisSize());
            }
        }

        if ( elementRef.getIrregularSubElements() != null ) {
            // A cluster or irregularly subdivided surface element
            for ( int i = 0; elementRef.getIrregularSubElements() != null && i < elementRef.getIrregularSubElements().size(); i++ ) {
                /// BORROW: element of a list; valid in this method.
                GalerkinElement subElementRef = elementRef.getIrregularSubElements().get(i);
                ColorRgbCell[] btmp = freshColorArray();
                ColorRgbCell[] bdown2 = freshColorArray();
                ColorRgbCell[] bup2 = freshColorArray();

                // 1. Push Bdown to the sub-element if a cluster (don't push to irregular
                // surface sub-elements)
                if ( elementRef.isCluster() ) {
                    push(elementRef, bdown, subElementRef, bdown2, epsilon);
                }
                else {
                    ColorRgbMath.arrayClear(bdown2, elementRef.getBasisSize());
                }

                // 2. Recursive call the push-pull for the sub-element
                pushPullRadianceRecursive(subElementRef, bdown2, btmp, galerkinStateRef, epsilon);

                // 3. Pull the radiance of the sub-element up to this level again
                pull(elementRef, bup2, subElementRef, btmp, epsilon);

                // 4. Add to Bup
                ColorRgbMath.arrayAdd(bup, bup2, elementRef.getBasisSize());
            }
        }

        if ( galerkinStateRef.isJacobi()
            || galerkinStateRef.getGalerkinIterationMethod() == GalerkinIterationMethod.GAUSS_SEIDEL ) {
            // Gathering method: Bup is new approximation of the total radiance at this level of detail
            ColorRgbMath.arrayCopy(elementRef.getRadiance(), bup, elementRef.getBasisSize());
        }
        else {
            // Shooting: add Bup to the total and un-shot radiance at this level
            ColorRgbMath.arrayAdd(elementRef.getRadiance(), bup, elementRef.getBasisSize());
            ColorRgbMath.arrayAdd(elementRef.getUnShotRadiance(), bup, elementRef.getBasisSize());
        }
    }

    /// BORROW: `parentBasisRef`, `childBasisRef`, `upTransformRef`, `cubatureRuleRef`, `filterRef`:
    /// valid during the call.
    private static void computeFilterCoefficients(
        GalerkinBasis parentBasisRef,
        int parentSize,
        GalerkinBasis childBasisRef,
        int childSize,
        Matrix2x2 upTransformRef,
        CubatureRule cubatureRuleRef,
        double[][] filterRef)
    {
        for ( int alpha = 0; alpha < parentSize; alpha++ ) {
            for ( int beta = 0; beta < childSize; beta++ ) {
                double x = 0.0;
                for ( int k = 0; k < cubatureRuleRef.getNumberOfNodes(); k++ ) {
                    Vector2Dd up = new Vector2Dd((double)cubatureRuleRef.getU(k), (double)cubatureRuleRef.getV(k));
                    up = upTransformRef.transformPoint(up);
                    x += cubatureRuleRef.getWeight(k)
                        * parentBasisRef.function[alpha].evaluate(up.x(), up.y())
                        * childBasisRef.function[beta].evaluate(cubatureRuleRef.getU(k), cubatureRuleRef.getV(k));
                }
                filterRef[alpha][beta] = x;
            }
        }
    }

    private static ColorRgbCell[] freshColorArray() {
        return ColorRgbCell.newArray(MAX_BASIS_SIZE);
    }
}
