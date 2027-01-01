#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Exception.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/curve/nurbs/NurbsCurve.h"
#include "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

#define PLANE_CONTROLS "control 0 0 0\ncontrol 0 2 0\ncontrol 2 0 0\ncontrol 2 2 0\n"
#define CURVE_CONTROLS "control 0 0 0\ncontrol 1 0 0\n"
#define U_KNOTS "uknots 0 0 1 1\n"
#define V_KNOTS "vknots 0 0 1 1\n"

// Writes a scene with the text and a camera
/// BORROW: `textRef`: valid during the call; never deleted here.
static String writeScene(const char* textRef)
{
    const String path = vitralTestTempDir() + "reader_mit_nurbs.ray";
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fileRef = fopen(path.c_str(), "w");
    if ( fileRef != NULL ) {
        fputs("eye 0 5 5\nlookat 0 0 0\nup 0 1 0\n", fileRef);
        fputs(textRef, fileRef);
        fclose(fileRef);
    }
    return path;
}

TEST(ReaderMitNurbsBlockTest, given_rationalCurve_when_reading_then_itIsAnArcOfCircle) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    const String path = writeScene("nurbs curve 2\nknots 0 0 0\nknots 1 1 1 # the same list\n"
        "control 1 0 0\ncontrol 1 1 0 0.70710678118654752\ncontrol 0 1 0\nend\n");

    // Action
    reader.importEnvironment(path.c_str(), &scene);
    remove(path.c_str());

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    /// BORROW: owned by `scene`; never deleted here.
    const NurbsCurve* curveRef = vitralTestCast(
        scene.getSimpleBodies().get(0)->getGeometry(), NurbsCurve::CLASS, (const NurbsCurve*)0);
    ASSERT_NE(NULL, curveRef);
    for ( double u = 0.0; u <= 1.0; u += 0.125 ) {
        EXPECT_NEAR(1.0, curveRef->evaluatePoint(u).length(), 1e-14);
    }
}

TEST(ReaderMitNurbsBlockTest, given_surface_when_reading_then_controlPointsGoInTheOrderOfV) {
    // 1. Arrange
    SimpleScene scene;
    ReaderMitScene reader;
    const String path = writeScene("nurbs surface 1 1\n" U_KNOTS V_KNOTS PLANE_CONTROLS "end\n");

    // Action
    reader.importEnvironment(path.c_str(), &scene);
    remove(path.c_str());

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    /// BORROW: owned by `scene`; never deleted here.
    const NurbsSurface* surfaceRef = vitralTestCast(
        scene.getSimpleBodies().get(0)->getGeometry(), NurbsSurface::CLASS, (const NurbsSurface*)0);
    ASSERT_NE(NULL, surfaceRef);
    EXPECT_NEAR(0.0, surfaceRef->evaluatePoint(0.25, 0.75).distance(Vector3Dd(0.5, 1.5, 0.0)), 1e-14);
}

TEST(ReaderMitNurbsBlockTest, given_malformedBlocks_when_reading_then_rejectsThem) {
    // 1. Arrange
    const char* blocks[] = {
        "nurbs\nend\n",
        "nurbs solid 1\nend\n",
        "nurbs curve 0\nend\n",
        "nurbs curve 99\nend\n",
        "nurbs surface 1\nend\n",
        "nurbs curve 1\nknots 0 0 1 1\nend\n",
        "nurbs curve 1\nknots 0 1 0 1\n" CURVE_CONTROLS "end\n",
        "nurbs curve 1\nknots 0 0 1 x\n" CURVE_CONTROLS "end\n",
        "nurbs curve 1\nknots 0 0 0 0\n" CURVE_CONTROLS "end\n",
        "nurbs curve 1\nknots 0 0 0 1\n" CURVE_CONTROLS "end\n",
        "nurbs curve 1\nuknots 0 0 1 1\n" CURVE_CONTROLS "end\n",
        "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 0\nend\n",
        "nurbs curve 1\nknots 0 0 1 1\ncontrol 0 0 0\ncontrol 1 0 0 1 1\nend\n",
        "nurbs curve 1\nknots 0 0 1 1\nsphere 0 0 0 1\n" CURVE_CONTROLS "end\n",
        "nurbs curve 1\nknots 0 0 1 1\n" CURVE_CONTROLS,
        "nurbs surface 1 1\n" U_KNOTS PLANE_CONTROLS "end\n",
        "nurbs surface 1 1\n" U_KNOTS V_KNOTS PLANE_CONTROLS "control 0 0 0\nend\n",
        "csg union\nnurbs surface 1 1\n" U_KNOTS V_KNOTS PLANE_CONTROLS "end\nend\n"};
    const int count = (int)(sizeof(blocks) / sizeof(blocks[0]));

    for ( int i = 0; i < count; i++ ) {
        SimpleScene scene;
        ReaderMitScene reader;
        const String path = writeScene(blocks[i]);

        // Action / Assert
        EXPECT_THROW(reader.importEnvironment(path.c_str(), &scene), Exception);
        remove(path.c_str());
    }
}

VITRAL_TEST_MAIN()
