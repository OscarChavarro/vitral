#ifndef __SKETCHPAD_CONSTRAINT_EVALUATOR__
#define __SKETCHPAD_CONSTRAINT_EVALUATOR__

class SketchpadEntity;
class SketchpadModel;

/**
Residuals of the constraints: 0 when satisfied, and otherwise near the
distance that something must move to satisfy it. This balance between the
types is part of the behavior of the solver.
*/
class SketchpadConstraintEvaluator {
  public:
    static const int MAXIMUM_RESIDUALS = 3;

    /**
    @return true if every variable has the kind that the type needs. While a
    constraint is being made it may have dummies
    */
    static bool hasVariables(const SketchpadModel &model, const SketchpadEntity &constraint);
    /** @return true if it has its variables and its variation; if not, it does nothing */
    static bool isActive(const SketchpadModel &model, const SketchpadEntity &constraint);

    /**
    @param outResidualsRef `MAXIMUM_RESIDUALS` numbers
    @return how many were set, or 0 when the constraint is not active
    */
    /// BORROW: `outResidualsRef`: valid during the call; never deleted here.
    static int evaluate(const SketchpadModel &model, const SketchpadEntity &constraint, double *outResidualsRef);

    /** @return the greatest absolute residual */
    static double evaluateError(const SketchpadModel &model, const SketchpadEntity &constraint);

    /**
    @return the variation that the present drawing satisfies best (its
    default when the user does not choose one)
    */
    static int findNearestVariation(const SketchpadModel &model, const SketchpadEntity &constraint);

    /** @return the distance that W, Y and the fixed 3D distance remember */
    static double measureSnapshot(const SketchpadModel &model, const SketchpadEntity &constraint);
};

#endif
