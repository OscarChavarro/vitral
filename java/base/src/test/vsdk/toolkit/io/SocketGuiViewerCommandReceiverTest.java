package vsdk.toolkit.io;

import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.controllers.GuiViewerCommandQueue;
import vsdk.toolkit.gui.controllers.GuiViewerController;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Exercises the thread that reads the commands of a viewer, from a stream and
from a socket of the loopback interface.
*/
class SocketGuiViewerCommandReceiverTest
{
    private static final long TIMEOUT_MILLISECONDS = 10000;

    private static final byte[] COMMANDS = (
        "{\"command\":\"selectElement\",\"elementName\":\"md2.triangles.triangle[66]\",\"type\":\"int[][]\"}\n" +
        "   \n" +
        "this is not a command\n" +
        "{\"command\":\"unselectAllElements\"}\n").getBytes(StandardCharsets.UTF_8);

    /** The calls that a viewer receives from the commands of the queue. */
    private static List<String> callsOf(GuiViewerCommandQueue queue)
    {
        List<String> calls = new ArrayList<>();

        queue.applyPending(new GuiViewerController() {
            @Override
            public void selectElement(String elementName, String type)
            {
                calls.add("select " + elementName + " " + type);
            }

            @Override
            public void unselectAllElements()
            {
                calls.add("unselect");
            }
        });
        return calls;
    }

    /** A stream that can not be read. */
    private static final class FailingInputStream extends InputStream
    {
        @Override
        public int read() throws IOException
        {
            throw new IOException("broken stream");
        }
    }

    @Test
    void given_aStreamOfLines_when_received_then_theValidCommandsAreQueuedInOrder() throws Exception
    {
        // 1. Arrange
        GuiViewerCommandQueue queue = new GuiViewerCommandQueue();
        SocketGuiViewerCommandReceiver receiver =
            new SocketGuiViewerCommandReceiver(queue, new ByteArrayInputStream(COMMANDS));
        boolean runningBefore = receiver.isRunning();

        // Action
        receiver.start();
        boolean ended = receiver.awaitEnd(TIMEOUT_MILLISECONDS);
        receiver.close();
        receiver.close();

        // Assert
        assertThat(runningBefore).isFalse();
        assertThat(ended).isTrue();
        assertThat(receiver.isRunning()).isFalse();
        assertThat(receiver.getReceivedCount()).isEqualTo(2);
        assertThat(callsOf(queue)).containsExactly("select md2.triangles.triangle[66] int[][]", "unselect");
    }

    @Test
    void given_aSocket_when_commandsAreSent_then_theyAreQueuedAndCloseStopsTheThread() throws Exception
    {
        // 1. Arrange
        GuiViewerCommandQueue queue = new GuiViewerCommandQueue();

        try ( ServerSocket server = new ServerSocket(0, 1, InetAddress.getLoopbackAddress());
              Socket client = new Socket(InetAddress.getLoopbackAddress(), server.getLocalPort());
              SocketGuiViewerCommandReceiver receiver =
                  new SocketGuiViewerCommandReceiver(queue, server.accept()) ) {
            // Action
            receiver.start();
            client.getOutputStream().write(COMMANDS);
            client.getOutputStream().flush();
            for ( int i = 0; i < 1000 && receiver.getReceivedCount() < 2; i++ ) {
                receiver.awaitEnd(10);
            }
            // The client is still connected: the thread waits for more
            boolean endedWhileOpen = receiver.awaitEnd(1);
            receiver.close();

            // Assert
            assertThat(endedWhileOpen).isFalse();
            assertThat(receiver.isRunning()).isFalse();
            assertThat(receiver.getReceivedCount()).isEqualTo(2);
            assertThat(callsOf(queue)).containsExactly("select md2.triangles.triangle[66] int[][]", "unselect");
        }
    }

    @Test
    void given_aStreamThatFails_when_closed_then_theFailureIsReported() throws Exception
    {
        // 1. Arrange
        GuiViewerCommandQueue queue = new GuiViewerCommandQueue();
        SocketGuiViewerCommandReceiver receiver =
            new SocketGuiViewerCommandReceiver(queue, new FailingInputStream());

        // Action
        receiver.start();
        boolean ended = receiver.awaitEnd(TIMEOUT_MILLISECONDS);

        // Assert
        assertThat(ended).isTrue();
        assertThatThrownBy(receiver::close).isInstanceOf(IOException.class).hasMessage("broken stream");
        assertThat(receiver.getReceivedCount()).isZero();
        assertThat(queue.isEmpty()).isTrue();
    }
}
