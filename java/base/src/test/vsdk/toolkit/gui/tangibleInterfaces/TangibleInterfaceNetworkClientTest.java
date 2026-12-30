package vsdk.toolkit.gui.tangibleInterfaces;

import java.io.BufferedReader;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.InetAddress;
import java.net.ServerSocket;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Base64;
import java.util.List;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.LinkedBlockingQueue;
import java.util.concurrent.TimeUnit;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;

/**
The client against a websocket server of the test, on the loopback
interface, that sends the frames given and then reads the first frame of the
client: the server tells the opcode of that frame (8 for a close one), or -1
when the client ends the connection without sending one.
*/
class TangibleInterfaceNetworkClientTest
{
    private static final long TIMEOUT_SECONDS = 10;

    private static final class WebSocketServer implements AutoCloseable
    {
        private final ServerSocket server;
        private final CompletableFuture<Integer> clientOpcode = new CompletableFuture<>();

        WebSocketServer(List<byte[]> frames) throws Exception
        {
            server = new ServerSocket(0, 1, InetAddress.getLoopbackAddress());
            Thread thread = new Thread(() -> serve(frames), "WebSocketServer");
            thread.setDaemon(true);
            thread.start();
        }

        String url()
        {
            return "ws://127.0.0.1:" + server.getLocalPort() + "/v1/values";
        }

        int clientOpcode() throws Exception
        {
            return clientOpcode.get(TIMEOUT_SECONDS, TimeUnit.SECONDS);
        }

        private void serve(List<byte[]> frames)
        {
            try ( Socket socket = server.accept() ) {
                InputStream input = socket.getInputStream();
                OutputStream output = socket.getOutputStream();
                String key = null;
                BufferedReader request = new BufferedReader(
                    new InputStreamReader(input, StandardCharsets.ISO_8859_1));
                String line;
                while ( (line = request.readLine()) != null && !line.isEmpty() ) {
                    if ( line.toLowerCase().startsWith("sec-websocket-key:") ) {
                        key = line.substring(line.indexOf(':') + 1).trim();
                    }
                }
                byte[] digest = MessageDigest.getInstance("SHA-1").digest(
                    (key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11")
                    .getBytes(StandardCharsets.ISO_8859_1));
                output.write(("HTTP/1.1 101 Switching Protocols\r\n" +
                    "Upgrade: websocket\r\nConnection: Upgrade\r\n" +
                    "Sec-WebSocket-Accept: " + Base64.getEncoder().encodeToString(digest) +
                    "\r\n\r\n").getBytes(StandardCharsets.ISO_8859_1));
                for ( byte[] frame : frames ) {
                    output.write(frame);
                }
                output.flush();
                int first = input.read();
                clientOpcode.complete(first < 0 ? -1 : first & 0x0F);
            }
            catch ( Exception e ) {
                clientOpcode.completeExceptionally(e);
            }
        }

        @Override
        public void close() throws Exception
        {
            server.close();
        }
    }

    /// A frame of the server (not masked) of less than 126 bytes
    private static byte[] frame(boolean last, int opcode, String text)
    {
        byte[] payload = text.getBytes(StandardCharsets.UTF_8);
        byte[] frame = new byte[2 + payload.length];
        frame[0] = (byte)((last ? 0x80 : 0) | opcode);
        frame[1] = (byte)payload.length;
        System.arraycopy(payload, 0, frame, 2, payload.length);
        return frame;
    }

    private static String pose(String label, String position, String quaternion)
    {
        return "{\"label\":\"" + label + "\",\"position\":[" + position +
            "],\"quaternion\":[" + quaternion + "]}";
    }

    @Test
    void given_serverStreamingPoses_when_listening_then_notifiesAnEventByMarkerGroup()
        throws Exception
    {
        // 1. Arrange
        // A message in two frames, with a group without position and one
        // with a missing coordinate, that are skipped
        String message = "[" + pose("one", "1,2,3", "1,0,0,0") + "," +
            "{\"label\":\"none\"}," + pose("short", "1,2", "1,0,0,0") + "," +
            pose("two", "4, 5, 6", "0,0,1,0") + "]";
        int half = message.length() / 2;
        List<byte[]> frames = new ArrayList<>();
        frames.add(frame(false, 1, message.substring(0, half)));
        frames.add(frame(true, 0, message.substring(half)));
        frames.add(frame(true, 1, "[" + pose("three", "7,8,9", "1,0,0,0") + "]"));
        BlockingQueue<TangibleInterfaceEvent> events = new LinkedBlockingQueue<>();
        List<TangibleInterfaceEvent> removedEvents = new ArrayList<>();
        TangibleInterfaceListener removed = removedEvents::add;
        CompletableFuture<Boolean> connected = new CompletableFuture<>();

        try ( WebSocketServer server = new WebSocketServer(frames) ) {
            TangibleInterfaceNetworkClient client = new TangibleInterfaceNetworkClient(server.url());
            client.addListener(events::add);
            client.addListener(null);
            client.addListener(removed);
            client.removeListener(removed);

            // Action
            client.run(connected::complete);
            TangibleInterfaceEvent one = events.poll(TIMEOUT_SECONDS, TimeUnit.SECONDS);
            TangibleInterfaceEvent two = events.poll(TIMEOUT_SECONDS, TimeUnit.SECONDS);
            TangibleInterfaceEvent three = events.poll(TIMEOUT_SECONDS, TimeUnit.SECONDS);
            // The events may arrive before the connection is reported
            boolean isConnected = connected.get(TIMEOUT_SECONDS, TimeUnit.SECONDS);
            client.disconnect();

            // Assert
            assertThat(isConnected).isTrue();
            assertThat(one.getId()).isEqualTo("one");
            assertThat(one.getPosition()).isEqualTo(new Vector3Dd(1, 2, 3));
            assertThat(two.getId()).isEqualTo("two");
            assertThat(two.getPosition()).isEqualTo(new Vector3Dd(4, 5, 6));
            // The quaternions are given as [w, x, y, z]
            assertThat(two.getRotation().direction()).isEqualTo(new Vector3Dd(0, 1, 0));
            assertThat(two.getRotation().magnitude()).isZero();
            assertThat(three.getId()).isEqualTo("three");
            assertThat(server.clientOpcode()).isEqualTo(8);
            assertThat(events).isEmpty();
            assertThat(removedEvents).isEmpty();
        }
    }

    @Test
    void given_poseWithAnInvalidNumber_when_listening_then_theStreamEnds()
        throws Exception
    {
        // 1. Arrange
        List<byte[]> frames = new ArrayList<>();
        frames.add(frame(true, 1, "[" + pose("bad", "1,x,3", "1,0,0,0") + "]"));
        frames.add(frame(true, 1, "[" + pose("good", "1,2,3", "1,0,0,0") + "]"));
        BlockingQueue<TangibleInterfaceEvent> events = new LinkedBlockingQueue<>();

        try ( WebSocketServer server = new WebSocketServer(frames) ) {
            TangibleInterfaceNetworkClient client = new TangibleInterfaceNetworkClient(server.url());
            client.addListener(events::add);

            // Action
            client.run();
            int opcode = server.clientOpcode();

            // Assert
            assertThat(opcode).isEqualTo(-1);
            assertThat(events).isEmpty();
        }
    }

    @Test
    void given_serverThatIsNotRunning_when_connecting_then_reportsTheFailure()
        throws Exception
    {
        // 1. Arrange
        int port;
        try ( ServerSocket socket = new ServerSocket(0, 1, InetAddress.getLoopbackAddress()) ) {
            port = socket.getLocalPort();
        }
        TangibleInterfaceNetworkClient client =
            new TangibleInterfaceNetworkClient("ws://127.0.0.1:" + port + "/v1/values");
        CompletableFuture<Boolean> connected = new CompletableFuture<>();

        // Action
        client.run(connected::complete);
        client.disconnect();

        // Assert
        assertThat(connected.get(TIMEOUT_SECONDS, TimeUnit.SECONDS)).isFalse();
    }

    @Test
    void given_groupsWithUnusualFormat_when_listening_then_onlyTheCompleteOnesAreNotified()
        throws Exception
    {
        // 1. Arrange
        // White space around the separators, numbers with a suffix, empty
        // values at the end and nested groups are accepted
        List<byte[]> frames = new ArrayList<>();
        frames.add(frame(true, 1,
            "{ \"label\" : \"a\", \"position\" :\t[1.5f, 2d, 3,,], \"quaternion\" : [1,0,0,0] }"));
        frames.add(frame(true, 1, "{\"markers\":" + pose("b", "4,5,6", "1,0,0,0") + "}"));
        // Without separator, with a text or without end instead of the list
        frames.add(frame(true, 1, "{\"label\":\"c\",\"position\" 7,\"quaternion\":[1,0,0,0]}"));
        frames.add(frame(true, 1, "{\"label\":\"d\",\"position\":\"7\",\"quaternion\":[1,0,0,0]}"));
        frames.add(frame(true, 1, "{\"label\":\"e\",\"quaternion\":[1,0,0,0],\"position\":[7,8,9}"));
        frames.add(frame(true, 1, pose("f", "7,8,9", "1,0,0,0")));
        BlockingQueue<TangibleInterfaceEvent> events = new LinkedBlockingQueue<>();

        try ( WebSocketServer server = new WebSocketServer(frames) ) {
            TangibleInterfaceNetworkClient client = new TangibleInterfaceNetworkClient(server.url());
            client.addListener(events::add);

            // Action
            client.run();
            TangibleInterfaceEvent a = events.poll(TIMEOUT_SECONDS, TimeUnit.SECONDS);
            TangibleInterfaceEvent b = events.poll(TIMEOUT_SECONDS, TimeUnit.SECONDS);
            TangibleInterfaceEvent f = events.poll(TIMEOUT_SECONDS, TimeUnit.SECONDS);
            client.disconnect();

            // Assert
            assertThat(a.getId()).isEqualTo("a");
            assertThat(a.getPosition()).isEqualTo(new Vector3Dd(1.5, 2, 3));
            assertThat(b.getId()).isEqualTo("b");
            assertThat(b.getPosition()).isEqualTo(new Vector3Dd(4, 5, 6));
            assertThat(f.getId()).isEqualTo("f");
            assertThat(events).isEmpty();
        }
    }

    @Test
    void given_quaternionWithAnEmptyNumber_when_listening_then_theStreamEnds()
        throws Exception
    {
        // 1. Arrange
        List<byte[]> frames = new ArrayList<>();
        frames.add(frame(true, 1, pose("bad", "1,2,3", "1, ,0,0")));
        frames.add(frame(true, 1, pose("good", "1,2,3", "1,0,0,0")));
        BlockingQueue<TangibleInterfaceEvent> events = new LinkedBlockingQueue<>();

        try ( WebSocketServer server = new WebSocketServer(frames) ) {
            TangibleInterfaceNetworkClient client = new TangibleInterfaceNetworkClient(server.url());
            client.addListener(events::add);

            // Action
            client.run();
            int opcode = server.clientOpcode();

            // Assert
            assertThat(opcode).isEqualTo(-1);
            assertThat(events).isEmpty();
        }
    }
}
