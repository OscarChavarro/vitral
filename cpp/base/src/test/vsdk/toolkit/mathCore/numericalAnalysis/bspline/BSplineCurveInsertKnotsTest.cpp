#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotAlgorithms.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineCurveKnotModification.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineSurfaceKnotModification.h"

#include <gtest/gtest.h>

#include <cmath>
#include <initializer_list>
#include <limits>

namespace
{
constexpr int    THE_DEGREE    = 3;
constexpr double THE_PI        = 3.141592653589793;
constexpr double THE_TOLERANCE = 8.881784197001252e-16;

//==================================================================================================

// The middle knot is one ulp below PI, as in the failing insertion.
void setInsertionKnots(RangedArray<double>& knots,
                       RangedArray<int>&    multiplicities,
                       const bool           periodic)
{
  for (size_t offset = 0; offset < knots.size(); ++offset)
  {
    knots.changeAt(offset) = 2.0 * THE_PI * static_cast<double>(offset) / 22;
    multiplicities.changeAt(offset) = 1;
  }
  knots.changeAt(11) = std::nextafter(THE_PI, 0.0);
  knots.changeAt(22) = 2.0 * THE_PI;
  if (!periodic)
  {
    multiplicities.changeAt(0) = multiplicities.changeAt(22) = THE_DEGREE + 1;
  }
}

//==================================================================================================

// Check the raw 2D interface, including the output arrays used by the curve wrappers.
void checkInsertion(const RangedArray<double>& insertedKnots,
                    const RangedArray<int>*    insertedMultiplicities,
                    const bool                 addMultiplicities,
                    const bool                 periodic,
                    const int                  expectedKnots,
                    const int                  expectedPoles)
{
  RangedArray<double> knots(1, 23);
  RangedArray<int>    multiplicities(1, 23);
  setInsertionKnots(knots, multiplicities, periodic);
  const int           oldNumberOfPoles = BSplineKnotAlgorithms::getNumberOfPoles(THE_DEGREE, periodic, multiplicities);
  RangedArray<double> poles(1, 2 * oldNumberOfPoles);
  for (int index = poles.getLower(); index <= poles.getUpper(); ++index)
  {
    poles(index) = index;
  }

  int numberOfPoles = 0, numberOfKnots = 0;
  ASSERT_TRUE(BSplineCurveKnotModification::prepareInsertKnots(THE_DEGREE,
                                           periodic,
                                           knots,
                                           multiplicities,
                                           insertedKnots,
                                           insertedMultiplicities,
                                           numberOfPoles,
                                           numberOfKnots,
                                           THE_TOLERANCE,
                                           addMultiplicities));
  ASSERT_EQ(numberOfKnots, expectedKnots);
  ASSERT_EQ(numberOfPoles, expectedPoles);

  // Keep guard elements outside the declared result bounds. Unchecked writes in
  // a build without precondition checks remain inside this storage and fail the assertions.
  const double        guardValue = std::numeric_limits<double>::quiet_NaN();
  RangedArray<double> knotStorage(1, numberOfKnots + THE_DEGREE + 1);
  RangedArray<int>    multiplicityStorage(1, knotStorage.getLength());
  RangedArray<double> poleStorage(1, 2 * numberOfPoles + 2 * (THE_DEGREE + 1));
  knotStorage.init(guardValue);
  multiplicityStorage.init(-1);
  poleStorage.init(guardValue);
  RangedArray<double> newKnots(knotStorage.getFirst(), 1, numberOfKnots);
  RangedArray<int>    newMultiplicities(multiplicityStorage.getFirst(), 1, numberOfKnots);
  RangedArray<double> newPoles(poleStorage.getFirst(), 1, 2 * numberOfPoles);
  BSplineCurveKnotModification::insertKnots(THE_DEGREE,
                        periodic,
                        2,
                        poles,
                        knots,
                        multiplicities,
                        insertedKnots,
                        insertedMultiplicities,
                        newPoles,
                        newKnots,
                        newMultiplicities,
                        THE_TOLERANCE,
                        addMultiplicities);

  int writtenKnots = 0;
  for (int index = knotStorage.getLower(); index <= knotStorage.getUpper(); ++index)
  {
    if (std::isfinite(knotStorage(index)))
    {
      ++writtenKnots;
    }
    if (index > numberOfKnots)
    {
      EXPECT_TRUE(std::isnan(knotStorage(index)));
      EXPECT_EQ(multiplicityStorage(index), -1);
    }
  }
  ASSERT_EQ(writtenKnots, numberOfKnots);
  for (int index = newKnots.getLower(); index <= newKnots.getUpper(); ++index)
  {
    ASSERT_TRUE(std::isfinite(newKnots(index)));
    ASSERT_GT(newMultiplicities(index), 0);
    if (index > newKnots.getLower())
    {
      ASSERT_GT(newKnots(index), newKnots(index - 1));
    }
  }
  ASSERT_EQ(BSplineKnotAlgorithms::getNumberOfPoles(THE_DEGREE, periodic, newMultiplicities), numberOfPoles);
  for (int index = poleStorage.getLower(); index <= poleStorage.getUpper(); ++index)
  {
    if (index <= newPoles.getUpper())
    {
      ASSERT_TRUE(std::isfinite(poleStorage(index)));
    }
    else
    {
      EXPECT_TRUE(std::isnan(poleStorage(index)));
    }
  }

  RangedArray<Vector2Dd> oldPoints(1, oldNumberOfPoles);
  RangedArray<Vector2Dd> newPoints(1, numberOfPoles);
  for (int index = 1; index <= oldNumberOfPoles; ++index)
  {
    oldPoints(index) = Vector2Dd(poles(2 * index - 1), poles(2 * index));
  }
  for (int index = 1; index <= numberOfPoles; ++index)
  {
    newPoints(index) = Vector2Dd(newPoles(2 * index - 1), newPoles(2 * index));
  }

  // The poles are at most 50. This allows roundoff from cubic insertion and
  // evaluation while detecting changed geometry or wrapped pole writes.
  for (int sample = 0; sample <= 64; ++sample)
  {
    const double parameter = 2.0 * THE_PI * sample / 64;
    Vector2Dd    oldPoint, newPoint;
    BSplineCurveAlgorithms::computePoint(parameter,
                 0,
                 THE_DEGREE,
                 periodic,
                 oldPoints,
                 nullptr,
                 knots,
                 &multiplicities,
                 oldPoint);
    BSplineCurveAlgorithms::computePoint(parameter,
                 0,
                 THE_DEGREE,
                 periodic,
                 newPoints,
                 nullptr,
                 newKnots,
                 &newMultiplicities,
                 newPoint);
    EXPECT_NEAR(oldPoint.distance(newPoint), 0.0, 1.0e-11) << "U=" << parameter;
  }
  for (const double parameter : insertedKnots)
  {
    Vector2Dd oldPoint, newPoint;
    BSplineCurveAlgorithms::computePoint(parameter,
                 0,
                 THE_DEGREE,
                 periodic,
                 oldPoints,
                 nullptr,
                 knots,
                 &multiplicities,
                 oldPoint);
    BSplineCurveAlgorithms::computePoint(parameter,
                 0,
                 THE_DEGREE,
                 periodic,
                 newPoints,
                 nullptr,
                 newKnots,
                 &newMultiplicities,
                 newPoint);
    EXPECT_NEAR(oldPoint.distance(newPoint), 0.0, 1.0e-11);
  }
}
} // namespace

//==================================================================================================

TEST(BSplineCurveAlgorithmsTest, InsertKnots_NontransitiveTolerance_CountsAndGeometry)
{
  RangedArray<double> insertedKnots(1, 2);
  RangedArray<int>    insertedMultiplicities(1, 2);
  insertedKnots(1) = THE_PI;
  insertedKnots(2) = 3.141592653589794;
  insertedMultiplicities.init(THE_DEGREE);
  checkInsertion(insertedKnots, &insertedMultiplicities, false, false, 23, 27);
}

//==================================================================================================

TEST(BSplineCurveAlgorithmsTest, InsertKnots_SecondKnotUlpScan_CountsAndGeometry)
{
  RangedArray<double> insertedKnots(-1, 0);
  RangedArray<int>    insertedMultiplicities(-1, 0);
  insertedKnots(-1) = insertedKnots(0) = THE_PI;
  insertedMultiplicities.init(THE_DEGREE);
  for (int offset = 0; offset <= 8; ++offset)
  {
    SCOPED_TRACE(offset);
    for (const bool isPeriodic : {false, true})
    {
      for (const bool addMultiplicities : {false, true})
      {
        SCOPED_TRACE(isPeriodic);
        SCOPED_TRACE(addMultiplicities);
        const int numberOfKnots = offset <= 2 ? 23 : 24;
        const int numberOfPoles = (isPeriodic ? 24 : 27) + (offset <= 2 ? 0 : 3);
        checkInsertion(insertedKnots, &insertedMultiplicities, addMultiplicities, isPeriodic, numberOfKnots, numberOfPoles);
      }
    }
    insertedKnots(0) = std::nextafter(insertedKnots(0), std::numeric_limits<double>::infinity());
  }
}

//==================================================================================================

TEST(BSplineCurveAlgorithmsTest, InsertKnots_GroupMultiplicities_MaximumAndSum)
{
  RangedArray<double> insertedKnots(1, 2);
  RangedArray<int>    insertedMultiplicities(1, 2);
  insertedKnots(1) = THE_PI;
  insertedKnots(2) = 3.141592653589794;
  insertedMultiplicities(1) = 1;
  insertedMultiplicities(2) = THE_DEGREE;
  checkInsertion(insertedKnots, &insertedMultiplicities, false, false, 23, 27);
  checkInsertion(insertedKnots, &insertedMultiplicities, true, false, 23, 27);
  checkInsertion(insertedKnots, nullptr, false, false, 23, 25);
  checkInsertion(insertedKnots, nullptr, true, false, 23, 27);
  insertedMultiplicities(1) = -1;
  insertedMultiplicities(2) = 0;
  checkInsertion(insertedKnots, &insertedMultiplicities, true, false, 23, 25);
  insertedKnots(2) = THE_PI + 0.1;
  insertedMultiplicities.init(THE_DEGREE);
  checkInsertion(insertedKnots, &insertedMultiplicities, false, false, 24, 30);
}

//==================================================================================================

TEST(BSplineCurveAlgorithmsTest, InsertKnots_PeriodicEndpoints_CountOnce)
{
  RangedArray<double> insertedKnots(1, 2);
  RangedArray<int>    insertedMultiplicities(1, 2);
  insertedKnots(1) = 0.0;
  insertedKnots(2) = 2.0 * THE_PI;
  insertedMultiplicities.init(THE_DEGREE);
  checkInsertion(insertedKnots, &insertedMultiplicities, false, true, 23, 24);
  insertedMultiplicities.init(1);
  checkInsertion(insertedKnots, &insertedMultiplicities, true, true, 23, 23);
}

//==================================================================================================

TEST(BSplineCurveAlgorithmsTest, PrepareInsertKnots_DecreasingWithinGroup_Rejects)
{
  RangedArray<double> knots(1, 23), insertedKnots(1, 3);
  RangedArray<int>    multiplicities(1, 23);
  setInsertionKnots(knots, multiplicities, false);
  insertedKnots(1) = THE_PI;
  insertedKnots(2) = std::nextafter(THE_PI, std::numeric_limits<double>::infinity());
  insertedKnots(3) = THE_PI;
  int numberOfPoles = 0, numberOfKnots = 0;
  EXPECT_FALSE(BSplineCurveKnotModification::prepareInsertKnots(THE_DEGREE,
                                            false,
                                            knots,
                                            multiplicities,
                                            insertedKnots,
                                            nullptr,
                                            numberOfPoles,
                                            numberOfKnots,
                                            THE_TOLERANCE,
                                            false));
}

//==================================================================================================

TEST(BSplineCurveAlgorithmsTest, InsertKnots_NontransitiveTolerance_BothDirections)
{
  RangedArray<double> knots(1, 23), insertedKnots(1, 2);
  RangedArray<int>    multiplicities(1, 23), insertedMultiplicities(1, 2);
  setInsertionKnots(knots, multiplicities, false);
  insertedKnots(1) = THE_PI;
  insertedKnots(2) = 3.141592653589794;
  insertedMultiplicities.init(THE_DEGREE);
  int numberOfPoles = 0, numberOfKnots = 0;
  ASSERT_TRUE(BSplineCurveKnotModification::prepareInsertKnots(THE_DEGREE,
                                           false,
                                           knots,
                                           multiplicities,
                                           insertedKnots,
                                           &insertedMultiplicities,
                                           numberOfPoles,
                                           numberOfKnots,
                                           THE_TOLERANCE,
                                           false));
  ASSERT_EQ(numberOfPoles, 27);
  ASSERT_EQ(numberOfKnots, 23);
  for (const bool isUDirection : {false, true})
  {
    SCOPED_TRACE(isUDirection);
    RangedArray2D<Vector3Dd> poles(1, isUDirection ? 25 : 2, 1, isUDirection ? 2 : 25);
    RangedArray2D<Vector3Dd> newPoles(1, isUDirection ? numberOfPoles : 2, 1, isUDirection ? 2 : numberOfPoles);
    for (int row = poles.getLowerRow(); row <= poles.getUpperRow(); ++row)
    {
      for (int column = poles.getLowerCol(); column <= poles.getUpperCol(); ++column)
      {
        const int along  = isUDirection ? row : column;
        const int across = isUDirection ? column : row;
        poles(row, column)  = Vector3Dd(2 * along - 1, 2 * along, across);
      }
    }
    RangedArray<double> knotStorage(1, numberOfKnots + THE_DEGREE + 1);
    RangedArray<int>    multiplicityStorage(1, knotStorage.getLength());
    knotStorage.init(std::numeric_limits<double>::quiet_NaN());
    multiplicityStorage.init(-1);
    RangedArray<double> newKnots(knotStorage.getFirst(), 1, numberOfKnots);
    RangedArray<int>    newMultiplicities(multiplicityStorage.getFirst(), 1, numberOfKnots);
    BSplineSurfaceKnotModification::insertKnots(isUDirection,
                          THE_DEGREE,
                          false,
                          poles,
                          nullptr,
                          knots,
                          multiplicities,
                          insertedKnots,
                          &insertedMultiplicities,
                          newPoles,
                          nullptr,
                          newKnots,
                          newMultiplicities,
                          THE_TOLERANCE,
                          false);
    for (int index = numberOfKnots + 1; index <= knotStorage.getUpper(); ++index)
    {
      ASSERT_TRUE(std::isnan(knotStorage(index)));
      ASSERT_EQ(multiplicityStorage(index), -1);
    }
    ASSERT_EQ(BSplineKnotAlgorithms::getNumberOfPoles(THE_DEGREE, false, newMultiplicities), numberOfPoles);
    RangedArray<Vector3Dd> oldRow(1, 25), newRow(1, numberOfPoles);
    for (int across = 1; across <= 2; ++across)
    {
      for (int index = 1; index <= 25; ++index)
      {
        oldRow(index) = isUDirection ? poles(index, across) : poles(across, index);
      }
      for (int index = 1; index <= numberOfPoles; ++index)
      {
        newRow(index) = isUDirection ? newPoles(index, across) : newPoles(across, index);
      }
      for (int sample = 0; sample <= 32; ++sample)
      {
        const double parameter = 2.0 * THE_PI * sample / 32;
        Vector3Dd    oldPoint, newPoint;
        BSplineCurveAlgorithms::computePoint(parameter,
                     0,
                     THE_DEGREE,
                     false,
                     oldRow,
                     nullptr,
                     knots,
                     &multiplicities,
                     oldPoint);
        BSplineCurveAlgorithms::computePoint(parameter,
                     0,
                     THE_DEGREE,
                     false,
                     newRow,
                     nullptr,
                     newKnots,
                     &newMultiplicities,
                     newPoint);
        EXPECT_NEAR(oldPoint.distance(newPoint), 0.0, 1.0e-11);
      }
    }
  }
}

TEST(BSplineCurveAlgorithmsTest, PeriodicInsertionAcrossEpsilonChangeKeepsSeamMultiplicity)
{
  const double              values[]   = {0., 2., 4., 6., 8.};
  const int                 counts[]   = {1, 1, 1, 1, 1};
  const double              requests[] = {1. - 2.220446049250313e-16, 1.};
  const RangedArray<double> knots(values[0], 1, 5);
  const RangedArray<int>    multiplicities(counts[0], 1, 5);
  const RangedArray<double> insertedKnots(requests[0], 1, 2);
  int                       numberOfPoles = 0, numberOfKnots = 0;
  ASSERT_TRUE(BSplineCurveKnotModification::prepareInsertKnots(3,
                                           true,
                                           knots,
                                           multiplicities,
                                           insertedKnots,
                                           nullptr,
                                           numberOfPoles,
                                           numberOfKnots,
                                           0.,
                                           true));
  ASSERT_EQ(numberOfKnots, 6);
  ASSERT_EQ(numberOfPoles, 6);
  RangedArray<double> poles(1, 4), newPoles(1, numberOfPoles), newKnots(1, numberOfKnots);
  RangedArray<int>    newMultiplicities(1, numberOfKnots);
  poles.init(1.);
  BSplineCurveKnotModification::insertKnots(3,
                        true,
                        1,
                        poles,
                        knots,
                        multiplicities,
                        insertedKnots,
                        nullptr,
                        newPoles,
                        newKnots,
                        newMultiplicities,
                        0.,
                        true);
  EXPECT_EQ(newMultiplicities.getFirst(), 1);
  EXPECT_EQ(newMultiplicities(2), 2);
  EXPECT_EQ(newMultiplicities.getLast(), 1);
}

TEST(BSplineCurveAlgorithmsTest, DegreeZeroRepeatedRequestsPreservePoleCount)
{
  const double              values[]   = {0., 1.};
  const int                 counts[]   = {1, 1};
  const double              requests[] = {0.5, 0.5};
  const RangedArray<double> knots(values[0], 1, 2);
  const RangedArray<int>    multiplicities(counts[0], 1, 2);
  const RangedArray<double> insertedKnots(requests[0], 1, 2);
  int                       numberOfPoles = 0, numberOfKnots = 0;
  ASSERT_TRUE(BSplineCurveKnotModification::prepareInsertKnots(0,
                                           false,
                                           knots,
                                           multiplicities,
                                           insertedKnots,
                                           nullptr,
                                           numberOfPoles,
                                           numberOfKnots,
                                           0.,
                                           false));
  EXPECT_EQ(numberOfKnots, 2);
  EXPECT_EQ(numberOfPoles, 1);
}

TEST(BSplineCurveAlgorithmsTest, InsertKnots_DifferentLowerBounds_SamePoles)
{
  const double              values[]   = {0., 1., 2.};
  const int                 counts[]   = {4, 1, 4};
  const double              requests[] = {0.5, 1.5};
  const double              ordinates[] = {1., 4., 2., 7., 3.};
  const RangedArray<double> knots(values[0], 1, 3);
  const RangedArray<int>    multiplicities(counts[0], 1, 3);
  const RangedArray<double> insertedKnots(requests[0], 1, 2);
  const RangedArray<double> poles(ordinates[0], 1, 5);
  const double              expectedPoles[] = {1., 2.5, 3.5, 3.3125, 5.75, 5., 3.};
  for (int polesLower = 0; polesLower <= 2; ++polesLower)
  {
    // The elements around the result detect a write in a wrong place
    RangedArray<double> storage(0, 10);
    storage.init(-1.);
    RangedArray<double> newPoles(storage(2), polesLower, polesLower + 6);
    RangedArray<double> newKnots(1, 5);
    RangedArray<int>    newMultiplicities(1, 5);
    BSplineCurveKnotModification::insertKnots(3, false, 1, poles, knots, multiplicities, insertedKnots, nullptr,
                                              newPoles, newKnots, newMultiplicities, 0., true);
    for (int index = storage.getLower(); index <= storage.getUpper(); ++index)
    {
      const double expected = index >= 2 && index <= 8 ? expectedPoles[index - 2] : -1.;
      EXPECT_NEAR(storage(index), expected, 1e-14) << "lower bound " << polesLower << ", element " << index;
    }
  }
}
