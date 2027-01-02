package interiors.server;

import com.sun.net.httpserver.HttpExchange;
import interiors.io.JsonFormat;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.BlockingQueue;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.TimeUnit;

/** Sends the changes of the environments to who is connected, as server-sent events */
final class EventStream
{
    private static final int LARGEST_CLIENT_COUNT = 64;
    private static final int LARGEST_PENDING_COUNT = 1000;
    /** Without news, a comment tells whether the other side is still there */
    private static final long SILENCE_SECONDS = 15;
    private static final String END = "";

    private final Set<BlockingQueue<String>> clients = ConcurrentHashMap.newKeySet();
    private volatile boolean isClosed;

    /** Does not wait for the clients. One that is too late is disconnected, and has to read everything again */
    void publish(String kind, Object data)
    {
        String event = eventOf(kind, data);
        for ( BlockingQueue<String> client : clients ) {
            if ( !client.offer(event) ) {
                disconnect(client);
            }
        }
    }

    /** Answers a request until the client goes away or the stream is closed */
    void serve(HttpExchange exchange) throws IOException
    {
        BlockingQueue<String> client = new ArrayBlockingQueue<>(LARGEST_PENDING_COUNT);
        synchronized ( this ) {
            if ( isClosed || clients.size() >= LARGEST_CLIENT_COUNT ) {
                throw new HttpProblem(503, "tooManyClients", "There are too many connections for events");
            }
            clients.add(client);
        }
        try {
            exchange.getResponseHeaders().set("Content-Type", "text/event-stream; charset=utf-8");
            exchange.getResponseHeaders().set("Cache-Control", "no-store");
            exchange.sendResponseHeaders(200, 0);
            OutputStream output = exchange.getResponseBody();
            // From here no change is lost, so the client reads the environments after this event
            write(output, eventOf("connected", Map.of()));
            while ( true ) {
                String event = client.poll(SILENCE_SECONDS, TimeUnit.SECONDS);
                if ( END.equals(event) ) {
                    return;
                }
                write(output, event == null ? ": silence\n\n" : event);
            }
        }
        catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
        }
        finally {
            clients.remove(client);
        }
    }

    synchronized void close()
    {
        isClosed = true;
        clients.forEach(this::disconnect);
    }

    private void disconnect(BlockingQueue<String> client)
    {
        clients.remove(client);
        do {
            client.clear();
        } while ( !client.offer(END) );
    }

    private static void write(OutputStream output, String text) throws IOException
    {
        output.write(text.getBytes(StandardCharsets.UTF_8));
        output.flush();
    }

    private static String eventOf(String kind, Object data)
    {
        return "event: " + kind + "\ndata: " + JsonFormat.writeLine(data) + "\n\n";
    }
}
