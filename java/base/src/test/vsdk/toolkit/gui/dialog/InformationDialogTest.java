package vsdk.toolkit.gui.dialog;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
An information dialog pops up and down with an animation parameter from 0
(closed) to 1 (fully displayed).
*/
class InformationDialogTest
{
    @Test
    void given_newDialog_when_readingIt_then_isOpeningAnEmptyDialog()
    {
        // 1. Arrange
        InformationDialog dialog = new InformationDialog();

        // Action / Assert
        assertThat(dialog.getTitle()).isEqualTo("Empty dialog");
        assertThat(dialog.getContents()).isEqualTo("Empty contents");
        assertThat(dialog.getAnimationParameter()).isEqualTo(0.0);
        assertThat(dialog.getAnimationDelta()).isEqualTo(0.1);
        assertThat(dialog.getDialogState()).isEqualTo(InformationDialog.OPENING);
        assertThat(dialog.getDialogIcons()).isEmpty();
    }

    @Test
    void given_animationParameters_when_settingThem_then_areClampedAndEndTheAnimation()
    {
        // 1. Arrange
        InformationDialog dialog = new InformationDialog();
        dialog.setTitle("Help");
        dialog.setContents("Press F1");
        dialog.setAnimationDelta(0.25);

        // Action / Assert
        // Inside the range, the state does not change
        dialog.setAnimationParameter(0.5);
        assertThat(dialog.getAnimationParameter()).isEqualTo(0.5);
        assertThat(dialog.getDialogState()).isEqualTo(InformationDialog.OPENING);
        // Above the range the dialog is fully displayed
        dialog.setAnimationParameter(1.25);
        assertThat(dialog.getAnimationParameter()).isEqualTo(1.0);
        assertThat(dialog.getDialogState()).isEqualTo(InformationDialog.NORMAL);
        // Below it, closed
        dialog.setDialogState(InformationDialog.CLOSING);
        dialog.setAnimationParameter(-0.25);
        assertThat(dialog.getAnimationParameter()).isEqualTo(0.0);
        assertThat(dialog.getDialogState()).isEqualTo(InformationDialog.CLOSED);
        assertThat(dialog.getTitle()).isEqualTo("Help");
        assertThat(dialog.getContents()).isEqualTo("Press F1");
        assertThat(dialog.getAnimationDelta()).isEqualTo(0.25);
    }
}
