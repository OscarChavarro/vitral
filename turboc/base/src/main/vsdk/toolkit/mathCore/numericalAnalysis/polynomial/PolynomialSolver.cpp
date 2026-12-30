#include "java/lang/Math.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/PolynomialSolver.h"
PolynomialSolver::PolynomialSolver() : order(0)
{
    for ( int i = 0; i <= MAX_ORDER; i++ ) {
        coefficients[i] = 0.0;
    }
}

PolynomialSolver::PolynomialSolver(int order, const double *coefficientsRef) : order(order)
{
    int coefficientIndex;
    for (coefficientIndex = 0; coefficientIndex <= MAX_ORDER; coefficientIndex++) {
        this->coefficients[coefficientIndex] = 0.0;
    }
    for (coefficientIndex = 0; coefficientIndex <= order; coefficientIndex++) {
        this->coefficients[order - coefficientIndex] = coefficientsRef[coefficientIndex];
    }
}

/**
Calculates the modulus of u(x) / v(x) leaving it in r, it
returns 0 if r(x) is a constant.
note: this function assumes the leading coefficient of v
is 1 or -1
*/
int
PolynomialSolver::polynomialRemainder(
    const PolynomialSolver &divisor, PolynomialSolver *remainderRef) const
{
    int quotientIndex;
    int coefficientIndex;
    int dividendIndex;
    for (dividendIndex = 0; dividendIndex <= order; dividendIndex++) {
        remainderRef->coefficients[dividendIndex] = coefficients[dividendIndex];
    }
    for (dividendIndex = order + 1; dividendIndex <= MAX_ORDER; dividendIndex++) {
        remainderRef->coefficients[dividendIndex] = 0.0;
    }

    double quotientSign = divisor.coefficients[divisor.order] < 0.0 ? -1.0 : 1.0;
    for (quotientIndex = order - divisor.order; quotientIndex >= 0;
        quotientIndex--) {
        double quotient = quotientSign * remainderRef->coefficients[divisor.order + quotientIndex];
        for (coefficientIndex = divisor.order + quotientIndex - 1;
            coefficientIndex >= quotientIndex;
            coefficientIndex--) {
            remainderRef->coefficients[coefficientIndex] -=
                quotient * divisor.coefficients[coefficientIndex - quotientIndex];
        }
    }

    quotientIndex = divisor.order - 1;
    while (quotientIndex >= 0 &&
        Math::abs(remainderRef->coefficients[quotientIndex]) <
               COEFFICIENT_LIMIT) {
        remainderRef->coefficients[quotientIndex] = 0.0;
        quotientIndex--;
    }
    remainderRef->order = (quotientIndex < 0) ? 0 : quotientIndex;
    return remainderRef->order;
}

/**
Build the Sturmian sequence for a Polynomial
*/
int
PolynomialSolver::buildSturmSequence(PolynomialSolver *sturmSequenceRef) const
{
    /// BORROW: parameter `sturmSequenceRef`; valid in this function; never deleted here.
    PolynomialSolver *sequenceTermRef;

    sturmSequenceRef[0] = *this;
    sturmSequenceRef[1].order = order - 1;

    // Calculate the derivative and normalize the leading coefficient
    double normalizationFactor =
        Math::abs(sturmSequenceRef[0].coefficients[order] * order);
    /// BORROW: a member, array `coefficients`; valid in this function; never deleted here.
    double *normalizedCoefficientRef = sturmSequenceRef[1].coefficients;
    /// BORROW: array `coefficients`; valid in this function; never deleted here.
    double *sourceCoefficientRef = sturmSequenceRef[0].coefficients + 1;
    for (int coefficientIndex = 1; coefficientIndex <= order; coefficientIndex++) {
        *normalizedCoefficientRef++ = *sourceCoefficientRef++ * coefficientIndex /
            normalizationFactor;
    }

    // Construct the rest of the Sturm sequence
    for (sequenceTermRef = sturmSequenceRef + 2;
        (sequenceTermRef - 2)->polynomialRemainder(*(sequenceTermRef - 1), sequenceTermRef);
        sequenceTermRef++) {
        // Reverse the sign and normalize
        normalizationFactor = -Math::abs(sequenceTermRef->coefficients[sequenceTermRef->order]);
        for (normalizedCoefficientRef = &sequenceTermRef->coefficients[sequenceTermRef->order];
            normalizedCoefficientRef >= sequenceTermRef->coefficients;
            normalizedCoefficientRef--) {
            *normalizedCoefficientRef /= normalizationFactor;
        }
    }
    sequenceTermRef->coefficients[0] = -sequenceTermRef->coefficients[0];
    return sequenceTermRef - sturmSequenceRef;
}

/**
Find out how many visible intersections there are
*/
int
PolynomialSolver::countVisibleRoots(
    int sequenceLength, const PolynomialSolver *sturmSequenceRef, int *atZeroRef,
    int *atPositiveRef) const
{
    /// BORROW: parameter `sturmSequenceRef`; valid in this function; never deleted here.
    const PolynomialSolver *sequenceTermRef;
    double currentValue;
    double lastValue;
    int changesAtPositiveInfinity = 0;
    int changesAtZero = 0;

    lastValue = sturmSequenceRef[0].coefficients[sturmSequenceRef[0].order];
    for (sequenceTermRef = sturmSequenceRef + 1; sequenceTermRef <= sturmSequenceRef + sequenceLength;
        sequenceTermRef++) {
        currentValue = sequenceTermRef->coefficients[sequenceTermRef->order];
        if (lastValue == 0.0 || lastValue * currentValue < 0) {
            changesAtPositiveInfinity++;
        }
        lastValue = currentValue;
    }

    lastValue = sturmSequenceRef[0].coefficients[0];
    for (sequenceTermRef = sturmSequenceRef + 1; sequenceTermRef <= sturmSequenceRef + sequenceLength;
        sequenceTermRef++) {
        currentValue = sequenceTermRef->coefficients[0];
        if (lastValue == 0.0 || lastValue * currentValue < 0) {
            changesAtZero++;
        }
        lastValue = currentValue;
    }

    *atZeroRef = changesAtZero;
    *atPositiveRef = changesAtPositiveInfinity;
    return changesAtZero - changesAtPositiveInfinity;
}

/**
Return the number of sign changes in the Sturm sequence in
sseq at the value a.
*/
int
PolynomialSolver::countSignChanges(
    int sequenceLength, const PolynomialSolver *sturmSequenceRef, double value) const
{
    double currentValue;
    /// BORROW: parameter `sturmSequenceRef`; valid in this function; never deleted here.
    const PolynomialSolver *sequenceTermRef;
    int signChanges = 0;
    double lastValue = sturmSequenceRef[0].evaluatePolynomial(value);
    for (sequenceTermRef = sturmSequenceRef + 1;
        sequenceTermRef <= sturmSequenceRef + sequenceLength;
        sequenceTermRef++) {
        currentValue = sequenceTermRef->evaluatePolynomial(value);
        if (lastValue == 0.0 || lastValue * currentValue < 0) {
            signChanges++;
        }
        lastValue = currentValue;
    }
    return signChanges;
}

/**
Uses a bisection based on the sturm sequence for the Polynomial
described in sseq to isolate intervals in which roots occur,
the roots are returned in the roots array in order of magnitude.

Note: This routine has one severe bug: When the interval containing the
root [min, max] has a root at one of its endpoints, as well as one
within the interval, the root at the endpoint will be returned rather
than the one inside.
*/
void
PolynomialSolver::bisectRoots(
    int sequenceLength, const PolynomialSolver *sturmSequenceRef,
    double minimumValue, double maximumValue, int changesAtMinimum,
    int changesAtMaximum, double epsilon, double *rootsRef) const
{
    double midpoint;
    int rootsInLeftHalf;
    int rootsInRightHalf;
    int iteration;
    int changesAtMidpoint;
    int rootCountInInterval = changesAtMinimum - changesAtMaximum;

    if (rootCountInInterval == 1) {
        if (sturmSequenceRef->solveByRegulaFalsi(minimumValue, maximumValue, epsilon, rootsRef)) {
            return;
        }

        for (iteration = 0; iteration < MAX_ITERATIONS; iteration++) {
            midpoint = (minimumValue + maximumValue) / 2;
            changesAtMidpoint =
                countSignChanges(sequenceLength, sturmSequenceRef, midpoint);
            if (Math::abs(midpoint) > epsilon) {
                if (Math::abs((maximumValue - minimumValue) / midpoint) < epsilon) {
                    rootsRef[0] = midpoint;
                    return;
                }
            } else if (Math::abs(maximumValue - minimumValue) < epsilon) {
                rootsRef[0] = midpoint;
                return;
            }
            if ((changesAtMinimum - changesAtMidpoint) == 0) {
                minimumValue = midpoint;
            } else {
                maximumValue = midpoint;
            }
        }

        rootsRef[0] = midpoint;
        return;
    }

    for (iteration = 0; iteration < MAX_ITERATIONS; iteration++) {
        midpoint = (minimumValue + maximumValue) / 2;
        changesAtMidpoint =
            countSignChanges(sequenceLength, sturmSequenceRef, midpoint);
        rootsInLeftHalf = changesAtMinimum - changesAtMidpoint;
        rootsInRightHalf = changesAtMidpoint - changesAtMaximum;
        if (rootsInLeftHalf != 0 && rootsInRightHalf != 0) {
            bisectRoots(sequenceLength, sturmSequenceRef, minimumValue, midpoint,
                changesAtMinimum, changesAtMidpoint, epsilon, rootsRef);
            bisectRoots(sequenceLength, sturmSequenceRef, midpoint, maximumValue,
                changesAtMidpoint, changesAtMaximum, epsilon,
                &rootsRef[rootsInLeftHalf]);
            return;
        }
        if (rootsInLeftHalf == 0) {
            minimumValue = midpoint;
        } else {
            maximumValue = midpoint;
        }
    }

    for (rootsInLeftHalf = changesAtMaximum; rootsInLeftHalf < changesAtMinimum;
        rootsInLeftHalf++) {
        rootsRef[rootsInLeftHalf - changesAtMaximum] = midpoint;
    }
}

double
PolynomialSolver::evaluatePolynomial(double x) const
{
    double value = coefficients[order];
    for (int coefficientIndex = order - 1; coefficientIndex >= 0; coefficientIndex--) {
        value = value * x + coefficients[coefficientIndex];
    }
    return value;
}

/**
Close in on a root by using regula-falsa
*/
int
PolynomialSolver::solveByRegulaFalsi(
    double a, double b, double epsilon, double *rootRef) const
{
    double estimatedRoot;
    double valueAtRoot;
    double valueAtA = evaluatePolynomial(a);
    double valueAtB = evaluatePolynomial(b);

    if (valueAtA * valueAtB > 0.0) {
        return 0;
    }

    if (Math::abs(valueAtA) < COEFFICIENT_LIMIT) {
        *rootRef = a;
        return 1;
    }

    if (Math::abs(valueAtB) < COEFFICIENT_LIMIT) {
        *rootRef = b;
        return 1;
    }

    double lastValueAtRoot = valueAtA;
    for (int iteration = 0; iteration < MAX_ITERATIONS; iteration++) {
        estimatedRoot = (valueAtB * a - valueAtA * b) / (valueAtB - valueAtA);
        valueAtRoot = evaluatePolynomial(estimatedRoot);

        if (Math::abs(estimatedRoot) > epsilon) {
            if (Math::abs(valueAtRoot / estimatedRoot) < epsilon) {
                *rootRef = estimatedRoot;
                return 1;
            }
        } else if (Math::abs(valueAtRoot) < epsilon) {
            *rootRef = estimatedRoot;
            return 1;
        }

        if (valueAtA < 0) {
            if (valueAtRoot < 0) {
                a = estimatedRoot;
                valueAtA = valueAtRoot;
                if ((lastValueAtRoot * valueAtRoot) > 0) {
                    valueAtB /= 2;
                }
            } else {
                b = estimatedRoot;
                valueAtB = valueAtRoot;
                if ((lastValueAtRoot * valueAtRoot) > 0) {
                    valueAtA /= 2;
                }
            }
        } else if (valueAtRoot < 0) {
            b = estimatedRoot;
            valueAtB = valueAtRoot;
            if ((lastValueAtRoot * valueAtRoot) > 0) {
                valueAtA /= 2;
            }
        } else {
            a = estimatedRoot;
            valueAtA = valueAtRoot;
            if ((lastValueAtRoot * valueAtRoot) > 0) {
                valueAtB /= 2;
            }
        }
        if (Math::abs(b - a) < epsilon) {
            *rootRef = estimatedRoot;
            return 1;
        }
        lastValueAtRoot = valueAtRoot;
    }
    return 0;
}

/**
Root solver based on the Sturm sequences for a Polynomial
*/
int
PolynomialSolver::solve(double *rootsRef, double minValue, double epsilon) const
{
    PolynomialSolver sturmSequence[MAX_ORDER + 1];
    int rootCount;
    int changesAtMinimum;
    int changesAtMaximum;

    int sequenceLength = buildSturmSequence(&sturmSequence[0]);

    rootCount = countVisibleRoots(
        sequenceLength, sturmSequence, &changesAtMinimum, &changesAtMaximum);
    if (rootCount <= 0) {
        return 0;
    }

    double maximumValue = POLYNOMIAL_MAX_DISTANCE;

    changesAtMinimum = countSignChanges(sequenceLength, sturmSequence, minValue);
    changesAtMaximum = countSignChanges(sequenceLength, sturmSequence, maximumValue);
    rootCount = changesAtMinimum - changesAtMaximum;
    if (rootCount <= 0) {
        return 0;
    }

    bisectRoots(sequenceLength, sturmSequence, minValue, maximumValue, changesAtMinimum,
        changesAtMaximum, epsilon, rootsRef);

    return rootCount;
}

const double PolynomialSolver::COEFFICIENT_LIMIT = 1.0e-20;
const double PolynomialSolver::POLYNOMIAL_MAX_DISTANCE = 1.0e7;

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
