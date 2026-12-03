#ifndef __POLYGON_TRIANGULATION_QUALITY__
#define __POLYGON_TRIANGULATION_QUALITY__

class PolygonTriangulation;

/**
Immutable measurements of the shape of the triangles. All of them are zero when
there are no triangles.
*/
class PolygonTriangulationQuality {
  private:
    const double areaVariation;
    const double minimumAngle;
    const double maximumAngle;
    const double minimumRegularity;
    const double meanRegularity;

  public:
    PolygonTriangulationQuality(double areaVariation, double minimumAngle, double maximumAngle,
        double minimumRegularity, double meanRegularity);

    static PolygonTriangulationQuality measure(const PolygonTriangulation& triangulation);

    /// Standard deviation of the areas over their mean: zero if all of them are equal.
    double getAreaVariation() const;

    /// Degrees.
    double getMinimumAngle() const;
    double getMaximumAngle() const;

    /**
    Regularity of a triangle: 4 sqrt(3) area / (sum of squared edges). It is 1 for
    an equilateral triangle and 0 for a degenerate one.
    */
    double getMinimumRegularity() const;
    double getMeanRegularity() const;
};

#endif
