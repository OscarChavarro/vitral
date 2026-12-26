#ifndef __SKETCHPAD_SOLVER_OPTIONS__
#define __SKETCHPAD_SOLVER_OPTIONS__

/**
When the solver stops, and what it may use.
*/
class SketchpadSolverOptions {
  private:
    double residualTolerance;
    double changeTolerance;
    int maximumSweeps;
    double timeBudgetMilliseconds;
    bool detectingDivergence;
    bool accelerated;

  public:
    SketchpadSolverOptions()
        : residualTolerance(1e-9), changeTolerance(1e-10), maximumSweeps(1000), timeBudgetMilliseconds(0.0),
          detectingDivergence(true), accelerated(true)
    {
    }

    double getResidualTolerance() const { return residualTolerance; }
    void setResidualTolerance(double value) { residualTolerance = value; }
    double getChangeTolerance() const { return changeTolerance; }
    void setChangeTolerance(double value) { changeTolerance = value; }
    int getMaximumSweeps() const { return maximumSweeps; }
    void setMaximumSweeps(int value) { maximumSweeps = value; }
    /** 0 without limit. A solve that reaches it can be continued with other call */
    double getTimeBudgetMilliseconds() const { return timeBudgetMilliseconds; }
    void setTimeBudgetMilliseconds(double value) { timeBudgetMilliseconds = value; }
    bool isDetectingDivergence() const { return detectingDivergence; }
    void setDetectingDivergence(bool value) { detectingDivergence = value; }
    /**
    True to finish a slow relaxation by changing all the variables together,
    and to relax only what has no order of freedom, with the rest after it
    (MODERN_RECONSTRUCTION; false in the historical mode)
    */
    bool isAccelerated() const { return accelerated; }
    void setAccelerated(bool value) { accelerated = value; }
};

#endif
