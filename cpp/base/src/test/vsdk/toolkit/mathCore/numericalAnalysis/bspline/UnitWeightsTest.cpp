#include "vsdk/toolkit/common/dataStructures/RangedArray.h"
#include "vsdk/toolkit/common/dataStructures/RangedArray2D.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/bspline/UnitWeights.h"

#include <gtest/gtest.h>

TEST(UnitWeightsTest, Curve_SmallSize_ReturnsNonOwning)
{
  const int                 numberOfPoles = 10;
  const RangedArray<double> weights = UnitWeights::forCurve(numberOfPoles);

  EXPECT_EQ(weights.getLower(), 1);
  EXPECT_EQ(weights.getUpper(), numberOfPoles);
  EXPECT_EQ(weights.getLength(), numberOfPoles);
  EXPECT_FALSE(weights.isDeletable());

  for (int poleIndex = 1; poleIndex <= numberOfPoles; ++poleIndex)
  {
    EXPECT_DOUBLE_EQ(weights(poleIndex), 1.0);
  }
}

TEST(UnitWeightsTest, Curve_MaxSize_ReturnsNonOwning)
{
  const int                 numberOfPoles = UnitWeights::getMaximumSize();
  const RangedArray<double> weights = UnitWeights::forCurve(numberOfPoles);

  EXPECT_EQ(weights.getLength(), numberOfPoles);
  EXPECT_FALSE(weights.isDeletable());

  EXPECT_DOUBLE_EQ(weights(1), 1.0);
  EXPECT_DOUBLE_EQ(weights(numberOfPoles), 1.0);
}

TEST(UnitWeightsTest, Curve_OverMaxSize_ReturnsOwning)
{
  const int                 numberOfPoles = UnitWeights::getMaximumSize() + 1;
  const RangedArray<double> weights = UnitWeights::forCurve(numberOfPoles);

  EXPECT_EQ(weights.getLower(), 1);
  EXPECT_EQ(weights.getUpper(), numberOfPoles);
  EXPECT_EQ(weights.getLength(), numberOfPoles);
  EXPECT_TRUE(weights.isDeletable());

  for (int poleIndex = 1; poleIndex <= numberOfPoles; ++poleIndex)
  {
    EXPECT_DOUBLE_EQ(weights(poleIndex), 1.0);
  }
}

TEST(UnitWeightsTest, Curve_SingleElement)
{
  const RangedArray<double> weights = UnitWeights::forCurve(1);

  EXPECT_EQ(weights.getLength(), 1);
  EXPECT_FALSE(weights.isDeletable());
  EXPECT_DOUBLE_EQ(weights(1), 1.0);
}

TEST(UnitWeightsTest, MaxSize_IsPositive)
{
  EXPECT_GT(UnitWeights::getMaximumSize(), 0);
  EXPECT_EQ(UnitWeights::getMaximumSize(), 2049);
}

TEST(UnitWeightsTest, Surface_SmallSurface_ReturnsNonOwning)
{
  const int                   numberOfUPoles     = 4;
  const int                   numberOfVPoles     = 5;
  const RangedArray2D<double> weights = UnitWeights::forSurface(numberOfUPoles, numberOfVPoles);

  EXPECT_EQ(weights.getColLength(), numberOfUPoles);
  EXPECT_EQ(weights.getRowLength(), numberOfVPoles);
  EXPECT_EQ(weights.size(), numberOfUPoles * numberOfVPoles);
  EXPECT_FALSE(weights.isDeletable());

  for (int row = 1; row <= numberOfUPoles; ++row)
  {
    for (int column = 1; column <= numberOfVPoles; ++column)
    {
      EXPECT_DOUBLE_EQ(weights(row, column), 1.0);
    }
  }
}

TEST(UnitWeightsTest, Surface_MaxBezierSize_ReturnsNonOwning)
{
  // Max Bezier: 26x26 = 676 poles, well within limit
  const int                   numberOfUPoles     = 26;
  const int                   numberOfVPoles     = 26;
  const RangedArray2D<double> weights = UnitWeights::forSurface(numberOfUPoles, numberOfVPoles);

  EXPECT_EQ(weights.size(), numberOfUPoles * numberOfVPoles);
  EXPECT_FALSE(weights.isDeletable());
  EXPECT_DOUBLE_EQ(weights(1, 1), 1.0);
  EXPECT_DOUBLE_EQ(weights(numberOfUPoles, numberOfVPoles), 1.0);
}

TEST(UnitWeightsTest, Surface_AtMaxLimit_ReturnsNonOwning)
{
  // Exactly at the limit: 2049 total poles
  const int                   numberOfUPoles     = 3;
  const int                   numberOfVPoles     = 683;
  const RangedArray2D<double> weights = UnitWeights::forSurface(numberOfUPoles, numberOfVPoles);

  EXPECT_EQ(weights.size(), numberOfUPoles * numberOfVPoles);
  EXPECT_FALSE(weights.isDeletable());
  EXPECT_DOUBLE_EQ(weights(1, 1), 1.0);
  EXPECT_DOUBLE_EQ(weights(numberOfUPoles, numberOfVPoles), 1.0);
}

TEST(UnitWeightsTest, Surface_OverMaxLimit_ReturnsOwning)
{
  // Over the limit: needs allocation
  const int                   numberOfUPoles     = 50;
  const int                   numberOfVPoles     = 50;
  const RangedArray2D<double> weights = UnitWeights::forSurface(numberOfUPoles, numberOfVPoles);

  EXPECT_EQ(weights.getColLength(), numberOfUPoles);
  EXPECT_EQ(weights.getRowLength(), numberOfVPoles);
  EXPECT_EQ(weights.size(), numberOfUPoles * numberOfVPoles);
  EXPECT_TRUE(weights.isDeletable());

  for (int row = 1; row <= numberOfUPoles; ++row)
  {
    for (int column = 1; column <= numberOfVPoles; ++column)
    {
      EXPECT_DOUBLE_EQ(weights(row, column), 1.0);
    }
  }
}

TEST(UnitWeightsTest, Surface_SingleElement)
{
  const RangedArray2D<double> weights = UnitWeights::forSurface(1, 1);

  EXPECT_EQ(weights.size(), 1);
  EXPECT_FALSE(weights.isDeletable());
  EXPECT_DOUBLE_EQ(weights(1, 1), 1.0);
}
