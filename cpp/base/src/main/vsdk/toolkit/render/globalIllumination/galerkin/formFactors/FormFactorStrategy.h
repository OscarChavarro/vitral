/**
All kind of form factor computations
*/

#ifndef __FORM_FACTOR_STRATEGY__
#define __FORM_FACTOR_STRATEGY__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinCandidateList.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRole.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShadowCache.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class FormFactorStrategy {
  private:
    // Start of the search of the minimum and maximum of the kernel over the cubature nodes
    static constexpr double KERNEL_BOUND_START = 1e30;

    /// BORROW: `shadowCacheRef`, `visibilityWorkspaceRef`, `formFactorWorkspaceRef`, `xRef`,
    /// `yRef`, `shadowGeometryListRef`, `galerkinStateRef`: valid during the call; never deleted
    /// here.
    /// ARENA: `receiverElementRef`, `sourceElementRef`: element of the `GalerkinElementTable` of
    /// the state; deleted with its tree by the solver.
    static double
    evaluatePointsPairKernel(
        ShadowCache *shadowCacheRef,
        GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
        FormFactorWorkspace *formFactorWorkspaceRef,
        const Vector3Dd *xRef,
        const Vector3Dd *yRef,
        const GalerkinElement *receiverElementRef,
        const GalerkinElement *sourceElementRef,
        const GalerkinCandidateList *shadowGeometryListRef,
        bool isSceneGeometry,
        bool isClusteredGeometry,
        const GalerkinState *galerkinStateRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

    /// BORROW: `twoPatchesInteractionRef`, `receiverCubatureRuleRef`, `sourceCubatureRuleRef`,
    /// `GxyRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    doHigherOrderAreaToAreaFormFactor(
        Interaction *twoPatchesInteractionRef,
        const CubatureRule *receiverCubatureRuleRef,
        const CubatureRule *sourceCubatureRuleRef,
        const double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinState *galerkinStateRef);

    /// BORROW: `receiverCubatureRuleRef`, `receiverElementRef`, `sourceRadianceRef`,
    /// `deltaRadianceRef`, `linkRef`: valid during the call; never deleted here.
    static inline void
    computeInteractionError(
        const CubatureRule *receiverCubatureRuleRef,
        const GalerkinElement *receiverElementRef,
        double gMin,
        double gMax,
        const ColorRgb *sourceRadianceRef,
        double deltaRadianceRef[][3],
        Interaction *linkRef);

    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`, `sourceElementRef`,
    /// `receiverElementRef`, `sourceBasisRef`, `receiverBasisRef`, `sourceRadianceRef`, `gMinRef`,
    /// `gMaxRef`, `deltaRadianceRef`, `twoPatchesInteractionRef`: valid during the call; never
    /// deleted here.
    static inline void
    computeInteractionFormFactor(
        const CubatureRule *receiverCubatureRuleRef,
        const CubatureRule *sourceCubatureRuleRef,
        const double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        const GalerkinElement *sourceElementRef,
        const GalerkinElement *receiverElementRef,
        const GalerkinBasis *sourceBasisRef,
        const GalerkinBasis *receiverBasisRef,
        const ColorRgb *sourceRadianceRef,
        double *gMinRef,
        double *gMaxRef,
        double deltaRadianceRef[][3],
        Interaction *twoPatchesInteractionRef);

  public:
    /// BORROW: `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`: valid during the call;
    /// never deleted here.
    static void
    boundPointToAreaFormFactors(
        const CubatureRule *receiverCubatureRuleRef,
        const CubatureRule *sourceCubatureRuleRef,
        double sourceArea,
        double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    /// BORROW: `rayRef`, `candidatesRef`, `visibilityWorkspaceRef`, `shadowStatisticsRef`,
    /// `shadowCacheRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static int
    shadowTestDiscretization(
        Ray *rayRef,
        const GalerkinCandidateList *candidatesRef,
        GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
        RenderRayStatistics *shadowStatisticsRef,
        ShadowCache *shadowCacheRef,
        double minimumDistance,
        bool isSceneGeometry,
        bool isClusteredGeometry,
        const GalerkinState *galerkinStateRef,
        const GalerkinRayExclusions &exclusions,
        double epsilon);

    /// BORROW: `elementRef`, `galerkinStateRef`, `crRef`, `xRef`: valid during the call; never
    /// deleted here.
    static void
    determineNodes(
        const GalerkinElement *elementRef,
        GalerkinRole role,
        const GalerkinState *galerkinStateRef,
        const CubatureRule **crRef,
        Vector3Dd xRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES]);

    /// BORROW: `directionRef`: valid during the call; never deleted here.
    static double
    directionBetweenNodes(const Vector3Dd &x, const Vector3Dd &y, Vector3Dd *directionRef, double epsilon);

    /// BORROW: `receiverElementRef`, `sourceElementRef`: valid during the call; never deleted here.
    static double
    unoccludedKernel(
        const Vector3Dd &direction,
        double distance,
        const GalerkinElement *receiverElementRef,
        const GalerkinElement *sourceElementRef);

    /// BORROW: `receiverElementRef`, `sourceElementRef`: valid during the call; never deleted here.
    static bool
    isDegeneratePair(const GalerkinElement *receiverElementRef, const GalerkinElement *sourceElementRef);

    /// BORROW: `linkRef`: valid during the call; never deleted here.
    static void
    setDegenerateFormFactor(Interaction *linkRef);

    /// BORROW: `receiverElementRef`, `sourceElementRef`, `galerkinStateRef`: valid during the call;
    /// never deleted here.
    static GalerkinRayExclusions
    exclusionsOf(
        const GalerkinElement *receiverElementRef,
        const GalerkinElement *sourceElementRef,
        const GalerkinState *galerkinStateRef);

    /// BORROW: `linkRef`, `receiverCubatureRuleRef`, `sourceCubatureRuleRef`, `GxyRef`,
    /// `galerkinStateRef`: valid during the call; never deleted here.
    static void
    completeFormFactor(
        Interaction *linkRef,
        const CubatureRule *receiverCubatureRuleRef,
        const CubatureRule *sourceCubatureRuleRef,
        double GxyRef[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES],
        double maximumKernelValue,
        unsigned visibilityCount,
        bool occludersTested,
        const GalerkinState *galerkinStateRef);

    /// BORROW: `linkRef`: valid during the call; never deleted here.
    static void keepHiddenCluster(Interaction *linkRef, double unoccludedKernelValue);

    /**
    Warns that two cubature nodes of an element pair are too close to interact
    */
    /// BORROW: `receiverElementRef`, `sourceElementRef`: valid during the call; never deleted here.
    static void
    reportNodesTooClose(const GalerkinElement *receiverElementRef, const GalerkinElement *sourceElementRef);

    /// BORROW: `visibilityWorkspaceRef`, `formFactorWorkspaceRef`, `geometryShadowListRef`,
    /// `linkRef`, `galerkinStateRef`: valid during the call; never deleted here.
    static void
    computeAreaToAreaFormFactorVisibility(
        GalerkinVisibilityWorkspace *visibilityWorkspaceRef,
        FormFactorWorkspace *formFactorWorkspaceRef,
        const GalerkinCandidateList *geometryShadowListRef,
        bool isSceneGeometry,
        bool isClusteredGeometry,
        Interaction *linkRef,
        const GalerkinState *galerkinStateRef,
        double epsilon);
};

#endif
