/**
Higher order approximations for Galerkin radiosity
*/

#ifndef __GALERKIN_BASIS__
#define __GALERKIN_BASIS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

/**
All bases are orthonormal on their standard domain
*/
class GalerkinBasis {
  public:
    static constexpr int MAX_BASIS_SIZE = 10;

  private:
    /// BORROW: `parentRef`, `parentCoefficientsRef`, `childRef`, `childCoefficientsRef`: valid
    /// during the call; never deleted here.
    static void
    pull(
        const GalerkinElement *parentRef,
        ColorRgb *parentCoefficientsRef,
        const GalerkinElement *childRef,
        const ColorRgb *childCoefficientsRef,
        double epsilon);

    /// BORROW: `elementRef`, `BdownRef`, `BupRef`, `galerkinStateRef`: valid during the call; never
    /// deleted here.
    static void
    pushPullRadianceRecursive(
        GalerkinElement *elementRef,
        ColorRgb *BdownRef,
        ColorRgb *BupRef,
        GalerkinState *galerkinStateRef,
        double epsilon);

    /// BORROW: `parentBasisRef`, `childBasisRef`, `upTransformRef`, `cubatureRuleRef`, `filterRef`:
    /// valid during the call; never deleted here.
    static void
    computeFilterCoefficients(
        const GalerkinBasis *parentBasisRef,
        int parentSize,
        const GalerkinBasis *childBasisRef,
        int childSize,
        const Matrix2x2 *upTransformRef,
        const CubatureRule *cubatureRuleRef,
        double filterRef[MAX_BASIS_SIZE][MAX_BASIS_SIZE]);

    /// BORROW: string constant; never deleted.
    const char *descriptionRef; // For debugging
    int size; // Number of basis functions

    // function[alpha](u,v) evaluates phi_\alpha at (u, v)
    double (*function[MAX_BASIS_SIZE])(double u, double v);

    // Push-pull filter coefficients for regular subdivision.
    // regular_filter[sigma][alpha][beta] is the filter coefficient
    // relating basis function alpha on the parent element with
    // basis function beta on the regular sub-element with index
    // sigma. See PushRadiance() and PullRadiance() in basis.c
    double regularFilter[4][MAX_BASIS_SIZE][MAX_BASIS_SIZE];

  public:
    // The push-pull filter coefficients start at zero, they are computed later
    /// BORROW: `descriptionRef`: kept in attribute `descriptionRef` (see its owner); never deleted
    /// here.
    GalerkinBasis(
        const char *descriptionRef,
        int size,
        double (*const (&inFunction)[MAX_BASIS_SIZE])(double u, double v));

    /// BORROW (return): attribute `descriptionRef`; never deleted by the caller.
    const char *getDescription() const { return descriptionRef; }
    int getSize() const { return size; }
    double (*getFunction(int alpha) const)(double u, double v) { return function[alpha]; }
    double getRegularFilter(int sigma, int alpha, int beta) const { return regularFilter[sigma][alpha][beta]; }

    /// BORROW: `elementRef`, `coefficientsRef`: valid during the call; never deleted here.
    static ColorRgb
    radianceAtPoint(
        const GalerkinElement *elementRef,
        const ColorRgb *coefficientsRef,
        double u,
        double v);

    /// BORROW: `elementRef`, `parentCoefficientsRef`, `childRef`, `childCoefficientsRef`: valid
    /// during the call; never deleted here.
    static void
    push(
        const GalerkinElement *elementRef,
        const ColorRgb *parentCoefficientsRef,
        const GalerkinElement *childRef,
        ColorRgb *childCoefficientsRef,
        double epsilon);

    /// BORROW: `topRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void pushPullRadiance(GalerkinElement *topRef, GalerkinState *galerkinStateRef, double epsilon);

    /// BORROW: `basisRef`, `upTransformRef`, `cubaRuleRef`: valid during the call; never deleted
    /// here.
    static void
    computeRegularFilterCoefficients(
        GalerkinBasis *basisRef,
        const Matrix2x2 upTransformRef[],
        const CubatureRule *cubaRuleRef);

    /// BORROW (return): address of `instance`; never deleted by the caller.
    static const GalerkinBasis *basisForVertexCount(int numberOfVertices);
    /// BORROW (return): address of `instance`; never deleted by the caller.
    static GalerkinBasis *mutableBasisForVertexCount(int numberOfVertices);
};

#endif
