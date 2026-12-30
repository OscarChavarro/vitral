package vsdk.toolkit.gui.viewport;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.RendererConfiguration;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Exercises the state of a single `Viewport`: its cameras, its area as a
percentage and in pixels, its title area and its display commands.
*/
class ViewportTest
{
    private static final double EPS = 1.0e-9;

    @Test
    void given_aNewViewport_when_reading_then_showsAPerspectivePhongViewWithGrid()
    {
        // Action
        Viewport viewport = new Viewport();

        // Assert
        assertThat(viewport.getActiveCamera()).isEqualTo(viewport.getPerspectiveCamera());
        assertThat(viewport.getTitle()).isEqualTo("Perspective");
        assertThat(viewport.getRenderMode()).isEqualTo(Viewport.RENDER_MODE_Z_BUFFER);
        assertThat(viewport.isShowGrid()).isTrue();
        assertThat(viewport.isActive()).isTrue();
        assertThat(viewport.useFullContainerArea()).isTrue();
        assertThat(viewport.getBorder()).isEqualTo(2);
        assertThat(viewport.getRendererConfiguration().getShadingType()).isEqualTo(RendererConfiguration.SHADING_TYPE_PHONG);
    }

    @Test
    void given_theOrthogonalCameras_when_reading_then_eachOneLooksAtTheOriginAlongItsAxis()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        // Action
        Vector3Dd top = viewport.getTopCamera().getFront();
        Vector3Dd bottom = viewport.getBottomCamera().getFront();
        Vector3Dd left = viewport.getLeftCamera().getFront();
        Vector3Dd front = viewport.getFrontCamera().getFront();

        // Assert
        // (each camera is at a distance of 5, looking to the origin)
        assertThat(top.distance(new Vector3Dd(0, 0, -1))).isCloseTo(0.0, offset(EPS));
        assertThat(bottom.distance(new Vector3Dd(0, 0, 1))).isCloseTo(0.0, offset(EPS));
        assertThat(left.distance(new Vector3Dd(1, 0, 0))).isCloseTo(0.0, offset(EPS));
        assertThat(front.distance(new Vector3Dd(0, 1, 0))).isCloseTo(0.0, offset(EPS));
        assertThat(viewport.getTopCamera().getPosition().distance(new Vector3Dd(0, 0, 5))).isCloseTo(0.0, offset(EPS));
        assertThat(viewport.getBottomCamera().getPosition().distance(new Vector3Dd(0, 0, -5))).isCloseTo(0.0, offset(EPS));
        assertThat(viewport.getLeftCamera().getPosition().distance(new Vector3Dd(-5, 0, 0))).isCloseTo(0.0, offset(EPS));
        assertThat(viewport.getFrontCamera().getPosition().distance(new Vector3Dd(0, -5, 0))).isCloseTo(0.0, offset(EPS));
    }

    @Test
    void given_aRequestedSize_when_cycled_then_goesThroughTheStandardSizesAndBackToFull()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();
        int[][] sizes = {{320, 240}, {640, 480}, {800, 600}, {0, 0}};

        for ( int i = 0; i < 4; i++ ) {
            // Action
            viewport.cycleRequestedSize();

            // Assert
            assertThat(viewport.getRequestedSizeXInPixels()).isEqualTo(sizes[i][0]);
            assertThat(viewport.getRequestedSizeYInPixels()).isEqualTo(sizes[i][1]);
            assertThat(viewport.useFullContainerArea()).isEqualTo(i == 3);
        }

        // A size out of the cycle goes back to the full area
        viewport.setRequestedSizeXInPixels(100);
        viewport.setRequestedSizeYInPixels(50);
        viewport.cycleRequestedSize();
        assertThat(viewport.getRequestedSizeXInPixels()).isEqualTo(0);
        assertThat(viewport.getRequestedSizeYInPixels()).isEqualTo(0);
    }

    @Test
    void given_noRequestedSize_when_updatingThePixelArea_then_fillsItsPercentAreaInsideTheBorder()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        viewport.setStartXPercent(0.5);
        viewport.setStartYPercent(0.25);
        viewport.setSizeXPercent(0.5);
        viewport.setSizeYPercent(0.75);
        viewport.setBorder(4);

        // Action
        viewport.updatePixelArea(1000, 400);

        // Assert
        // (border of 4 pixels plus one more at each side)
        assertThat(viewport.getStartXPercent()).isCloseTo(0.5, offset(0.0));
        assertThat(viewport.getStartYPercent()).isCloseTo(0.25, offset(0.0));
        assertThat(viewport.getSizeXPercent()).isCloseTo(0.5, offset(0.0));
        assertThat(viewport.getSizeYPercent()).isCloseTo(0.75, offset(0.0));
        assertThat(viewport.getPixelStartX()).isEqualTo(505);
        assertThat(viewport.getPixelStartY()).isEqualTo(105);
        assertThat(viewport.getPixelSizeX()).isEqualTo(490);
        assertThat(viewport.getPixelSizeY()).isEqualTo(290);
        assertThat(viewport.getFrontCamera().getViewportXSize()).isCloseTo(490, offset(0.0));
        assertThat(viewport.getPerspectiveCamera().getViewportYSize()).isCloseTo(290, offset(0.0));
    }

    @Test
    void given_aSmallerRequestedSize_when_updatingThePixelArea_then_isCentered()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        viewport.setRequestedSizeXInPixels(320);
        viewport.setRequestedSizeYInPixels(240);

        // Action
        viewport.updatePixelArea(406, 406);

        // Assert
        // (area of 400 x 400 that starts at pixel 3)
        assertThat(viewport.getPixelSizeX()).isEqualTo(320);
        assertThat(viewport.getPixelSizeY()).isEqualTo(240);
        assertThat(viewport.getPixelStartX()).isEqualTo(3 + 40);
        assertThat(viewport.getPixelStartY()).isEqualTo(3 + 80);
    }

    @Test
    void given_aLargerRequestedSize_when_updatingThePixelArea_then_isLimitedToTheArea()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        viewport.setRequestedSizeXInPixels(800);
        viewport.setRequestedSizeYInPixels(600);

        // Action
        viewport.updatePixelArea(406, 406);

        // Assert
        assertThat(viewport.getPixelSizeX()).isEqualTo(400);
        assertThat(viewport.getPixelSizeY()).isEqualTo(400);
        assertThat(viewport.getPixelStartX()).isEqualTo(3);
        assertThat(viewport.getPixelStartY()).isEqualTo(3);
    }

    @Test
    void given_aTitleArea_when_askingForPixels_then_onlyTheOnesInsideAreOverIt()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        // Action
        viewport.setTitleArea(10, 20, 50, 12);

        // Assert
        assertThat(viewport.getTitleAreaStartX()).isEqualTo(10);
        assertThat(viewport.getTitleAreaStartY()).isEqualTo(20);
        assertThat(viewport.getTitleAreaSizeX()).isEqualTo(50);
        assertThat(viewport.getTitleAreaSizeY()).isEqualTo(12);
        assertThat(viewport.isOverTitle(10, 20)).isTrue();
        assertThat(viewport.isOverTitle(59, 31)).isTrue();
        assertThat(viewport.isOverTitle(9, 25)).isFalse();
        assertThat(viewport.isOverTitle(60, 25)).isFalse();
        assertThat(viewport.isOverTitle(30, 19)).isFalse();
        assertThat(viewport.isOverTitle(30, 32)).isFalse();
    }

    @Test
    void given_aPercentArea_when_askingForPoints_then_containsItsBorders()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        // Action
        viewport.setPercentArea(0.25, 0.5, 0.5, 0.25);

        // Assert
        assertThat(viewport.contains(0.25, 0.5)).isTrue();
        assertThat(viewport.contains(0.75, 0.75)).isTrue();
        assertThat(viewport.contains(0.2, 0.6)).isFalse();
        assertThat(viewport.contains(0.8, 0.6)).isFalse();
        assertThat(viewport.contains(0.5, 0.4)).isFalse();
        assertThat(viewport.contains(0.5, 0.8)).isFalse();
    }

    @Test
    void given_theDisplayOptions_when_toggled_then_alternateBetweenTheirTwoValues()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        // Action
        viewport.toggleGrid();
        viewport.toggleRenderMode();

        // Assert
        assertThat(viewport.isShowGrid()).isFalse();
        assertThat(viewport.getRenderMode()).isEqualTo(Viewport.RENDER_MODE_RAYTRACING);
        assertThat(viewport.getRenderModeCommand()).isEqualTo("IDV_VIEWPORT_SET_RENDER_MODE_CPU");
        viewport.toggleGrid();
        viewport.toggleRenderMode();
        assertThat(viewport.isShowGrid()).isTrue();
        assertThat(viewport.getRenderMode()).isEqualTo(Viewport.RENDER_MODE_Z_BUFFER);
        assertThat(viewport.getRenderModeCommand()).isEqualTo("IDV_VIEWPORT_SET_RENDER_MODE_GPU");
        viewport.setShowGrid(false);
        assertThat(viewport.isShowGrid()).isFalse();
    }

    @Test
    void given_projectionLocationCommands_when_selected_then_theCameraAndTitleChange()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();
        String[] commands = {
            "IDV_VIEWPORT_SET_PROJECTION_LOCATION_TOP",
            "IDV_VIEWPORT_SET_PROJECTION_LOCATION_BOTTOM",
            "IDV_VIEWPORT_SET_PROJECTION_LOCATION_LEFT",
            "IDV_VIEWPORT_SET_PROJECTION_LOCATION_FRONT",
            "IDV_VIEWPORT_SET_PROJECTION_LOCATION_PERSPECTIVE"
        };
        String[] titles = {"Top", "Bottom", "Left", "Front", "Perspective"};

        for ( int i = 0; i < 5; i++ ) {
            // Action
            boolean selected = viewport.selectProjectionLocation(commands[i]);

            // Assert
            assertThat(selected).as("" + commands[i]).isTrue();
            assertThat(viewport.getTitle()).as("" + commands[i]).isEqualTo(titles[i]);
            assertThat(viewport.getActiveCamera().getName()).as("" + commands[i]).isEqualTo(titles[i]);
            assertThat(viewport.getProjectionLocationCommand()).as("" + commands[i]).isEqualTo(commands[i]);
        }
    }

    @Test
    void given_renderModeCommands_when_selected_then_theModeChanges()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        // Action
        boolean linesSelected = viewport.selectRenderMode(ViewportSetCommands.IDV_RENDER_MODE_CPU_HIDDEN_LINES);
        int linesMode = viewport.getRenderMode();
        boolean surfacesSelected = viewport.selectRenderMode(ViewportSetCommands.IDV_RENDER_MODE_CPU_HIDDEN_SURFACES);
        int surfacesMode = viewport.getRenderMode();

        // Assert
        assertThat(linesSelected).isTrue();
        assertThat(linesMode).isEqualTo(Viewport.RENDER_MODE_HIDDEN_LINES);
        assertThat(surfacesSelected).isTrue();
        assertThat(surfacesMode).isEqualTo(Viewport.RENDER_MODE_HIDDEN_SURFACES);
    }

    @Test
    void given_unknownCommands_when_selected_then_nothingChanges()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        viewport.setActiveCamera(viewport.getTopCamera());

        // Action
        boolean location = viewport.selectProjectionLocation("IDV_VIEWPORT_SET_RENDER_MODE_CPU");
        boolean mode = viewport.selectRenderMode("IDV_VIEWPORT_SET_PROJECTION_LOCATION_LEFT");

        // Assert
        assertThat(location).isFalse();
        assertThat(mode).isFalse();
        assertThat(viewport.getActiveCamera()).isEqualTo(viewport.getTopCamera());
        assertThat(viewport.getTitle()).isEqualTo("Top");
        assertThat(viewport.getRenderMode()).isEqualTo(Viewport.RENDER_MODE_Z_BUFFER);
    }

    @Test
    void given_aSetOfFourViews_when_applyingTheDefaults_then_onlyThePerspectiveOneHasSurfaces()
    {
        // 1. Arrange
        String[] titles = {"Left", "Perspective", "Top", "Front"};

        for ( int i = 0; i < 4; i++ ) {
            Viewport viewport = new Viewport();

            // Action
            viewport.applyDefaultConfiguration(4, i);

            // Assert
            assertThat(viewport.getTitle()).isEqualTo(titles[i]);
            assertThat(viewport.getRendererConfiguration().isSurfacesSet()).as("" + titles[i]).isEqualTo(i == 1);
            assertThat(viewport.getRendererConfiguration().isWiresSet()).as("" + titles[i]).isEqualTo(i != 1);
        }
    }

    @Test
    void given_aSetOfLessThanFourViews_when_applyingTheDefaults_then_theViewportIsKept()
    {
        // 1. Arrange
        Viewport viewport = new Viewport();

        // Action
        viewport.applyDefaultConfiguration(3, 0);

        // Assert
        assertThat(viewport.getTitle()).isEqualTo("Perspective");
        assertThat(viewport.getRendererConfiguration().isSurfacesSet()).isTrue();
    }
}
