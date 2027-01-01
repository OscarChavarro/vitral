#include <gtest/gtest.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "java/lang/Exception.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

namespace {

const std::string CAMERA = "eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n";
const std::string PLANE_CONTROLS = "control 0 0 0\ncontrol 0 2 0\ncontrol 2 0 0\ncontrol 2 2 0\n";

void readScene(const std::string& text, SimpleScene& outScene)
{
    const std::string path = testing::TempDir() + "reader_mit_nurbs_" +
        testing::UnitTest::GetInstance()->current_test_info()->name() + ".ray";
    FILE* file = fopen(path.c_str(), "w");
    ASSERT_NE(nullptr, file);
    fputs((CAMERA + text).c_str(), file);
    fclose(file);
    ReaderMitScene reader;
    try {
        reader.importEnvironment(path.c_str(), &outScene);
    }
    catch (...) {
        remove(path.c_str());
        throw;
    }
    remove(path.c_str());
}

}

TEST(ReaderMitNurbsBlockTest, given_rationalCurve_when_reading_then_itIsAnArcOfCircle) {
    SimpleScene scene;
    readScene("nurbs curve 2\nknots 0 0 0\nknots 1 1 1 # the same list\n"
        "control 1 0 0\ncontrol 1 1 0 0.70710678118654752\ncontrol 0 1 0\nend\n", scene);
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    const NurbsCurve* curve = dynamic_cast<const NurbsCurve*>(scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(nullptr, curve);
    for (double u = 0.0; u <= 1.0; u += 0.125) EXPECT_NEAR(1.0, curve->evaluatePoint(u).length(), 1e-14);
}

TEST(ReaderMitNurbsBlockTest, given_surface_when_reading_then_controlPointsGoInTheOrderOfV) {
    SimpleScene scene;
    readScene("nurbs surface 1 1\nuknots 0 0 1 1\nvknots 0 0 1 1\n" + PLANE_CONTROLS + "end\n", scene);
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    const NurbsSurface* surface = dynamic_cast<const NurbsSurface*>(scene.getSimpleBodies().get(0)->getGeometry());
    ASSERT_NE(nullptr, surface);
    EXPECT_NEAR(0.0, surface->evaluatePoint(0.25, 0.75).distance(Vector3Dd(0.5, 1.5, 0.0)), 1e-14);
}

TEST(ReaderMitNurbsBlockTest, given_malformedBlocks_when_reading_then_rejectsThem) {
    const std::string uKnots = "uknots 0 0 1 1\n";
    const std::string vKnots = "vknots 0 0 1 1\n";
    const std::string surface = "nurbs surface 1 1\n";
    const std::string curveControls = "control 0 0 0\ncontrol 1 0 0\n";
    const std::string blocks[] = {
        "nurbs\nend\n",
        "nurbs solid 1\nend\n",
        "nurbs curve 0\nend\n",
        "nurbs curve 99\nend\n",
        "nurbs surface 1\nend\n",
        "nurbs curve 1\nknots 0 0 1 1\nend\n",
        "nurbs curve 1\nknots 0 1 0 1\n" + curveControls + "end\n",
        "nurbs curve 1\nknots 0 0 1 x\n" + curveControls + "end\n",
        "nurbs curve 1\nknots 0 0 0 0\n" + curveControls + "end\n",
        "nurbs curve 1\nknots 0 0 0 1\n" + curveControls + "end\n",
        "nurbs curve 1\nuknots 0 0 1 1\n" + curveControls + "end\n",
        "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 0\nend\n",
        "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 1 1\nend\n",
        "nurbs curve 1\nknots 0 0 1 1\nsphere 0 0 0 1\n" + curveControls + "end\n",
        "nurbs curve 1\nknots 0 0 1 1\n" + curveControls,
        surface + uKnots + PLANE_CONTROLS + "end\n",
        surface + uKnots + vKnots + PLANE_CONTROLS + "control 0 0 0\nend\n",
        "csg union\n" + surface + uKnots + vKnots + PLANE_CONTROLS + "end\nend\n"};
    int index = 0;
    for (const std::string& block : blocks) {
        SimpleScene scene;
        EXPECT_THROW(readScene(block, scene), java::Exception) << index;
        index++;
    }
}
