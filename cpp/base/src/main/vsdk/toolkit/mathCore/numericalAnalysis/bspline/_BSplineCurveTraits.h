// This is a private header file with template implementations for BSplineCurveAlgorithms
// It replaces the deprecated .gxx macro-based approach with modern C++ templates

#ifndef __B_SPLINE_CURVE_TRAITS__
#define __B_SPLINE_CURVE_TRAITS__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

// Operations of the points and vectors of 1 (double), 2 (Vector2Dd) and 3 (Vector3Dd) dimensions with their coordinates
template <typename Point, typename Vector, typename PointArray, int Dimension>
class _BSplineCurveTraits {
public:
    static_assert(Dimension >= 1 && Dimension <= 3, "Unsupported B-spline curve dimension");

private:
    static void store(double* coordinates, const double& point) { coordinates[0] = point; }

    static void store(double* coordinates, const Vector2Dd& point)
    {
        coordinates[0] = point.x();
        coordinates[1] = point.y();
    }

    static void store(double* coordinates, const Vector3Dd& point)
    {
        coordinates[0] = point.x();
        coordinates[1] = point.y();
        coordinates[2] = point.z();
    }

    static void storeScaled(double* coordinates, const double& point, double scale) { coordinates[0] = point * scale; }

    static void storeScaled(double* coordinates, const Vector2Dd& point, double scale)
    {
        coordinates[0] = point.x() * scale;
        coordinates[1] = point.y() * scale;
    }

    static void storeScaled(double* coordinates, const Vector3Dd& point, double scale)
    {
        coordinates[0] = point.x() * scale;
        coordinates[1] = point.y() * scale;
        coordinates[2] = point.z() * scale;
    }

    static void load(double& point, const double* coordinates) { point = coordinates[0]; }

    static void load(Vector2Dd& point, const double* coordinates) { point = Vector2Dd(coordinates[0], coordinates[1]); }

    static void load(Vector3Dd& point, const double* coordinates)
    {
        point = Vector3Dd(coordinates[0], coordinates[1], coordinates[2]);
    }

    static void loadMultiplied(double& point, const double* coordinates, double factor)
    {
        point = coordinates[0] * factor;
    }

    static void loadMultiplied(Vector2Dd& point, const double* coordinates, double factor)
    {
        point = Vector2Dd(coordinates[0] * factor, coordinates[1] * factor);
    }

    static void loadMultiplied(Vector3Dd& point, const double* coordinates, double factor)
    {
        point = Vector3Dd(coordinates[0] * factor, coordinates[1] * factor, coordinates[2] * factor);
    }

    static void loadDivided(double& point, const double* coordinates, double divisor)
    {
        point = coordinates[0] / divisor;
    }

    static void loadDivided(Vector2Dd& point, const double* coordinates, double divisor)
    {
        point = Vector2Dd(coordinates[0] / divisor, coordinates[1] / divisor);
    }

    static void loadDivided(Vector3Dd& point, const double* coordinates, double divisor)
    {
        point = Vector3Dd(coordinates[0] / divisor, coordinates[1] / divisor, coordinates[2] / divisor);
    }

public:
    static void convertPointToCoordinates(double* coordinates, const Point& point) { store(coordinates, point); }

    static void convertPointToCoordinatesScaled(double* coordinates, const Point& point, double scale)
    {
        storeScaled(coordinates, point, scale);
    }

    static void convertCoordinatesToPointMultiplied(Point& point, const double* coordinates, double factor)
    {
        loadMultiplied(point, coordinates, factor);
    }

    static void convertCoordinatesToPointScaled(Point& point, const double* coordinates, double scale)
    {
        loadDivided(point, coordinates, scale);
    }

    static void convertCoordinatesToPoint(Point& point, const double* coordinates) { load(point, coordinates); }

    static void convertCoordinatesToVector(Vector& vector, const double* coordinates) { load(vector, coordinates); }

    static void nullifyVector(Vector& vector) { vector = Vector(); }

    static void copyCoordinates(double* coordinates, const double* sourceCoordinates)
    {
        for (int coordinate = 0; coordinate < Dimension; coordinate++) {
            coordinates[coordinate] = sourceCoordinates[coordinate];
        }
    }

    static void divideCoordinates(double* coordinates, double divisor)
    {
        for (int coordinate = 0; coordinate < Dimension; coordinate++) {
            coordinates[coordinate] /= divisor;
        }
    }
};

#endif
