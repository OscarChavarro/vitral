#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetCommands.h"

/**
Exercises the state of a single `Viewport`: its cameras, its area as a
percentage and in pixels, its title area and its display commands.

C++ counterpart of Java's `ViewportTest`.
*/

namespace {

const double EPS = 1.0e-9;

} // namespace

TEST(ViewportTest, given_aNewViewport_when_reading_then_showsAPerspectivePhongViewWithGrid)
{
    // Action
    Viewport viewport;

    // Assert
    EXPECT_EQ(viewport.getActiveCamera(), viewport.getPerspectiveCamera());
    EXPECT_STREQ(viewport.getTitle().c_str(), "Perspective");
    EXPECT_EQ(viewport.getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_Z_BUFFER));
    EXPECT_TRUE(viewport.isShowGrid());
    EXPECT_TRUE(viewport.isActive());
    EXPECT_TRUE(viewport.useFullContainerArea());
    EXPECT_EQ(viewport.getBorder(), 2);
    EXPECT_EQ(viewport.getRendererConfiguration()->getShadingType(),
        static_cast<int>(RendererConfiguration::SHADING_TYPE_PHONG));
}

TEST(ViewportTest, given_theOrthogonalCameras_when_reading_then_eachOneLooksAtTheOriginAlongItsAxis)
{
    // 1. Arrange
    Viewport viewport;

    // Action
    Vector3Dd top = viewport.getTopCamera()->getFront();
    Vector3Dd bottom = viewport.getBottomCamera()->getFront();
    Vector3Dd left = viewport.getLeftCamera()->getFront();
    Vector3Dd front = viewport.getFrontCamera()->getFront();

    // Assert
    // (each camera is at a distance of 5, looking to the origin)
    EXPECT_NEAR(top.distance(Vector3Dd(0, 0, -1)), 0.0, EPS);
    EXPECT_NEAR(bottom.distance(Vector3Dd(0, 0, 1)), 0.0, EPS);
    EXPECT_NEAR(left.distance(Vector3Dd(1, 0, 0)), 0.0, EPS);
    EXPECT_NEAR(front.distance(Vector3Dd(0, 1, 0)), 0.0, EPS);
    EXPECT_NEAR(viewport.getTopCamera()->getPosition().distance(Vector3Dd(0, 0, 5)), 0.0, EPS);
    EXPECT_NEAR(viewport.getBottomCamera()->getPosition().distance(Vector3Dd(0, 0, -5)), 0.0, EPS);
    EXPECT_NEAR(viewport.getLeftCamera()->getPosition().distance(Vector3Dd(-5, 0, 0)), 0.0, EPS);
    EXPECT_NEAR(viewport.getFrontCamera()->getPosition().distance(Vector3Dd(0, -5, 0)), 0.0, EPS);
}

TEST(ViewportTest, given_aRequestedSize_when_cycled_then_goesThroughTheStandardSizesAndBackToFull)
{
    // 1. Arrange
    Viewport viewport;
    const int sizes[][2] = {{320, 240}, {640, 480}, {800, 600}, {0, 0}};

    for ( int i = 0; i < 4; i++ ) {
        // Action
        viewport.cycleRequestedSize();

        // Assert
        EXPECT_EQ(viewport.getRequestedSizeXInPixels(), sizes[i][0]);
        EXPECT_EQ(viewport.getRequestedSizeYInPixels(), sizes[i][1]);
        EXPECT_EQ(viewport.useFullContainerArea(), i == 3);
    }

    // A size out of the cycle goes back to the full area
    viewport.setRequestedSizeXInPixels(100);
    viewport.setRequestedSizeYInPixels(50);
    viewport.cycleRequestedSize();
    EXPECT_EQ(viewport.getRequestedSizeXInPixels(), 0);
    EXPECT_EQ(viewport.getRequestedSizeYInPixels(), 0);
}

TEST(ViewportTest, given_noRequestedSize_when_updatingThePixelArea_then_fillsItsPercentAreaInsideTheBorder)
{
    // 1. Arrange
    Viewport viewport;

    viewport.setStartXPercent(0.5);
    viewport.setStartYPercent(0.25);
    viewport.setSizeXPercent(0.5);
    viewport.setSizeYPercent(0.75);
    viewport.setBorder(4);

    // Action
    viewport.updatePixelArea(1000, 400);

    // Assert
    // (border of 4 pixels plus one more at each side)
    EXPECT_NEAR(viewport.getStartXPercent(), 0.5, 0.0);
    EXPECT_NEAR(viewport.getStartYPercent(), 0.25, 0.0);
    EXPECT_NEAR(viewport.getSizeXPercent(), 0.5, 0.0);
    EXPECT_NEAR(viewport.getSizeYPercent(), 0.75, 0.0);
    EXPECT_EQ(viewport.getPixelStartX(), 505);
    EXPECT_EQ(viewport.getPixelStartY(), 105);
    EXPECT_EQ(viewport.getPixelSizeX(), 490);
    EXPECT_EQ(viewport.getPixelSizeY(), 290);
    EXPECT_NEAR(viewport.getFrontCamera()->getViewportXSize(), 490, 0.0);
    EXPECT_NEAR(viewport.getPerspectiveCamera()->getViewportYSize(), 290, 0.0);
}

TEST(ViewportTest, given_aSmallerRequestedSize_when_updatingThePixelArea_then_isCentered)
{
    // 1. Arrange
    Viewport viewport;

    viewport.setRequestedSizeXInPixels(320);
    viewport.setRequestedSizeYInPixels(240);

    // Action
    viewport.updatePixelArea(406, 406);

    // Assert
    // (area of 400 x 400 that starts at pixel 3)
    EXPECT_EQ(viewport.getPixelSizeX(), 320);
    EXPECT_EQ(viewport.getPixelSizeY(), 240);
    EXPECT_EQ(viewport.getPixelStartX(), 3 + 40);
    EXPECT_EQ(viewport.getPixelStartY(), 3 + 80);
}

TEST(ViewportTest, given_aLargerRequestedSize_when_updatingThePixelArea_then_isLimitedToTheArea)
{
    // 1. Arrange
    Viewport viewport;

    viewport.setRequestedSizeXInPixels(800);
    viewport.setRequestedSizeYInPixels(600);

    // Action
    viewport.updatePixelArea(406, 406);

    // Assert
    EXPECT_EQ(viewport.getPixelSizeX(), 400);
    EXPECT_EQ(viewport.getPixelSizeY(), 400);
    EXPECT_EQ(viewport.getPixelStartX(), 3);
    EXPECT_EQ(viewport.getPixelStartY(), 3);
}

TEST(ViewportTest, given_aTitleArea_when_askingForPixels_then_onlyTheOnesInsideAreOverIt)
{
    // 1. Arrange
    Viewport viewport;

    // Action
    viewport.setTitleArea(10, 20, 50, 12);

    // Assert
    EXPECT_EQ(viewport.getTitleAreaStartX(), 10);
    EXPECT_EQ(viewport.getTitleAreaStartY(), 20);
    EXPECT_EQ(viewport.getTitleAreaSizeX(), 50);
    EXPECT_EQ(viewport.getTitleAreaSizeY(), 12);
    EXPECT_TRUE(viewport.isOverTitle(10, 20));
    EXPECT_TRUE(viewport.isOverTitle(59, 31));
    EXPECT_FALSE(viewport.isOverTitle(9, 25));
    EXPECT_FALSE(viewport.isOverTitle(60, 25));
    EXPECT_FALSE(viewport.isOverTitle(30, 19));
    EXPECT_FALSE(viewport.isOverTitle(30, 32));
}

TEST(ViewportTest, given_aPercentArea_when_askingForPoints_then_containsItsBorders)
{
    // 1. Arrange
    Viewport viewport;

    // Action
    viewport.setPercentArea(0.25, 0.5, 0.5, 0.25);

    // Assert
    EXPECT_TRUE(viewport.contains(0.25, 0.5));
    EXPECT_TRUE(viewport.contains(0.75, 0.75));
    EXPECT_FALSE(viewport.contains(0.2, 0.6));
    EXPECT_FALSE(viewport.contains(0.8, 0.6));
    EXPECT_FALSE(viewport.contains(0.5, 0.4));
    EXPECT_FALSE(viewport.contains(0.5, 0.8));
}

TEST(ViewportTest, given_theDisplayOptions_when_toggled_then_alternateBetweenTheirTwoValues)
{
    // 1. Arrange
    Viewport viewport;

    // Action
    viewport.toggleGrid();
    viewport.toggleRenderMode();

    // Assert
    EXPECT_FALSE(viewport.isShowGrid());
    EXPECT_EQ(viewport.getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_RAYTRACING));
    EXPECT_STREQ(viewport.getRenderModeCommand().c_str(), "IDV_VIEWPORT_SET_RENDER_MODE_CPU");
    viewport.toggleGrid();
    viewport.toggleRenderMode();
    EXPECT_TRUE(viewport.isShowGrid());
    EXPECT_EQ(viewport.getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_Z_BUFFER));
    EXPECT_STREQ(viewport.getRenderModeCommand().c_str(), "IDV_VIEWPORT_SET_RENDER_MODE_GPU");
    viewport.setShowGrid(false);
    EXPECT_FALSE(viewport.isShowGrid());
}

TEST(ViewportTest, given_projectionLocationCommands_when_selected_then_theCameraAndTitleChange)
{
    // 1. Arrange
    Viewport viewport;
    const char* commands[] = {
        "IDV_VIEWPORT_SET_PROJECTION_LOCATION_TOP",
        "IDV_VIEWPORT_SET_PROJECTION_LOCATION_BOTTOM",
        "IDV_VIEWPORT_SET_PROJECTION_LOCATION_LEFT",
        "IDV_VIEWPORT_SET_PROJECTION_LOCATION_FRONT",
        "IDV_VIEWPORT_SET_PROJECTION_LOCATION_PERSPECTIVE"
    };
    const char* titles[] = {"Top", "Bottom", "Left", "Front", "Perspective"};

    for ( int i = 0; i < 5; i++ ) {
        // Action
        bool selected = viewport.selectProjectionLocation(commands[i]);

        // Assert
        EXPECT_TRUE(selected) << commands[i];
        EXPECT_STREQ(viewport.getTitle().c_str(), titles[i]) << commands[i];
        EXPECT_STREQ(viewport.getActiveCamera()->getName().c_str(), titles[i]) << commands[i];
        EXPECT_STREQ(viewport.getProjectionLocationCommand().c_str(), commands[i]) << commands[i];
    }
}

TEST(ViewportTest, given_renderModeCommands_when_selected_then_theModeChanges)
{
    // 1. Arrange
    Viewport viewport;

    // Action
    bool linesSelected = viewport.selectRenderMode(ViewportSetCommands::IDV_RENDER_MODE_CPU_HIDDEN_LINES);
    int linesMode = viewport.getRenderMode();
    bool surfacesSelected = viewport.selectRenderMode(ViewportSetCommands::IDV_RENDER_MODE_CPU_HIDDEN_SURFACES);
    int surfacesMode = viewport.getRenderMode();

    // Assert
    EXPECT_TRUE(linesSelected);
    EXPECT_EQ(linesMode, static_cast<int>(Viewport::RENDER_MODE_HIDDEN_LINES));
    EXPECT_TRUE(surfacesSelected);
    EXPECT_EQ(surfacesMode, static_cast<int>(Viewport::RENDER_MODE_HIDDEN_SURFACES));
}

TEST(ViewportTest, given_unknownCommands_when_selected_then_nothingChanges)
{
    // 1. Arrange
    Viewport viewport;

    viewport.setActiveCamera(viewport.getTopCamera());

    // Action
    bool location = viewport.selectProjectionLocation("IDV_VIEWPORT_SET_RENDER_MODE_CPU");
    bool mode = viewport.selectRenderMode("IDV_VIEWPORT_SET_PROJECTION_LOCATION_LEFT");
    viewport.setActiveCamera(nullptr);

    // Assert
    EXPECT_FALSE(location);
    EXPECT_FALSE(mode);
    EXPECT_EQ(viewport.getActiveCamera(), viewport.getTopCamera());
    EXPECT_STREQ(viewport.getTitle().c_str(), "Top");
    EXPECT_EQ(viewport.getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_Z_BUFFER));
}

TEST(ViewportTest, given_aSetOfFourViews_when_applyingTheDefaults_then_onlyThePerspectiveOneHasSurfaces)
{
    // 1. Arrange
    const char* titles[] = {"Left", "Perspective", "Top", "Front"};

    for ( int i = 0; i < 4; i++ ) {
        Viewport viewport;

        // Action
        viewport.applyDefaultConfiguration(4, i);

        // Assert
        EXPECT_STREQ(viewport.getTitle().c_str(), titles[i]);
        EXPECT_EQ(viewport.getRendererConfiguration()->isSurfacesSet(), i == 1) << titles[i];
        EXPECT_EQ(viewport.getRendererConfiguration()->isWiresSet(), i != 1) << titles[i];
    }
}

TEST(ViewportTest, given_aSetOfLessThanFourViews_when_applyingTheDefaults_then_theViewportIsKept)
{
    // 1. Arrange
    Viewport viewport;

    // Action
    viewport.applyDefaultConfiguration(3, 0);

    // Assert
    EXPECT_STREQ(viewport.getTitle().c_str(), "Perspective");
    EXPECT_TRUE(viewport.getRendererConfiguration()->isSurfacesSet());
}

TEST(ViewportTest, given_theGpuRaytracingCommand_when_selected_then_theModeAndItsCommandMatch)
{
    // Arrange
    Viewport viewport;

    // Action
    const bool selected = viewport.selectRenderMode(ViewportSetCommands::IDV_RENDER_MODE_GPU_RAYTRACING);

    // Assert
    EXPECT_TRUE(selected);
    EXPECT_EQ(viewport.getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_GPU_RAYTRACING));
    EXPECT_STREQ(viewport.getRenderModeCommand().c_str(), ViewportSetCommands::IDV_RENDER_MODE_GPU_RAYTRACING);
}

TEST(ViewportTest, given_theSdfCommand_when_selected_then_theModeAndItsCommandMatch)
{
    // Arrange
    Viewport viewport;

    // Action
    const bool selected = viewport.selectRenderMode(ViewportSetCommands::IDV_RENDER_MODE_CPU_SDF);

    // Assert
    EXPECT_TRUE(selected);
    EXPECT_EQ(viewport.getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_CPU_SDF));
    EXPECT_STREQ(viewport.getRenderModeCommand().c_str(), ViewportSetCommands::IDV_RENDER_MODE_CPU_SDF);
    EXPECT_TRUE(Viewport::isImageRenderMode(viewport.getRenderMode()));
    EXPECT_FALSE(Viewport::isImageRenderMode(Viewport::RENDER_MODE_HIDDEN_LINES));
}

TEST(ViewportTest, given_theGpuSdfCommand_when_selected_then_theModeAndItsCommandMatch)
{
    // Arrange
    Viewport viewport;

    // Action
    const bool selected = viewport.selectRenderMode(ViewportSetCommands::IDV_RENDER_MODE_GPU_SDF);

    // Assert
    EXPECT_TRUE(selected);
    EXPECT_EQ(viewport.getRenderMode(), static_cast<int>(Viewport::RENDER_MODE_GPU_SDF));
    EXPECT_STREQ(viewport.getRenderModeCommand().c_str(), ViewportSetCommands::IDV_RENDER_MODE_GPU_SDF);
    EXPECT_TRUE(Viewport::isImageRenderMode(viewport.getRenderMode()));
}
