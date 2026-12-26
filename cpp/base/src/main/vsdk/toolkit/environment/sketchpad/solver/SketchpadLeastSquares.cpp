#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/solver/SketchpadLeastSquares.h"

// Relative to the greatest eigenvalue (a square: 1e-5 in the rows)
static const double RANK_TOLERANCE = 1e-10;
static const int MAXIMUM_ROTATION_SWEEPS = 30;

SketchpadLeastSquares::SketchpadLeastSquares(int inSize) : size(inSize), diagonal(false)
{
    for ( int i = 0; i < size; i++ ) {
        right[i] = 0.0;
        for ( int j = 0; j < size; j++ ) {
            normal[i][j] = 0.0;
        }
    }
}

void
SketchpadLeastSquares::addRow(const double *rowRef, double residual)
{
    for ( int i = 0; i < size; i++ ) {
        right[i] -= rowRef[i] * residual;
        for ( int j = 0; j < size; j++ ) {
            normal[i][j] += rowRef[i] * rowRef[j];
        }
    }
}

// Rotations of Jacobi: `normal` ends with the eigenvalues in its diagonal
void
SketchpadLeastSquares::diagonalize()
{
    for ( int i = 0; i < size; i++ ) {
        for ( int j = 0; j < size; j++ ) {
            vectors[i][j] = i == j ? 1.0 : 0.0;
        }
    }
    for ( int sweep = 0; sweep < MAXIMUM_ROTATION_SWEEPS; sweep++ ) {
        double off = 0.0;
        double squares = 0.0;
        for ( int i = 0; i < size; i++ ) {
            squares += normal[i][i] * normal[i][i];
            for ( int j = i + 1; j < size; j++ ) {
                off += normal[i][j] * normal[i][j];
            }
        }
        if ( off <= 1e-30 * squares ) {
            return;
        }
        for ( int p = 0; p < size; p++ ) {
            for ( int q = p + 1; q < size; q++ ) {
                if ( normal[p][q] == 0.0 ) {
                    continue;
                }
                const double theta = (normal[q][q] - normal[p][p]) / (2.0 * normal[p][q]);
                const double t = (theta >= 0.0 ? 1.0 : -1.0) /
                    (java::Math::abs(theta) + std::sqrt(theta * theta + 1.0));
                const double c = 1.0 / std::sqrt(t * t + 1.0);
                const double s = t * c;
                for ( int k = 0; k < size; k++ ) {
                    const double a = normal[k][p];
                    const double b = normal[k][q];
                    normal[k][p] = c * a - s * b;
                    normal[k][q] = s * a + c * b;
                }
                for ( int k = 0; k < size; k++ ) {
                    const double a = normal[p][k];
                    const double b = normal[q][k];
                    normal[p][k] = c * a - s * b;
                    normal[q][k] = s * a + c * b;
                }
                for ( int k = 0; k < size; k++ ) {
                    const double a = vectors[k][p];
                    const double b = vectors[k][q];
                    vectors[k][p] = c * a - s * b;
                    vectors[k][q] = s * a + c * b;
                }
            }
        }
    }
}

int
SketchpadLeastSquares::solve(double damping, double *outChangeRef)
{
    if ( !diagonal ) {
        diagonalize();
        diagonal = true;
    }
    double greatest = 0.0;
    for ( int i = 0; i < size; i++ ) {
        outChangeRef[i] = 0.0;
        greatest = java::Math::max(greatest, normal[i][i]);
    }
    int rank = 0;
    for ( int k = 0; k < size; k++ ) {
        if ( normal[k][k] <= RANK_TOLERANCE * greatest || greatest <= 0.0 ) {
            continue;
        }
        rank++;
        double component = 0.0;
        for ( int i = 0; i < size; i++ ) {
            component += vectors[i][k] * right[i];
        }
        component /= normal[k][k] + damping * greatest;
        for ( int i = 0; i < size; i++ ) {
            outChangeRef[i] += component * vectors[i][k];
        }
    }
    return rank;
}
