#include <cmath>
#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"

#include "support/GeometryDifference.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"

/** Hills between 0 and 2 `amplitude`, in the box of the whole grid */
static HeightFieldSolid *
createHills(int columns, int rows, double amplitude, double water)
{
    HeightFieldSolid *field = new HeightFieldSolid(columns, rows, Vector3Dd(0.0, water, 0.0),
        Vector3Dd(columns - 1.0, 2.0 * amplitude, rows - 1.0));
    for (int z = 0; z < rows; z++) {
        for (int x = 0; x < columns; x++) {
            const double wave = std::sin(17.0 * x / columns) * std::cos(13.0 * z / rows) +
                0.3 * std::sin(2.1 * x + 1.3 * z);
            field->setHeight(x, z, amplitude * (1.0 + wave / 1.3));
        }
    }
    field->updateBlocks();
    return field;
}

TEST(VulkanHeightFieldTest, SmallFields)
{
    GeometryDifference::check("Height field of one cell", createHills(2, 2, 0.5, -0.5), 0);
    GeometryDifference::check("Height field of 9 x 14", createHills(9, 14, 2.0, 0.0), 0);
}

TEST(VulkanHeightFieldTest, LargeField)
{
    GeometryDifference::check("Height field of 200 x 150", createHills(200, 150, 9.0, 4.0), 0);
}

TEST(VulkanHeightFieldTest, BoxThatCutsTheField)
{
    // Not at the points of the grid, and lower than the highest hills
    HeightFieldSolid *field = createHills(33, 33, 3.0, 0.0);
    field->setBounds(Vector3Dd(2.4, 1.0, 3.7), Vector3Dd(25.2, 4.5, 30.6));
    field->updateBlocks();
    GeometryDifference::check("Height field cut by its box", field, 0);
}

TEST(VulkanHeightFieldTest, InsideConstructiveSolids)
{
    const CsgBodyEvaluator evaluators[] = {
        CsgBodyEvaluator::ROTH, CsgBodyEvaluator::CROSSING_MEMBERSHIP};
    for (int e = 0; e < 2; e++) {
        CsgBody *body = new CsgBody(CsgOperation::DIFFERENCE, evaluators[e]);
        SimpleBody *field = new SimpleBody();
        field->setGeometry(createHills(33, 33, 3.0, 1.0));
        const Matrix4x4d forward = Matrix4x4d().translation(-1.6, -1.6, 0.0)
            .multiply(Matrix4x4d().axisRotation(1.5707963, 1.0, 0.0, 0.0))
            .multiply(Matrix4x4d().scale(0.1, 0.1, 0.1));
        field->setAffinePlacement(forward, forward.inverse());
        body->addLeaf(0, field);
        SimpleBody *box = new SimpleBody();
        box->setGeometry(new Box(Vector3Dd(-0.8, -3.0, -1.0), Vector3Dd(0.7, 0.4, 5.0)));
        body->addLeaf(0, box);
        GeometryDifference::checkBody("Height field without a box", body, 0, 0.02);
    }
}
