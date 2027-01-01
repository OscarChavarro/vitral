#include "vsdk/toolkit/mathCore/numericalAnalysis/polynomial/RationalDerivatives.h"

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"

// function : computeRationalDerivatives
// purpose  : Uses Homogeneous Poles Derivatives and Derivatives of Weights

void
RationalDerivatives::computeRationalDerivatives(const int derivativeRequest, const int dimension,
    double& polesDerivatives,
    // must be an array with
    // (derivativeRequest + 1) * dimension slots
    double& weightsDerivatives,
    // must be an array with
    // (derivativeRequest + 1) slots
    double& rationalDerivatives)
{
    //
    // Our purpose is to compute f = (u/v) derivated N times
    //
    //  We Write  u = fv
    //  Let C(N,P) be the binomial
    //
    //        then we have
    //
    //         (q)                             (p)   (q-p)
    //        u    =     SUM          C (q,p) f     v
    //                p = 0 to q
    //
    //
    //        Therefore
    //
    //
    //         (q)         (   (q)                               (p)   (q-p)   )
    //        f    = (1/v) (  u    -     SUM            C (q,p) f     v        )
    //                     (          p = 0 to q-1                             )
    //
    //
    // make arrays for the binomial since computing it each time could
    // raize a performance issue
    //
    double* polesArray = &polesDerivatives;
    double* weightsArray = &weightsDerivatives;
    double* rationalArray = &rationalDerivatives;
    double factor;

    int derivativeOrder;
    int resultIndex;
    int lowerResultIndex;
    int lowerRowStart;
    int lowerOrder;
    int numberOfOrders = derivativeRequest + 1;

    const size_t numberOfDerivatives = static_cast<size_t>(numberOfOrders);
    double localBinomialArray[32];
    RangedArray<double> binomialArrayStorage = numberOfDerivatives <= 32
        ? RangedArray<double>(localBinomialArray, numberOfDerivatives)
        : RangedArray<double>(numberOfDerivatives);
    double* const binomialArray = binomialArrayStorage.getData();

    for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
        binomialArray[derivativeOrder] = 1.0e0;
    }
    double inverseWeight = 1.0e0 / weightsArray[0];
    if (dimension == 3) {
        resultIndex = 0;
        lowerRowStart = -6;

        for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
            lowerRowStart += 3;
            lowerResultIndex = lowerRowStart;
            rationalArray[resultIndex] = polesArray[resultIndex];
            resultIndex++;
            rationalArray[resultIndex] = polesArray[resultIndex];
            resultIndex++;
            rationalArray[resultIndex] = polesArray[resultIndex];
            resultIndex -= 2;

            for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                factor = binomialArray[lowerOrder] * weightsArray[derivativeOrder - lowerOrder];
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex++;
                lowerResultIndex++;
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex++;
                lowerResultIndex++;
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex -= 2;
                lowerResultIndex -= 5;
            }

            for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                binomialArray[lowerOrder] += binomialArray[lowerOrder - 1];
            }
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
        }
    } else {
        int coordinate;
        int doubleDimension = dimension << 1;
        resultIndex = 0;
        lowerRowStart = -doubleDimension;

        for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
            lowerRowStart += dimension;
            lowerResultIndex = lowerRowStart;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                rationalArray[resultIndex] = polesArray[resultIndex];
                resultIndex++;
            }
            resultIndex -= dimension;

            for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                factor = binomialArray[lowerOrder] * weightsArray[derivativeOrder - lowerOrder];

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                }
                resultIndex -= dimension;
                lowerResultIndex -= doubleDimension;
            }

            for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                binomialArray[lowerOrder] += binomialArray[lowerOrder - 1];
            }

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                rationalArray[resultIndex] *= inverseWeight;
                resultIndex++;
            }
        }
    }
}

void
RationalDerivatives::computeRationalDerivative(const int degree, const int derivativeRequest, const int dimension,
    double& homogeneousDerivatives, double& rationalDerivatives, const bool all)
{
    //
    // Our purpose is to compute f = (u/v) derivated N = derivativeRequest times
    //
    //  We Write  u = fv
    //  Let C(N,P) be the binomial
    //
    //        then we have
    //
    //         (q)                             (p)   (q-p)
    //        u    =     SUM          C (q,p) f     v
    //                p = 0 to q
    //
    //
    //        Therefore
    //
    //
    //         (q)         (   (q)                               (p)   (q-p)   )
    //        f    = (1/v) (  u    -     SUM            C (q,p) f     v        )
    //                     (          p = 0 to q-1                             )
    //
    //
    // make arrays for the binomial since computing it each time could raise a performance
    // issue
    // As oppose to the method below the <Der> array is organized in the following
    // fashion :
    //
    //  u (1)     u (2) ....   u  (dimension)     v (1)
    //
    //   (1)       (1)          (1)                (1)
    //  u (1)     u (2) ....   u  (dimension)     v (1)
    //
    //   ............................................
    //
    //   (degree)  (degree)     (degree)           (degree)
    //  u (1)     u (2) ....   u  (dimension)     v (1)
    //
    //
    double inverseWeight;
    double* polesArray = &homogeneousDerivatives;
    double* rationalArray = &rationalDerivatives;
    double factor;
    int derivativeOrder;
    int resultIndex;
    int sourceIndex;
    int lowerResultIndex;
    int lowerRowStart;
    int lowerOrder;
    // Local arrays: in the stack for the usual orders of derivation
    const size_t numberOfDerivatives = static_cast<size_t>(derivativeRequest) + 1;
    double localBinomialArray[32];
    RangedArray<double> binomialArrayStorage = numberOfDerivatives <= 32
        ? RangedArray<double>(localBinomialArray, numberOfDerivatives)
        : RangedArray<double>(numberOfDerivatives);
    double* const binomialArray = binomialArrayStorage.getData();
    const size_t numberOfCoordinates = all ? 0 : numberOfDerivatives * dimension;
    double localDerivatives[96];
    RangedArray<double> derivativesStorage = numberOfCoordinates <= 96
        ? RangedArray<double>(localDerivatives, numberOfCoordinates)
        : RangedArray<double>(numberOfCoordinates);
    double* const derivatives = derivativesStorage.getData();
    if (dimension == 3) {
        int numberOfOrders = derivativeRequest + 1;
        int lastNonzeroOrder = derivativeRequest;
        if (lastNonzeroOrder > degree) {
            lastNonzeroOrder = degree;
        }

        for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
            binomialArray[derivativeOrder] = 1.0e0;
        }
        if (!all) {
            rationalArray = derivatives;
        }

        inverseWeight = 1.0e0 / polesArray[3];
        resultIndex = 0;
        lowerRowStart = -6;
        sourceIndex = 0;

        for (derivativeOrder = 0; derivativeOrder <= lastNonzeroOrder; derivativeOrder++) {
            lowerRowStart += 3;
            lowerResultIndex = lowerRowStart;
            rationalArray[resultIndex] = polesArray[sourceIndex];
            resultIndex++;
            sourceIndex++;
            rationalArray[resultIndex] = polesArray[sourceIndex];
            resultIndex++;
            sourceIndex++;
            rationalArray[resultIndex] = polesArray[sourceIndex];
            resultIndex -= 2;
            sourceIndex += 2;

            for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                factor = binomialArray[lowerOrder] * polesArray[((derivativeOrder - lowerOrder) << 2) + 3];
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex++;
                lowerResultIndex++;
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex++;
                lowerResultIndex++;
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex -= 2;
                lowerResultIndex -= 5;
            }

            for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                binomialArray[lowerOrder] += binomialArray[lowerOrder - 1];
            }
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
        }

        for (derivativeOrder = lastNonzeroOrder + 1; derivativeOrder <= derivativeRequest; derivativeOrder++) {
            lowerRowStart += 3;
            lowerResultIndex = lowerRowStart;
            rationalArray[resultIndex] = 0.0e0;
            resultIndex++;
            rationalArray[resultIndex] = 0.0e0;
            resultIndex++;
            rationalArray[resultIndex] = 0.0e0;
            resultIndex -= 2;

            for (lowerOrder = derivativeOrder - 1; lowerOrder >= derivativeOrder - lastNonzeroOrder; lowerOrder--) {
                factor = binomialArray[lowerOrder] * polesArray[((derivativeOrder - lowerOrder) << 2) + 3];
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex++;
                lowerResultIndex++;
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex++;
                lowerResultIndex++;
                rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                resultIndex -= 2;
                lowerResultIndex -= 5;
            }

            for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                binomialArray[lowerOrder] += binomialArray[lowerOrder - 1];
            }
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
            rationalArray[resultIndex] *= inverseWeight;
            resultIndex++;
        }

        if (!all) {
            rationalArray = &rationalDerivatives;
            int requestedIndex = (derivativeRequest << 1) + derivativeRequest;
            rationalArray[0] = derivatives[requestedIndex];
            requestedIndex++;
            rationalArray[1] = derivatives[requestedIndex];
            requestedIndex++;
            rationalArray[2] = derivatives[requestedIndex];
        }
    } else {
        int coordinate;
        int homogeneousDimension = dimension + 1;
        int doubleDimension = dimension << 1;
        int numberOfOrders = derivativeRequest + 1;
        int lastNonzeroOrder = derivativeRequest;
        if (lastNonzeroOrder > degree) {
            lastNonzeroOrder = degree;
        }

        for (derivativeOrder = 0; derivativeOrder < numberOfOrders; derivativeOrder++) {
            binomialArray[derivativeOrder] = 1.0e0;
        }
        if (!all) {
            rationalArray = derivatives;
        }

        inverseWeight = 1.0e0 / polesArray[dimension];
        resultIndex = 0;
        lowerRowStart = -doubleDimension;
        sourceIndex = 0;

        for (derivativeOrder = 0; derivativeOrder <= lastNonzeroOrder; derivativeOrder++) {
            lowerRowStart += dimension;
            lowerResultIndex = lowerRowStart;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                rationalArray[resultIndex] = polesArray[sourceIndex];
                resultIndex++;
                sourceIndex++;
            }
            resultIndex -= dimension;
            ++sourceIndex;

            for (lowerOrder = derivativeOrder - 1; lowerOrder >= 0; lowerOrder--) {
                factor = binomialArray[lowerOrder] *
                    polesArray[(derivativeOrder - lowerOrder) * homogeneousDimension + dimension];

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                }
                resultIndex -= dimension;
                lowerResultIndex -= doubleDimension;
            }

            for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                binomialArray[lowerOrder] += binomialArray[lowerOrder - 1];
            }

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                rationalArray[resultIndex] *= inverseWeight;
                resultIndex++;
            }
        }

        for (derivativeOrder = lastNonzeroOrder + 1; derivativeOrder <= derivativeRequest; derivativeOrder++) {
            lowerRowStart += dimension;
            lowerResultIndex = lowerRowStart;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                rationalArray[resultIndex] = 0.0e0;
                resultIndex++;
            }
            resultIndex -= dimension;

            for (lowerOrder = derivativeOrder - 1; lowerOrder >= derivativeOrder - lastNonzeroOrder; lowerOrder--) {
                factor = binomialArray[lowerOrder] *
                    polesArray[(derivativeOrder - lowerOrder) * homogeneousDimension + dimension];

                for (coordinate = 0; coordinate < dimension; coordinate++) {
                    rationalArray[resultIndex] -= factor * rationalArray[lowerResultIndex];
                    resultIndex++;
                    lowerResultIndex++;
                }
                resultIndex -= dimension;
                lowerResultIndex -= doubleDimension;
            }

            for (lowerOrder = derivativeOrder; lowerOrder >= 1; lowerOrder--) {
                binomialArray[lowerOrder] += binomialArray[lowerOrder - 1];
            }

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                rationalArray[resultIndex] *= inverseWeight;
                resultIndex++;
            }
        }

        if (!all) {
            rationalArray = &rationalDerivatives;
            int requestedIndex = dimension * derivativeRequest;

            for (coordinate = 0; coordinate < dimension; coordinate++) {
                rationalArray[coordinate] = derivatives[requestedIndex];
                requestedIndex++;
            }
        }
    }
}
