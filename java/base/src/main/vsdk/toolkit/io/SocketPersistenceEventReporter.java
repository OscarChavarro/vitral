package vsdk.toolkit.io;

import java.io.BufferedWriter;
import java.io.IOException;
import java.io.OutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.TimeUnit;

/**
The consumer side of a `QueuePersistenceEventSink`: a thread that takes the
events out of the queue and writes them to a TCP socket (or any output
stream) in NDJSON, one `PersistenceEvent.toJson()` per line.

`close()` waits until the events already in the queue are written, then
closes the socket.
*/
public class SocketPersistenceEventReporter implements AutoCloseable
{
    private static final long POLL_MILLISECONDS = 50;

    private final QueuePersistenceEventSink source;
    private final Writer output;
    private final Socket socket;
    private final Thread thread;
    private volatile boolean stopping;
    private volatile IOException failure;
    private long reportedCount;

    public SocketPersistenceEventReporter(QueuePersistenceEventSink source,
        Socket socket) throws IOException
    {
        this(source, socket.getOutputStream(), socket);
    }

    /** Writes to a stream, which `close()` closes. */
    public SocketPersistenceEventReporter(QueuePersistenceEventSink source,
        OutputStream output)
    {
        this(source, output, null);
    }

    private SocketPersistenceEventReporter(QueuePersistenceEventSink source,
        OutputStream output, Socket socket)
    {
        this.source = source;
        this.output = new BufferedWriter(new OutputStreamWriter(output,
            StandardCharsets.UTF_8));
        this.socket = socket;
        thread = new Thread(this::run, "PersistenceEventReporter");
        thread.setDaemon(true);
    }

    /** Starts the thread that writes the events. */
    public void start()
    {
        thread.start();
    }

    private void run()
    {
        try {
            while ( true ) {
                /// OWN: taken out of `source`; released in each step; may be null.
                PersistenceEvent event = source.poll(POLL_MILLISECONDS,
                    TimeUnit.MILLISECONDS);
                if ( event != null ) {
                    output.write(event.toJson());
                    output.write('\n');
                    reportedCount++;
                }
                else if ( stopping ) {
                    break;
                }
                else {
                    output.flush();
                }
            }
            output.flush();
        }
        catch ( IOException e ) {
            failure = e;
        }
        catch ( InterruptedException e ) {
            Thread.currentThread().interrupt();
        }
    }

    /** The events written so far; exact once the reporter is closed. */
    public long getReportedCount()
    {
        return reportedCount;
    }

    /**
    Writes the events left in the queue and closes the socket.
    @throws IOException when the events could not be written
    */
    @Override
    public void close() throws IOException
    {
        stopping = true;
        if ( thread.isAlive() ) {
            try {
                thread.join();
            }
            catch ( InterruptedException e ) {
                Thread.currentThread().interrupt();
            }
        }
        try {
            output.close();
        }
        finally {
            if ( socket != null ) {
                socket.close();
            }
        }
        if ( failure != null ) {
            throw failure;
        }
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
