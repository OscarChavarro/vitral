#ifndef __SKETCHPAD_SOLVE_REPORT__
#define __SKETCHPAD_SOLVE_REPORT__

#include "java/util/ArrayList.h"

/**
What the solver did.
*/
class SketchpadSolveReport {
  public:
    enum Method { NOTHING_TO_DO = 0, ONE_PASS, RELAXATION, SIMULTANEOUS };
    enum Status {
        SATISFIED = 0,
        /** At a minimum of the error: the constraints contradict each other */
        LEAST_SQUARES,
        /** The one-way constraints make the error grow; the best state is kept */
        DIVERGENT,
        /** Out of sweeps or time: other call continues */
        UNFINISHED
    };

  private:
    Method method;
    Status status;
    int iterations;
    double maximumResidual;
    double milliseconds;
    // Constraints over the tolerance, worst first (at most 5)
    java::ArrayList<int> worstConstraints;

  public:
    SketchpadSolveReport()
        : method(NOTHING_TO_DO), status(SATISFIED), iterations(0), maximumResidual(0.0), milliseconds(0.0)
    {
    }

    Method getMethod() const { return method; }
    void setMethod(Method value) { method = value; }
    Status getStatus() const { return status; }
    void setStatus(Status value) { status = value; }
    int getIterations() const { return iterations; }
    void setIterations(int value) { iterations = value; }
    double getMaximumResidual() const { return maximumResidual; }
    void setMaximumResidual(double value) { maximumResidual = value; }
    double getMilliseconds() const { return milliseconds; }
    void setMilliseconds(double value) { milliseconds = value; }
    const java::ArrayList<int> &getWorstConstraints() const { return worstConstraints; }
    java::ArrayList<int> &getWorstConstraints() { return worstConstraints; }

    const char *getMethodName() const
    {
        static const char *const NAMES[] = {"nothing_to_do", "one_pass", "relaxation", "simultaneous"};
        return NAMES[method];
    }
    const char *getStatusName() const
    {
        static const char *const NAMES[] = {"satisfied", "least_squares", "divergent", "unfinished"};
        return NAMES[status];
    }
};

#endif
