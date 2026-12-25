#include "java/lang/Double.h"
#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/geometry/volume/PolynomialSurface.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryType.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/packers/VulkanPolynomialSurfacePacker.h"

double
VulkanPolynomialSurfacePacker::sumOfMagnitudes(int count, const double *coefficients)
{
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        sum += java::Math::abs(coefficients[i]);
    }
    return sum;
}

/**
The translation that leaves the least terms of degree n - 1: the center of an
ellipsoid or of a torus, for example. With A the terms of degree n and B those
of degree n - 1, the translation c gives B + c . grad A, minimized by least
squares; the directions where A does not change have no translation.
*/
void
VulkanPolynomialSurfacePacker::findCenter(int order, const double *coefficients, double *outCenter)
{
    double matrix[VARIABLES][VARIABLES + 1] = {{0.0}};
    for (int index = 0; index < PolynomialSurface::getTermCount(order); index++) {
        int powers[VARIABLES];
        int constantPower;
        PolynomialSurface::getTermPowers(
            order, index, powers[0], powers[1], powers[2], constantPower);
        if (constantPower != 1) {
            continue;
        }
        // Row of this term: the coefficient that each variable gives to it
        double row[VARIABLES + 1];
        for (int v = 0; v < VARIABLES; v++) {
            powers[v]++;
            row[v] = powers[v] *
                coefficients[PolynomialSurface::getTermIndex(order, powers[0], powers[1], powers[2])];
            powers[v]--;
        }
        row[VARIABLES] = -coefficients[index];
        for (int i = 0; i < VARIABLES; i++) {
            for (int j = 0; j <= VARIABLES; j++) {
                matrix[i][j] += row[i] * row[j];
            }
        }
    }

    // Gauss Jordan with pivots of the diagonal, the matrix being semidefinite
    const double limit = 1.0e-10 *
        java::Math::max(matrix[0][0], java::Math::max(matrix[1][1], matrix[2][2]));
    bool isSolved[VARIABLES] = {false, false, false};
    for (int step = 0; step < VARIABLES; step++) {
        int pivot = -1;
        for (int i = 0; i < VARIABLES; i++) {
            if (!isSolved[i] && matrix[i][i] > limit &&
                (pivot < 0 || matrix[i][i] > matrix[pivot][pivot])) {
                pivot = i;
            }
        }
        if (pivot < 0) {
            break;
        }
        isSolved[pivot] = true;
        for (int i = 0; i < VARIABLES; i++) {
            const double factor = matrix[i][pivot] / matrix[pivot][pivot];
            for (int j = 0; j <= VARIABLES && i != pivot; j++) {
                matrix[i][j] -= factor * matrix[pivot][j];
            }
        }
    }
    for (int i = 0; i < VARIABLES; i++) {
        outCenter[i] = isSolved[i] ? matrix[i][VARIABLES] / matrix[i][i] : 0.0;
    }
}

/** Coefficients of F(p + center): each term by the binomial theorem */
void
VulkanPolynomialSurfacePacker::translate(
    int order, const double *source, const double *center, double *outTarget)
{
    const int count = PolynomialSurface::getTermCount(order);
    for (int i = 0; i < count; i++) {
        outTarget[i] = 0.0;
    }
    for (int index = 0; index < count; index++) {
        if (source[index] == 0.0) {
            continue;
        }
        int powers[VARIABLES];
        int constantPower;
        PolynomialSurface::getTermPowers(
            order, index, powers[0], powers[1], powers[2], constantPower);
        double factors[VARIABLES][PolynomialSurface::MAXIMUM_ORDER + 1];
        for (int v = 0; v < VARIABLES; v++) {
            double factor = 1.0;
            for (int k = powers[v]; k >= 0; k--) {
                factors[v][k] = factor;
                factor *= center[v] * k / (powers[v] - k + 1);
            }
        }
        for (int i = 0; i <= powers[0]; i++) {
            for (int j = 0; j <= powers[1]; j++) {
                for (int k = 0; k <= powers[2]; k++) {
                    outTarget[PolynomialSurface::getTermIndex(order, i, j, k)] +=
                        source[index] * factors[0][i] * factors[1][j] * factors[2][k];
                }
            }
        }
    }
}

double
VulkanPolynomialSurfacePacker::normalize(
    const PolynomialSurface &surface, double *outCenter, double *outCoefficients)
{
    const int order = surface.getOrder();
    const int count = PolynomialSurface::getTermCount(order);
    const double *coefficients = surface.getCoefficients();
    findCenter(order, coefficients, outCenter);
    translate(order, coefficients, outCenter, outCoefficients);
    if (!(sumOfMagnitudes(count, outCoefficients) < sumOfMagnitudes(count, coefficients))) {
        outCenter[0] = outCenter[1] = outCenter[2] = 0.0;
        for (int i = 0; i < count; i++) {
            outCoefficients[i] = coefficients[i];
        }
    }
    double largest = 0.0;
    for (int i = 0; i < count; i++) {
        largest = java::Math::max(largest, java::Math::abs(outCoefficients[i]));
    }
    const double scale = largest > 0.0 ? 1.0 / largest : 1.0;
    for (int i = 0; i < count; i++) {
        outCoefficients[i] *= scale;
    }
    return scale;
}

double
VulkanPolynomialSurfacePacker::getScale(const PolynomialSurface &surface)
{
    double center[VARIABLES];
    double coefficients[PolynomialSurface::MAXIMUM_TERMS];
    return normalize(surface, center, coefficients);
}

bool
VulkanPolynomialSurfacePacker::pack(const Geometry &geometry, VulkanGeometryTables &tables) const
{
    const PolynomialSurface *surface = dynamic_cast<const PolynomialSurface *>(&geometry);
    if (surface == nullptr) {
        return false;
    }
    const int order = surface->getOrder();
    const int count = PolynomialSurface::getTermCount(order);
    for (int i = 0; i < count; i++) {
        if (!java::Double::isFinite(surface->getCoefficients()[i])) {
            return false;
        }
    }

    double center[VARIABLES];
    double coefficients[PolynomialSurface::MAXIMUM_TERMS];
    normalize(*surface, center, coefficients);

    tables.beginGeometry(VulkanGeometryType::POLYNOMIAL);
    for (int v = 0; v < VARIABLES; v++) {
        tables.addNumber(center[v]);
    }
    tables.addInteger(order);
    // The greatest powers are set when the first term that needs them is found
    int placeX = tables.addInteger(-1);
    for (int x = order; x >= 0; x--) {
        int placeY = -1;
        for (int y = order - x; y >= 0; y--) {
            int greatestZ = -1;
            for (int z = order - x - y; z >= 0; z--) {
                const double value =
                    coefficients[PolynomialSurface::getTermIndex(order, x, y, z)];
                if (greatestZ < 0 && value == 0.0) {
                    continue;
                }
                greatestZ = java::Math::max(greatestZ, z);
                tables.addNumber(value);
            }
            if (greatestZ >= 0 && placeX >= 0) {
                tables.setInteger(placeX, x);
                placeX = -1;
            }
            if (greatestZ >= 0 && placeY < 0) {
                placeY = tables.addInteger(y);
            }
            if (placeY >= 0) {
                tables.addInteger(greatestZ);
            }
        }
        if (placeX < 0 && placeY < 0) {
            tables.addInteger(-1);
        }
    }
    return true;
}
