#ifndef __REFINEMENT_WORKSPACE__
#define __REFINEMENT_WORKSPACE__

#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinVisibilityWorkspace.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/FormFactorWorkspace.h"

class ScratchVisibilityWorkspace;

/**
The scratch of the serial hierarchical refinement: the visibility, form factor
and scratch visibility workspaces of the solver state. Nothing is owned. The
workers of a parallel Jacobi iteration have a RefinementWorker each.
*/
class RefinementWorkspace {
  private:
    /// BORROW: owned by the state; must outlive this workspace; never deleted here.
    GalerkinVisibilityWorkspace *visibilityWorkspaceRef;
    /// BORROW: owned by the state; must outlive this workspace; never deleted here.
    FormFactorWorkspace *formFactorWorkspaceRef;
    /// BORROW: owned by the state; must outlive this workspace; never deleted here.
    ScratchVisibilityWorkspace *scratchVisibilityWorkspaceRef;

  public:
    /// BORROW: `inVisibilityWorkspaceRef`: kept in attribute `visibilityWorkspaceRef` (see its
    /// owner); never deleted here.
    /// BORROW: `inFormFactorWorkspaceRef`: kept in attribute `formFactorWorkspaceRef` (see its
    /// owner); never deleted here.
    /// BORROW: `inScratchVisibilityWorkspaceRef`: kept in attribute `scratchVisibilityWorkspaceRef`
    /// (see its owner); never deleted here.
    RefinementWorkspace(
        GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef,
        FormFactorWorkspace *inFormFactorWorkspaceRef,
        ScratchVisibilityWorkspace *inScratchVisibilityWorkspaceRef);

    /// BORROW (return): attribute `visibilityWorkspaceRef`; never deleted by the caller.
    GalerkinVisibilityWorkspace *getVisibilityWorkspace() const;
    /// BORROW (return): attribute `formFactorWorkspaceRef`; never deleted by the caller.
    FormFactorWorkspace *getFormFactorWorkspace() const;

    /** nullptr unless the clustering strategy is Z-visibility */
    /// BORROW (return): attribute `scratchVisibilityWorkspaceRef`; never deleted by the caller.
    ScratchVisibilityWorkspace *getScratchVisibilityWorkspace() const;
};

inline
RefinementWorkspace::RefinementWorkspace(
    GalerkinVisibilityWorkspace *inVisibilityWorkspaceRef,
    FormFactorWorkspace *inFormFactorWorkspaceRef,
    ScratchVisibilityWorkspace *inScratchVisibilityWorkspaceRef) :
    visibilityWorkspaceRef(inVisibilityWorkspaceRef),
    formFactorWorkspaceRef(inFormFactorWorkspaceRef),
    scratchVisibilityWorkspaceRef(inScratchVisibilityWorkspaceRef)
{
}

inline GalerkinVisibilityWorkspace *
RefinementWorkspace::getVisibilityWorkspace() const {
    return visibilityWorkspaceRef;
}

inline FormFactorWorkspace *
RefinementWorkspace::getFormFactorWorkspace() const {
    return formFactorWorkspaceRef;
}

inline ScratchVisibilityWorkspace *
RefinementWorkspace::getScratchVisibilityWorkspace() const {
    return scratchVisibilityWorkspaceRef;
}

#endif
