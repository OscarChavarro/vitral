#ifndef __NURBS_REVOLUTION_SAMPLES__
#define __NURBS_REVOLUTION_SAMPLES__

#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

#include <cmath>
#include <memory>
#include <vector>

/** Exact NURBS surfaces of revolution around the z axis: u turns around it, and v goes along the profile. */
class NurbsRevolutionSamples
{
public:
  /** A pole of the profile: distance to the axis, height and weight. */
  struct ProfilePole
  {
    double radius;
    double height;
    double weight;
  };

  /** With the knots of a profile of arcs of degree 2, or of segments if the degree is 1. */
  static std::unique_ptr<NurbsSurface> revolve(const std::vector<ProfilePole>& profile, const int degree)
  {
    const double xs[9] = {1, 1, 0, -1, -1, -1, 0, 1, 1};
    const double ys[9] = {0, 1, 1, 1, 0, -1, -1, -1, 0};
    const int    count = static_cast<int>(profile.size());
    RangedArray2D<Vector3Dd> poles(1, 9, 1, count);
    RangedArray2D<double>    weights(1, 9, 1, count);
    for (int i = 0; i < 9; i++)
    {
      for (int j = 0; j < count; j++)
      {
        const ProfilePole& pole = profile[j];
        poles.setValue(i + 1, j + 1, Vector3Dd(pole.radius * xs[i], pole.radius * ys[i], pole.height));
        weights.setValue(i + 1, j + 1, pole.weight * (i % 2 == 1 ? std::sqrt(0.5) : 1.));
      }
    }
    return std::unique_ptr<NurbsSurface>(
      new NurbsSurface(poles, weights, getKnots(4), getKnots((count - 1) / degree), getMultiplicities(4, 2),
                       getMultiplicities((count - 1) / degree, degree), 2, degree));
  }

  static std::unique_ptr<NurbsSurface> createSphere(const double radius)
  {
    const double w = std::sqrt(0.5);
    return revolve({{0, -radius, 1}, {radius, -radius, w}, {radius, 0, 1}, {radius, radius, w}, {0, radius, 1}}, 2);
  }

  static std::unique_ptr<NurbsSurface> createTorus(const double major, const double minor)
  {
    const double w = std::sqrt(0.5);
    return revolve({{major + minor, 0, 1}, {major + minor, minor, w}, {major, minor, 1}, {major - minor, minor, w},
                    {major - minor, 0, 1}, {major - minor, -minor, w}, {major, -minor, 1}, {major + minor, -minor, w},
                    {major + minor, 0, 1}}, 2);
  }

  static std::unique_ptr<NurbsSurface> createOpenCylinder(const double radius, const double height)
  {
    return revolve({{radius, 0, 1}, {radius, height, 1}}, 1);
  }

  /** Waves in both directions, over the square from (0, 0) to (1, 1). */
  static std::unique_ptr<NurbsSurface> createWaves()
  {
    RangedArray2D<Vector3Dd> poles(1, 7, 1, 7);
    for (int i = 0; i < 7; i++)
    {
      for (int j = 0; j < 7; j++)
      {
        poles.setValue(i + 1, j + 1, Vector3Dd(i / 6., j / 6., 0.2 * std::sin(1.9 * i) * std::cos(1.3 * j)));
      }
    }
    RangedArray<double> knots(1, 5);
    RangedArray<int>    multiplicities(1, 5);
    for (int i = 1; i <= 5; i++)
    {
      knots(i)          = i - 1;
      multiplicities(i) = i == 1 || i == 5 ? 4 : 1;
    }
    return std::unique_ptr<NurbsSurface>(
      new NurbsSurface(poles, knots, knots, multiplicities, multiplicities, 3, 3));
  }

private:
  static RangedArray<double> getKnots(const int spans)
  {
    RangedArray<double> knots(1, spans + 1);
    for (int i = 0; i <= spans; i++)
    {
      knots(i + 1) = i;
    }
    return knots;
  }

  static RangedArray<int> getMultiplicities(const int spans, const int degree)
  {
    RangedArray<int> multiplicities(1, spans + 1);
    for (int i = 0; i <= spans; i++)
    {
      multiplicities(i + 1) = i == 0 || i == spans ? degree + 1 : degree;
    }
    return multiplicities;
  }
};

#endif
