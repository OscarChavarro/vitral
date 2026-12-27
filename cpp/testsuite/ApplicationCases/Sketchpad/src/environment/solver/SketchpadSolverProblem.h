#ifndef __SKETCHPAD_SOLVER_PROBLEM__
#define __SKETCHPAD_SOLVER_PROBLEM__

#include "java/util/ArrayList.h"

/**
Constraints to satisfy together, and the variables that can change for it.
*/
class SketchpadSolverProblem {
  private:
    java::ArrayList<int> variables;
    // Constraints that each variable can satisfy, in the order of `variables`
    java::ArrayList< java::ArrayList<int> > variableConstraints;
    java::ArrayList<int> constraints;

  public:
    SketchpadSolverProblem() {}

    const java::ArrayList<int> &getVariables() const { return variables; }
    const java::ArrayList<int> &getConstraints() const { return constraints; }
    const java::ArrayList< java::ArrayList<int> > &getVariableConstraints() const { return variableConstraints; }
    void addVariable(int id, const java::ArrayList<int> &usable)
    {
        variables.add(id);
        variableConstraints.add(usable);
    }
    void addConstraint(int id) { constraints.add(id); }
    void clear()
    {
        variables.clear();
        variableConstraints.clear();
        constraints.clear();
    }
};

#endif
