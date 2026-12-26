#ifndef __SKETCHPAD_SOLVER__
#define __SKETCHPAD_SOLVER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadSolveReport.h"
#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadSolverOptions.h"
#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadSolverProblem.h"

class SketchpadEntity;
class SketchpadModel;

/**
Satisfies the constraints of a picture by changing its variables as little as
possible (chapter VIII of the thesis):

1. One pass: a variable is free when it alone can satisfy all the constraints
   that it still has. Free variables are taken away with their constraints
   until nothing is left, and computed again in the opposite order.
2. Relaxation: when that order does not exist, each variable in turn is moved
   to reduce the error of its constraints, many times.
3. All the variables together, for what the relaxation does too slowly. This
   is modern and optional.

The order of the one pass is kept while the structure of the drawing does not
change, so an object can be used for every solve of a session.
*/
class SketchpadSolver {
  private:
    SketchpadSolverOptions options;

    // Of the structure in `cachedRevision`
    long cachedRevision;
    int cachedPictureId;
    /// BORROW: only compared, to know if the cache is of the same model; never used nor deleted.
    const SketchpadModel *cachedModelRef;
    java::ArrayList<int> cachedHeld;
    SketchpadSolverProblem problem;
    // What is left after taking away the free variables: they adapt to it
    SketchpadSolverProblem core;
    bool ordered;
    java::ArrayList<int> freeOrder;
    java::ArrayList< java::ArrayList<int> > freeConstraints;

    void prepare(SketchpadModel &model, int pictureId, const java::ArrayList<int> &held);
    void findFreedomOrder(SketchpadModel &model);
    bool runOnePass(SketchpadModel &model);
    bool runCore(SketchpadModel &model, double startTime, SketchpadSolveReport &report);
    void relax(SketchpadModel &model, const SketchpadSolverProblem &part, double startTime,
        SketchpadSolveReport &report);
    bool runSimultaneous(SketchpadModel &model, const SketchpadSolverProblem &part, int maximumSteps);
    double findGreatestResidual(const SketchpadModel &model, const java::ArrayList<int> &constraintIds) const;
    double sumSquares(const SketchpadModel &model, const java::ArrayList<int> &constraintIds) const;
    static void saveValues(const SketchpadModel &model, const java::ArrayList<int> &variables,
        java::ArrayList<double> &outValues);
    static void restoreValues(SketchpadModel &model, const java::ArrayList<int> &variables,
        const java::ArrayList<double> &values);
    void finish(SketchpadModel &model, double startTime, SketchpadSolveReport &report) const;

    static int addJacobianRows(SketchpadModel &model, const SketchpadEntity &constraint, SketchpadEntity &variable,
        double (&outRows)[3][7], double (&outResiduals)[3]);
    static bool canSatisfy(SketchpadModel &model, SketchpadEntity &variable,
        const java::ArrayList<int> &constraintIds);
    double moveVariable(SketchpadModel &model, SketchpadEntity &variable,
        const java::ArrayList<int> &constraintIds, bool untilExact) const;

  public:
    SketchpadSolver();
    SketchpadSolverOptions &getOptions() { return options; }
    const SketchpadSolverOptions &getOptions() const { return options; }

    /**
    @param held variables that must stay where they are (those that the pen
    moves), besides the fixed ones
    */
    void solve(SketchpadModel &model, int pictureId, const java::ArrayList<int> &held,
        SketchpadSolveReport &outReport);
};

#endif
