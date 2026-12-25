package vsdk.toolkit.gui.viewport;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.KeyEvent;
import vsdk.toolkit.gui.MouseEvent;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the keyboard and mouse interaction over a `ViewportSet`: selection,
arrangement, display commands and the request of the projection location menu.
*/
class ViewportSetInteractionTechniquesTest
{
    /// Keeps the last menu requested, and how many were
    private static class RecordingListener implements ViewportSetInteractionListener
    {
        private int count;
        private Viewport viewport;
        private int x;
        private int y;

        @Override
        public void projectionLocationMenuRequested(Viewport viewport, int x, int y)
        {
            count++;
            this.viewport = viewport;
            this.x = x;
            this.y = y;
        }
    }

    private static KeyEvent typed(char character)
    {
        KeyEvent event = new KeyEvent();

        event.setUnicodeId(character);
        return event;
    }

    private static KeyEvent pressed(int keycode)
    {
        KeyEvent event = new KeyEvent();

        event.setKeycode(keycode);
        return event;
    }

    private static MouseEvent mouse(int x, int y)
    {
        MouseEvent event = new MouseEvent();

        event.setX(x);
        event.setY(y);
        event.setButton(MouseEvent.BUTTON1);
        return event;
    }

    /// Two columns, of 200 x 200 pixels each, with their titles at (10, 20)
    private static void prepareTwoColumns(ViewportSet set)
    {
        set.addViewport(new Viewport());
        set.addViewport(new Viewport());
        set.resize(400, 200);
        set.getViewport(0).setTitleArea(10, 20, 50, 12);
        set.getViewport(1).setTitleArea(10, 20, 50, 12);
    }

    @Test
    void given_cameraKeys_when_typed_then_theSelectedViewportChangesItsCamera()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);
        char[] keys = {'t', 'l', 'f', 'b', 'p'};
        String[] titles = {"Top", "Left", "Front", "Bottom", "Perspective"};

        set.setSelectedViewportIndex(1);
        for ( int i = 0; i < 5; i++ ) {
            // Action
            boolean processed = techniques.processKeyPressedEvent(typed(keys[i]));

            // Assert
            assertThat(processed).as("" + titles[i]).isTrue();
            assertThat(set.getViewport(1).getTitle()).isEqualTo(titles[i]);
            assertThat(set.getViewport(0).getTitle()).isEqualTo("Perspective");
        }
        assertThat(techniques.getViewportSet()).isEqualTo(set);
    }

    @Test
    void given_displayKeys_when_pressed_then_gridModeAndSizeChange()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);
        Viewport viewport = set.getSelectedViewport();

        // Action
        boolean gridProcessed = techniques.processKeyPressedEvent(typed('g'));
        boolean modeProcessed = techniques.processKeyPressedEvent(pressed(KeyEvent.KEY_9));
        boolean sizeProcessed = techniques.processKeyPressedEvent(typed('0'));
        int firstSize = viewport.getRequestedSizeXInPixels();
        boolean numericPadProcessed = techniques.processKeyPressedEvent(pressed(KeyEvent.KEY_NUM0));
        int secondSize = viewport.getRequestedSizeXInPixels();

        // Assert
        assertThat(gridProcessed).isTrue();
        assertThat(viewport.isShowGrid()).isFalse();
        assertThat(modeProcessed).isTrue();
        assertThat(viewport.getRenderMode()).isEqualTo(Viewport.RENDER_MODE_RAYTRACING);
        assertThat(sizeProcessed).isTrue();
        assertThat(firstSize).isEqualTo(320);
        assertThat(numericPadProcessed).isTrue();
        assertThat(secondSize).isEqualTo(640);
        assertThat(techniques.processKeyPressedEvent(typed('.'))).isTrue();
        assertThat(viewport.getRenderMode()).isEqualTo(Viewport.RENDER_MODE_Z_BUFFER);
    }

    @Test
    void given_arrangementKeys_when_typed_then_selectionAndLayoutChange()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);
        KeyEvent altW = typed('w');

        altW.setModifierMask(KeyEvent.MASK_ALT);

        // Action
        boolean nextProcessed = techniques.processKeyPressedEvent(typed(';'));
        boolean layoutProcessed = techniques.processKeyPressedEvent(typed(','));
        boolean plainWProcessed = techniques.processKeyPressedEvent(typed('w'));
        boolean fullAfterPlainW = set.isFullViewport();
        boolean altWProcessed = techniques.processKeyPressedEvent(altW);

        // Assert
        assertThat(nextProcessed).isTrue();
        assertThat(set.getSelectedViewportIndex()).isEqualTo(1);
        assertThat(layoutProcessed).isTrue();
        assertThat(set.getLayoutStyle()).isEqualTo(1);
        assertThat(plainWProcessed).isFalse();
        assertThat(fullAfterPlainW).isFalse();
        assertThat(altWProcessed).isTrue();
        assertThat(set.isFullViewport()).isTrue();
        assertThat(set.countActiveViewports()).isEqualTo(1);
    }

    @Test
    void given_otherKeysOrAnEmptySet_when_typed_then_theyAreNotProcessed()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        ViewportSet emptySet = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);
        ViewportSetInteractionTechniques emptyTechniques = new ViewportSetInteractionTechniques(emptySet);

        // Action / Assert
        assertThat(techniques.processKeyPressedEvent(typed('q'))).isFalse();
        assertThat(emptyTechniques.processKeyPressedEvent(typed('g'))).isFalse();
        assertThat(emptyTechniques.processCommand(ViewportSetCommands.IDV_PROJECTION_LOCATION_TOP)).isFalse();
    }

    @Test
    void given_commands_when_processed_then_theyApplyToTheirViewport()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);

        // Action
        boolean location = techniques.processCommand(ViewportSetCommands.IDV_PROJECTION_LOCATION_TOP);
        boolean mode = techniques.processCommand(ViewportSetCommands.IDV_RENDER_MODE_CPU, set.getViewport(1));
        boolean unknown = techniques.processCommand("IDC_FILE_OPEN");

        // Assert
        assertThat(location).isTrue();
        assertThat(set.getViewport(0).getTitle()).isEqualTo("Top");
        assertThat(set.getViewport(1).getTitle()).isEqualTo("Perspective");
        assertThat(mode).isTrue();
        assertThat(set.getViewport(0).getRenderMode()).isEqualTo(Viewport.RENDER_MODE_Z_BUFFER);
        assertThat(set.getViewport(1).getRenderMode()).isEqualTo(Viewport.RENDER_MODE_RAYTRACING);
        assertThat(unknown).isFalse();
    }

    @Test
    void given_aPressOverAViewport_when_processed_then_itIsSelected()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);

        // Action
        boolean pressedRight = techniques.processMousePressedEvent(mouse(300, 150));
        int afterPress = set.getSelectedViewportIndex();
        boolean clickedLeft = techniques.processMouseClickedEvent(mouse(100, 150));
        int afterClick = set.getSelectedViewportIndex();
        boolean draggedRight = techniques.processMouseDraggedEvent(mouse(300, 150));
        int afterDrag = set.getSelectedViewportIndex();
        boolean outside = techniques.processMousePressedEvent(mouse(500, 150));

        // Assert
        assertThat(pressedRight).isTrue();
        assertThat(afterPress).isEqualTo(1);
        assertThat(clickedLeft).isTrue();
        assertThat(afterClick).isEqualTo(0);
        assertThat(draggedRight).isTrue();
        assertThat(afterDrag).isEqualTo(1);
        assertThat(outside).isFalse();
        assertThat(set.getSelectedViewportIndex()).isEqualTo(1);
    }

    @Test
    void given_theTitleOfTheSelectedViewport_when_clicked_then_theMenuIsRequestedBelowIt()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);
        RecordingListener listener = new RecordingListener();

        techniques.setListener(listener);
        set.setSelectedViewportIndex(1);

        // Action
        // (the second viewport starts at the pixel (203, 3) of the set)
        boolean overTitle = techniques.isPointerOverTitle(mouse(203 + 15, 3 + 25));
        techniques.processMousePressedEvent(mouse(203 + 15, 3 + 25));
        int countAfterPress = listener.count;
        boolean released = techniques.processMouseReleasedEvent(mouse(203 + 16, 3 + 25));

        // Assert
        assertThat(overTitle).isTrue();
        assertThat(countAfterPress).isEqualTo(0);
        assertThat(released).isTrue();
        assertThat(listener.count).isEqualTo(1);
        assertThat(listener.viewport).isEqualTo(set.getViewport(1));
        assertThat(listener.x).isEqualTo(203 + 10);
        assertThat(listener.y).isEqualTo(3 + 20 + 12);
        // The request is made once
        techniques.processMouseReleasedEvent(mouse(203 + 16, 3 + 25));
        assertThat(listener.count).isEqualTo(1);
    }

    @Test
    void given_otherClicks_when_processed_then_noMenuIsRequested()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);
        RecordingListener listener = new RecordingListener();
        MouseEvent rightButton = mouse(18, 28);

        techniques.setListener(listener);
        rightButton.setButton(MouseEvent.BUTTON3);

        // Action
        // The title of a viewport that was not selected
        techniques.processMousePressedEvent(mouse(218, 28));
        techniques.processMouseReleasedEvent(mouse(218, 28));
        set.setSelectedViewportIndex(0);
        // Another button
        techniques.processMousePressedEvent(rightButton);
        techniques.processMouseReleasedEvent(rightButton);
        // Released out of the title
        techniques.processMousePressedEvent(mouse(18, 28));
        techniques.processMouseReleasedEvent(mouse(18, 100));
        // Released out of the set
        techniques.processMousePressedEvent(mouse(18, 28));
        boolean releasedOutside = techniques.processMouseReleasedEvent(mouse(900, 28));

        // Assert
        assertThat(listener.count).isEqualTo(0);
        assertThat(releasedOutside).isFalse();
        assertThat(techniques.isPointerOverTitle(mouse(18, 100))).isFalse();
        assertThat(techniques.isPointerOverTitle(mouse(900, 28))).isFalse();
    }

    @Test
    void given_anEventOfTheSet_when_translatedToAViewport_then_onlyItsCoordinatesChange()
    {
        // 1. Arrange
        ViewportSet set = new ViewportSet();
        prepareTwoColumns(set);
        ViewportSetInteractionTechniques techniques = new ViewportSetInteractionTechniques(set);
        MouseEvent event = mouse(250, 60);

        event.setModifiers(MouseEvent.BUTTON1_DOWN_MASK);
        event.setClicks(-2);

        // Action
        MouseEvent translated = techniques.toViewportEvent(event, set.getViewport(1));

        // Assert
        assertThat(techniques.findViewportAt(event)).isEqualTo(set.getViewport(1));
        assertThat(translated.getX()).isEqualTo(250 - 203);
        assertThat(translated.getY()).isEqualTo(60 - 3);
        assertThat(translated.getButton()).isEqualTo(MouseEvent.BUTTON1);
        assertThat(translated.getModifiers()).isEqualTo(MouseEvent.BUTTON1_DOWN_MASK);
        assertThat(translated.getClicks()).isEqualTo(-2);
    }
}
