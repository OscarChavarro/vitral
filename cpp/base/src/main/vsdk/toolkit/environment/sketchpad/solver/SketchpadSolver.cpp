#include <cmath>

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"

#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintEvaluator.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadModel.h"
#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadLeastSquares.h"
#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadSolver.h"

static const int MAXIMUM_VARIABLE_STEPS = 60;
static const int MAXIMUM_TRIALS = 12;
// Sweeps of relaxation before the simultaneous method is tried, and how many
// steps it may take
static const int SWEEPS_BEFORE_ACCELERATION = 40;
static const int SIMULTANEOUS_STEPS = 40;
// Consecutive sweeps with a growing error that make a divergence
static const int DIVERGENT_SWEEPS = 10;
static const long MAXIMUM_WORST = 5;

static double
milliseconds()
{
    return static_cast<double>(java::System::nanoTime()) * 1e-6;
}

SketchpadSolver::SketchpadSolver()
    : cachedRevision(-1), cachedPictureId(SketchpadEntity::NO_ID), cachedModelRef(nullptr), ordered(false)
{
}

int
SketchpadSolver::addJacobianRows(SketchpadModel &model, const SketchpadEntity &constraint,
    SketchpadEntity &variable, double (&outRows)[3][7], double (&outResiduals)[3])
{
    const int count = SketchpadConstraintEvaluator::evaluate(model, constraint, outResiduals);
    double before[3];
    double after[3];
    for ( int j = 0; j < variable.getValueCount(); j++ ) {
        const double value = variable.getValue(j);
        const double step = 1e-6 * java::Math::max(1.0, java::Math::abs(value));
        variable.setValue(j, value - step);
        SketchpadConstraintEvaluator::evaluate(model, constraint, before);
        variable.setValue(j, value + step);
        SketchpadConstraintEvaluator::evaluate(model, constraint, after);
        variable.setValue(j, value);
        for ( int i = 0; i < count; i++ ) {
            outRows[i][j] = (after[i] - before[i]) / (2.0 * step);
        }
    }
    return count;
}

double
SketchpadSolver::sumSquares(const SketchpadModel &model, const java::ArrayList<int> &constraintIds) const
{
    double sum = 0.0;
    double residuals[3];
    for ( long i = 0; i < constraintIds.size(); i++ ) {
        const int count = SketchpadConstraintEvaluator::evaluate(model, *model.get(constraintIds.get(i)), residuals);
        for ( int j = 0; j < count; j++ ) {
            sum += residuals[j] * residuals[j];
        }
    }
    return sum;
}

bool
SketchpadSolver::canSatisfy(SketchpadModel &model, SketchpadEntity &variable,
    const java::ArrayList<int> &constraintIds)
{
    int degrees = 0;
    SketchpadLeastSquares system(variable.getValueCount());
    double rows[3][7];
    double residuals[3];
    for ( long i = 0; i < constraintIds.size(); i++ ) {
        const SketchpadEntity &constraint = *model.get(constraintIds.get(i));
        degrees += SketchpadConstraintCatalog::get(constraint.getConstraintType()).degreesOfFreedom;
        const int count = addJacobianRows(model, constraint, variable, rows, residuals);
        for ( int j = 0; j < count; j++ ) {
            system.addRow(rows[j], residuals[j]);
        }
    }
    if ( degrees > variable.getValueCount() ) {
        return false;
    }
    double change[SketchpadLeastSquares::MAXIMUM_SIZE];
    return system.solve(0.0, change) >= degrees;
}

// SOLVE of the thesis for one variable. Gives how much it moved
double
SketchpadSolver::moveVariable(SketchpadModel &model, SketchpadEntity &variable,
    const java::ArrayList<int> &constraintIds, bool untilExact) const
{
    const int size = variable.getValueCount();
    double rows[3][7];
    double residuals[3];
    double change[SketchpadLeastSquares::MAXIMUM_SIZE];
    double old[SketchpadLeastSquares::MAXIMUM_SIZE];
    double moved = 0.0;
    double error = sumSquares(model, constraintIds);
    for ( int step = 0; step < MAXIMUM_VARIABLE_STEPS && error > 0.0; step++ ) {
        SketchpadLeastSquares system(size);
        for ( long i = 0; i < constraintIds.size(); i++ ) {
            const int count = addJacobianRows(model, *model.get(constraintIds.get(i)), variable, rows, residuals);
            for ( int j = 0; j < count; j++ ) {
                system.addRow(rows[j], residuals[j]);
            }
        }
        for ( int j = 0; j < size; j++ ) {
            old[j] = variable.getValue(j);
        }
        double damping = 0.0;
        double newError = error;
        bool better = false;
        for ( int trial = 0; trial < MAXIMUM_TRIALS && !better; trial++ ) {
            system.solve(damping, change);
            damping = trial == 0 ? 1e-6 : 10.0 * damping;
            for ( int j = 0; j < size; j++ ) {
                variable.setValue(j, old[j] + change[j]);
            }
            newError = sumSquares(model, constraintIds);
            better = newError < error;
        }
        if ( !better ) {
            for ( int j = 0; j < size; j++ ) {
                variable.setValue(j, old[j]);
            }
            break;
        }
        double length = 0.0;
        for ( int j = 0; j < size; j++ ) {
            length = java::Math::max(length, java::Math::abs(variable.getValue(j) - old[j]));
        }
        moved = java::Math::max(moved, length);
        // Without a real reduction the rest of the steps add nothing
        const bool slow = newError > (untilExact ? 1.0 - 1e-9 : 0.5) * error;
        error = newError;
        if ( slow || length < 1e-15 ) {
            break;
        }
    }
    return moved;
}

void
SketchpadSolver::prepare(SketchpadModel &model, int pictureId, const java::ArrayList<int> &held)
{
    if ( cachedModelRef == &model && cachedPictureId == pictureId &&
        cachedRevision == model.getStructureRevision() && cachedHeld.equals(held) ) {
        return;
    }
    cachedModelRef = &model;
    cachedPictureId = pictureId;
    cachedRevision = model.getStructureRevision();
    cachedHeld = held;
    problem.clear();

    const java::ArrayList<int> &own = model.getPicture(pictureId)->getEntities();
    for ( long i = 0; i < own.size(); i++ ) {
        const SketchpadEntity &entity = *model.get(own.get(i));
        if ( entity.getKind() == SketchpadEntityKind::CONSTRAINT ) {
            if ( SketchpadConstraintEvaluator::isActive(model, entity) ) {
                problem.addConstraint(entity.getId());
            }
            continue;
        }
        if ( entity.getValueCount() == 0 || entity.isFixed() || held.contains(entity.getId()) ) {
            continue;
        }
        java::ArrayList<int> usable;
        for ( long j = 0; j < entity.getDependents().size(); j++ ) {
            const SketchpadEntity &constraint = *model.get(entity.getDependents().get(j));
            if ( constraint.getKind() != SketchpadEntityKind::CONSTRAINT || constraint.getPictureId() != pictureId ||
                usable.contains(constraint.getId()) || !SketchpadConstraintEvaluator::isActive(model, constraint) ) {
                continue;
            }
            bool changeable = false;
            for ( int k = 0; k < constraint.getReferences().size(); k++ ) {
                changeable = changeable ||
                    (constraint.getReference(k) == entity.getId() && !constraint.isReferenceOnly(k));
            }
            if ( changeable ) {
                usable.add(constraint.getId());
            }
        }
        if ( usable.size() > 0 ) {
            problem.addVariable(entity.getId(), usable);
        }
    }
    findFreedomOrder(model);
}

void
SketchpadSolver::findFreedomOrder(SketchpadModel &model)
{
    freeOrder.clear();
    freeConstraints.clear();
    core.clear();
    const java::ArrayList<int> &variables = problem.getVariables();
    const java::ArrayList< java::ArrayList<int> > &variableConstraints = problem.getVariableConstraints();
    java::HashMap<int, long> indexById;
    for ( long i = 0; i < variables.size(); i++ ) {
        indexById.put(variables.get(i), i);
    }
    java::ArrayList< java::ArrayList<int> > remaining = variableConstraints;
    java::HashMap<int, bool> done;
    java::ArrayList<bool> isFree(variables.size());
    java::ArrayList<long> pending;
    for ( long i = 0; i < variables.size(); i++ ) {
        isFree.add(false);
    }
    // The first free variable is the last computed, the one that adapts to
    // the others: better a number than a point, and a point than an instance
    for ( int count = 1; count <= SketchpadLeastSquares::MAXIMUM_SIZE; count++ ) {
        for ( long i = 0; i < variables.size(); i++ ) {
            if ( model.get(variables.get(i))->getValueCount() == count ) {
                pending.add(i);
            }
        }
    }
    // The variables are looked at again when they lose a constraint
    for ( long next = 0; next < pending.size(); next++ ) {
        const long index = pending.get(next);
        if ( isFree.get(index) || remaining.get(index).isEmpty() ||
            !canSatisfy(model, *model.get(variables.get(index)), remaining.get(index)) ) {
            continue;
        }
        isFree.set(index, true);
        const java::ArrayList<int> taken = remaining.get(index);
        freeOrder.add(variables.get(index));
        freeConstraints.add(taken);
        for ( long i = 0; i < taken.size(); i++ ) {
            done.put(taken.get(i), true);
            const SketchpadEntity &constraint = *model.get(taken.get(i));
            for ( long j = 0; j < constraint.getReferences().size(); j++ ) {
                const long *otherRef = indexById.get(constraint.getReferences().get(j));
                if ( otherRef == nullptr || isFree.get(*otherRef) ) {
                    continue;
                }
                java::ArrayList<int> &left = remaining.get(*otherRef);
                const long position = left.indexOf(constraint.getId());
                if ( position >= 0 ) {
                    left.remove(position);
                    pending.add(*otherRef);
                }
            }
        }
    }
    // The constraints between things that can not move do not need an order
    java::HashMap<int, bool> needed;
    for ( long i = 0; i < variableConstraints.size(); i++ ) {
        for ( long j = 0; j < variableConstraints.get(i).size(); j++ ) {
            needed.put(variableConstraints.get(i).get(j), true);
        }
    }
    ordered = done.size() == needed.size();
    for ( long i = 0; i < variables.size(); i++ ) {
        if ( !isFree.get(i) && !remaining.get(i).isEmpty() ) {
            core.addVariable(variables.get(i), remaining.get(i));
        }
    }
    for ( long i = 0; i < problem.getConstraints().size(); i++ ) {
        if ( !done.containsKey(problem.getConstraints().get(i)) ) {
            core.addConstraint(problem.getConstraints().get(i));
        }
    }
}

bool
SketchpadSolver::runOnePass(SketchpadModel &model)
{
    for ( long i = freeOrder.size() - 1; i >= 0; i-- ) {
        moveVariable(model, *model.get(freeOrder.get(i)), freeConstraints.get(i), true);
    }
    return findGreatestResidual(model, problem.getConstraints()) <= options.getResidualTolerance();
}

// The variables that are free adapt to the others, that are solved alone: so a
// new thing does not pull from what was already right.
// @return false if that is not enough
bool
SketchpadSolver::runCore(SketchpadModel &model, double startTime, SketchpadSolveReport &report)
{
    if ( findGreatestResidual(model, core.getConstraints()) > options.getResidualTolerance() ) {
        relax(model, core, startTime, report);
    }
    else {
        report.setMethod(SketchpadSolveReport::ONE_PASS);
        report.setIterations(1);
    }
    runOnePass(model);
    for ( long i = 0; i < freeConstraints.size(); i++ ) {
        if ( findGreatestResidual(model, freeConstraints.get(i)) > options.getResidualTolerance() ) {
            return false;
        }
    }
    return true;
}

double
SketchpadSolver::findGreatestResidual(const SketchpadModel &model, const java::ArrayList<int> &constraintIds) const
{
    double greatest = 0.0;
    for ( long i = 0; i < constraintIds.size(); i++ ) {
        greatest = java::Math::max(greatest,
            SketchpadConstraintEvaluator::evaluateError(model, *model.get(constraintIds.get(i))));
    }
    return greatest;
}

void
SketchpadSolver::saveValues(const SketchpadModel &model, const java::ArrayList<int> &variables,
    java::ArrayList<double> &outValues)
{
    outValues.clear();
    for ( long i = 0; i < variables.size(); i++ ) {
        const SketchpadEntity &variable = *model.get(variables.get(i));
        for ( int j = 0; j < variable.getValueCount(); j++ ) {
            outValues.add(variable.getValue(j));
        }
    }
}

void
SketchpadSolver::restoreValues(SketchpadModel &model, const java::ArrayList<int> &variables,
    const java::ArrayList<double> &values)
{
    long next = 0;
    for ( long i = 0; i < variables.size(); i++ ) {
        SketchpadEntity &variable = *model.get(variables.get(i));
        for ( int j = 0; j < variable.getValueCount(); j++ ) {
            variable.setValue(j, values.get(next++));
        }
    }
}

void
SketchpadSolver::relax(SketchpadModel &model, const SketchpadSolverProblem &part, double startTime,
    SketchpadSolveReport &report)
{
    const java::ArrayList<int> &variables = part.getVariables();
    const java::ArrayList< java::ArrayList<int> > &variableConstraints = part.getVariableConstraints();
    const java::ArrayList<int> &constraints = part.getConstraints();
    java::ArrayList<double> best;
    saveValues(model, variables, best);
    double bestError = sumSquares(model, constraints);
    double previousError = bestError;
    int growing = 0;
    bool accelerationTried = false;
    report.setMethod(SketchpadSolveReport::RELAXATION);
    report.setStatus(SketchpadSolveReport::UNFINISHED);
    int sweep;
    for ( sweep = 1; sweep <= options.getMaximumSweeps(); sweep++ ) {
        double moved = 0.0;
        const long count = variables.size();
        for ( long i = 0; i < count; i++ ) {
            const long index = sweep % 2 == 1 ? i : count - 1 - i;
            moved = java::Math::max(moved,
                moveVariable(model, *model.get(variables.get(index)), variableConstraints.get(index), false));
        }
        const double error = sumSquares(model, constraints);
        if ( error < bestError ) {
            bestError = error;
            saveValues(model, variables, best);
        }
        if ( findGreatestResidual(model, constraints) <= options.getResidualTolerance() ) {
            report.setStatus(SketchpadSolveReport::SATISFIED);
            break;
        }
        growing = error > previousError * (1.0 + 1e-9) ? growing + 1 : 0;
        previousError = error;
        if ( !java::Double::isFinite(error) ||
            (options.isDetectingDivergence() && growing >= DIVERGENT_SWEEPS) ) {
            report.setStatus(SketchpadSolveReport::DIVERGENT);
            break;
        }
        if ( moved <= options.getChangeTolerance() ) {
            report.setStatus(SketchpadSolveReport::LEAST_SQUARES);
            break;
        }
        if ( options.isAccelerated() && !accelerationTried && sweep >= SWEEPS_BEFORE_ACCELERATION ) {
            accelerationTried = true;
            const bool stationary = runSimultaneous(model, part, SIMULTANEOUS_STEPS);
            const double newError = sumSquares(model, constraints);
            if ( newError <= bestError ) {
                bestError = newError;
                saveValues(model, variables, best);
            }
            previousError = newError;
            const bool satisfied = findGreatestResidual(model, constraints) <= options.getResidualTolerance();
            if ( satisfied || stationary ) {
                report.setMethod(SketchpadSolveReport::SIMULTANEOUS);
                report.setStatus(satisfied ? SketchpadSolveReport::SATISFIED : SketchpadSolveReport::LEAST_SQUARES);
                break;
            }
        }
        if ( options.getTimeBudgetMilliseconds() > 0.0 &&
            milliseconds() - startTime > options.getTimeBudgetMilliseconds() ) {
            break;
        }
    }
    report.setIterations(java::Math::min(sweep, options.getMaximumSweeps()));
    restoreValues(model, variables, best);
}

// Gauss-Newton with damping. Each linear system is solved with conjugate
// gradients over the sparse rows, which from zero gives the smallest change.
// @return true if it ended at a minimum of the error
bool
SketchpadSolver::runSimultaneous(SketchpadModel &model, const SketchpadSolverProblem &part, int maximumSteps)
{
    const java::ArrayList<int> &variables = part.getVariables();
    const java::ArrayList<int> &constraints = part.getConstraints();
    java::HashMap<int, long> firstColumn;
    long columnCount = 0;
    for ( long i = 0; i < variables.size(); i++ ) {
        firstColumn.put(variables.get(i), columnCount);
        columnCount += model.get(variables.get(i))->getValueCount();
    }
    double damping = 1e-6;
    double error = sumSquares(model, constraints);
    java::ArrayList<double> old;
    for ( int step = 0; step < maximumSteps; step++ ) {
        // Rows: the number of entries of each, and columns with their value
        java::ArrayList<long> rowStarts;
        java::ArrayList<long> columns;
        java::ArrayList<double> entries;
        java::ArrayList<double> right;
        double rows[3][7];
        double residuals[3];
        for ( long i = 0; i < constraints.size(); i++ ) {
            const SketchpadEntity &constraint = *model.get(constraints.get(i));
            java::ArrayList<double> blocks[3];
            java::ArrayList<long> blockColumns;
            const int count = SketchpadConstraintEvaluator::evaluate(model, constraint, residuals);
            java::ArrayList<int> seen;
            for ( int k = 0; k < constraint.getReferences().size(); k++ ) {
                const int id = constraint.getReference(k);
                const long *columnRef = firstColumn.get(id);
                if ( columnRef == nullptr || constraint.isReferenceOnly(k) || seen.contains(id) ) {
                    continue;
                }
                seen.add(id);
                SketchpadEntity &variable = *model.get(id);
                double ignored[3];
                addJacobianRows(model, constraint, variable, rows, ignored);
                for ( int j = 0; j < variable.getValueCount(); j++ ) {
                    blockColumns.add(*columnRef + j);
                    for ( int r = 0; r < count; r++ ) {
                        blocks[r].add(rows[r][j]);
                    }
                }
            }
            for ( int r = 0; r < count; r++ ) {
                rowStarts.add(columns.size());
                columns.addAll(blockColumns);
                entries.addAll(blocks[r]);
                right.add(-residuals[r]);
            }
        }
        rowStarts.add(columns.size());
        const long rowCount = right.size();

        // Conjugate gradients for (JtJ + damping) d = Jt b
        java::ArrayList<double> d(columnCount);
        java::ArrayList<double> s(columnCount);
        java::ArrayList<double> p(columnCount);
        java::ArrayList<double> q(rowCount);
        java::ArrayList<double> r = right;
        for ( long j = 0; j < columnCount; j++ ) {
            d.add(0.0);
            s.add(0.0);
        }
        for ( long i = 0; i < rowCount; i++ ) {
            q.add(0.0);
            for ( long k = rowStarts.get(i); k < rowStarts.get(i + 1); k++ ) {
                s.get(columns.get(k)) += entries.get(k) * r.get(i);
            }
        }
        p = s;
        double gamma = 0.0;
        for ( long j = 0; j < columnCount; j++ ) {
            gamma += s.get(j) * s.get(j);
        }
        const double gradient = gamma;
        // At a minimum the error can not be reduced to first order
        if ( gradient <= 1e-22 * java::Math::max(error, 1e-300) + 1e-40 ) {
            return true;
        }
        for ( long iteration = 0; iteration < 4 * columnCount && gamma > 1e-26 * gradient; iteration++ ) {
            double delta = 0.0;
            for ( long i = 0; i < rowCount; i++ ) {
                double sum = 0.0;
                for ( long k = rowStarts.get(i); k < rowStarts.get(i + 1); k++ ) {
                    sum += entries.get(k) * p.get(columns.get(k));
                }
                q.set(i, sum);
                delta += sum * sum;
            }
            for ( long j = 0; j < columnCount; j++ ) {
                delta += damping * p.get(j) * p.get(j);
            }
            if ( delta <= 0.0 ) {
                break;
            }
            const double alpha = gamma / delta;
            for ( long j = 0; j < columnCount; j++ ) {
                d.get(j) += alpha * p.get(j);
                s.set(j, -damping * d.get(j));
            }
            for ( long i = 0; i < rowCount; i++ ) {
                r.get(i) -= alpha * q.get(i);
                for ( long k = rowStarts.get(i); k < rowStarts.get(i + 1); k++ ) {
                    s.get(columns.get(k)) += entries.get(k) * r.get(i);
                }
            }
            double newGamma = 0.0;
            for ( long j = 0; j < columnCount; j++ ) {
                newGamma += s.get(j) * s.get(j);
            }
            const double beta = newGamma / gamma;
            gamma = newGamma;
            for ( long j = 0; j < columnCount; j++ ) {
                p.set(j, s.get(j) + beta * p.get(j));
            }
        }

        saveValues(model, variables, old);
        java::ArrayList<double> changed(columnCount);
        for ( long j = 0; j < columnCount; j++ ) {
            changed.add(old.get(j) + d.get(j));
        }
        restoreValues(model, variables, changed);
        const double newError = sumSquares(model, constraints);
        if ( newError < error ) {
            const bool stopped = newError > error * (1.0 - 1e-12);
            error = newError;
            damping = java::Math::max(damping * 0.1, 1e-14);
            if ( findGreatestResidual(model, constraints) <= options.getResidualTolerance() * 1e-3 || stopped ) {
                return true;
            }
        }
        else {
            restoreValues(model, variables, old);
            if ( damping > 1e4 ) {
                return true;
            }
            damping *= 10.0;
        }
    }
    return false;
}

void
SketchpadSolver::finish(SketchpadModel &model, double startTime, SketchpadSolveReport &report) const
{
    model.updateArcs(cachedPictureId);
    java::ArrayList<double> errors;
    double greatest = 0.0;
    for ( long i = 0; i < problem.getConstraints().size(); i++ ) {
        const double error =
            SketchpadConstraintEvaluator::evaluateError(model, *model.get(problem.getConstraints().get(i)));
        greatest = java::Math::max(greatest, error);
        if ( error <= options.getResidualTolerance() ) {
            continue;
        }
        long place = 0;
        while ( place < errors.size() && errors.get(place) >= error ) {
            place++;
        }
        if ( place < MAXIMUM_WORST ) {
            errors.add(place, error);
            report.getWorstConstraints().add(place, problem.getConstraints().get(i));
            if ( errors.size() > MAXIMUM_WORST ) {
                errors.remove(MAXIMUM_WORST);
                report.getWorstConstraints().remove(MAXIMUM_WORST);
            }
        }
    }
    report.setMaximumResidual(greatest);
    report.setMilliseconds(milliseconds() - startTime);
}

void
SketchpadSolver::solve(SketchpadModel &model, int pictureId, const java::ArrayList<int> &held,
    SketchpadSolveReport &outReport)
{
    const double startTime = milliseconds();
    outReport = SketchpadSolveReport();
    if ( model.getPicture(pictureId) == nullptr ) {
        return;
    }
    prepare(model, pictureId, held);
    if ( findGreatestResidual(model, problem.getConstraints()) > options.getResidualTolerance() ) {
        java::ArrayList<double> before;
        saveValues(model, problem.getVariables(), before);
        bool satisfied = false;
        if ( ordered ) {
            satisfied = runOnePass(model);
            outReport.setMethod(SketchpadSolveReport::ONE_PASS);
            outReport.setIterations(1);
        }
        else if ( options.isAccelerated() && !freeOrder.isEmpty() ) {
            satisfied = runCore(model, startTime, outReport);
        }
        if ( !satisfied ) {
            restoreValues(model, problem.getVariables(), before);
            relax(model, problem, startTime, outReport);
        }
    }
    finish(model, startTime, outReport);
}
