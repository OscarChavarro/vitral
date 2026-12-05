package vsdk.toolkit.gui.dialog.runtime;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.widget.WidgetDialog;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
A session runs one action at a time: the completion of an action that is not
the last one begun, or of one begun before the session was closed, is
ignored.
*/
class DialogSessionTest
{
    @Test
    void given_session_when_beginningAndCompletingActions_then_ignoresStaleAndClosedOnes()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();
        DialogSession session = new DialogSession(dialog);

        // Action
        long first = session.beginAction();
        long begun1 = session.beginAction();
        boolean busy = session.isBusy();
        boolean completed1 = session.completeAction(first);
        boolean completed2 = session.completeAction(first);
        long second = session.beginAction();
        session.close();
        boolean completed3 = session.completeAction(second);
        long begun2 = session.beginAction();
        session.setDraft("serviceUrl", "ws://host");

        // Assert
        assertThat(session.getDefinition()).isSameAs(dialog);
        assertThat(first).isPositive();
        assertThat(begun1).isEqualTo(-1);
        assertThat(busy).isTrue();
        assertThat(completed1).isTrue();
        assertThat(completed2).isFalse();
        assertThat(second).isGreaterThan(first);
        assertThat(completed3).isFalse();
        assertThat(begun2).isEqualTo(-1);
        assertThat(session.isOpen()).isFalse();
        assertThat(session.isBusy()).isFalse();
        assertThat(session.getDraft("serviceUrl")).isEqualTo("ws://host");
        assertThat(session.getDraft("missing")).isNull();
    }

    @Test
    void given_noDefinition_when_creatingASession_then_rejectsIt()
    {
        // 1. Arrange / Action / Assert
        assertThatThrownBy(() -> new DialogSession(null))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessageContaining("dialog definition");
    }
}
