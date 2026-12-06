package vsdk.toolkit.io;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.net.Socket;
import java.nio.charset.StandardCharsets;

import vsdk.toolkit.gui.controllers.GuiViewerCommand;
import vsdk.toolkit.gui.controllers.GuiViewerCommandQueue;

/**
The reverse of `SocketPersistenceEventReporter`: a thread that reads
`GuiViewerCommand` lines (NDJSON) from a TCP socket, or any input stream, and
pushes their commands into a `GuiViewerCommandQueue`, which the thread that
draws the viewer applies. Malformed lines are skipped (see
`GuiViewerCommand.fromJson`).

The thread ends when the stream ends. `close()` closes the stream (and the
socket, when the receiver was built with one) and waits for the thread, up
to a second: a stream that neither its close nor an interruption wakes up
(such as `System.in`) leaves the thread, a daemon, waiting.
*/
public class SocketGuiViewerCommandReceiver implements AutoCloseable
{
    private static final long CLOSE_WAIT_MILLISECONDS = 1000;

    private final GuiViewerCommandQueue target;
    private final InputStream stream;
    private final BufferedReader input;
    private final Socket socket;
    private final Thread thread;
    private volatile boolean stopping;
    private volatile IOException failure;
    private volatile long receivedCount;

    public SocketGuiViewerCommandReceiver(GuiViewerCommandQueue target,
        Socket socket) throws IOException
    {
        this(target, socket.getInputStream(), socket);
    }

    /** Reads from a stream, which `close()` closes. */
    public SocketGuiViewerCommandReceiver(GuiViewerCommandQueue target,
        InputStream input)
    {
        this(target, input, null);
    }

    private SocketGuiViewerCommandReceiver(GuiViewerCommandQueue target,
        InputStream input, Socket socket)
    {
        this.target = target;
        this.stream = input;
        this.input = new BufferedReader(new InputStreamReader(input,
            StandardCharsets.UTF_8));
        this.socket = socket;
        thread = new Thread(this::run, "GuiViewerCommandReceiver");
        thread.setDaemon(true);
    }

    /** Starts the thread that reads the commands. */
    public void start()
    {
        thread.start();
    }

    private void run()
    {
        try {
            String line;
            while ( (line = input.readLine()) != null ) {
                if ( line.isBlank() ) {
                    continue;
                }
                GuiViewerCommand command = GuiViewerCommand.fromJson(line);
                if ( command != null ) {
                    target.push(command);
                    receivedCount++;
                }
            }
        }
        catch ( IOException e ) {
            // InterruptedIOException included: close() interrupts the thread
            if ( !stopping ) {
                failure = e;
            }
        }
    }

    /** The commands pushed into the queue so far. */
    public long getReceivedCount()
    {
        return receivedCount;
    }

    /** Whether the thread still reads: false once the stream ended. */
    public boolean isRunning()
    {
        return thread.isAlive();
    }

    /**
    Waits until the stream ends, up to the timeout.
    @return true when it ended
    */
    public boolean awaitEnd(long timeoutMilliseconds)
        throws InterruptedException
    {
        thread.join(Math.max(1, timeoutMilliseconds));
        return !thread.isAlive();
    }

    /**
    Closes the stream, which stops the thread, and the socket.
    @throws IOException when the commands could not be read before the close
    */
    @Override
    public void close() throws IOException
    {
        stopping = true;
        try {
            // The stream, not the reader: the reader is locked while the
            // thread waits in readLine
            if ( socket != null ) {
                socket.close();
            }
            else {
                stream.close();
            }
        }
        finally {
            if ( thread.isAlive() ) {
                // Some streams (pipes) only stop waiting when interrupted
                thread.interrupt();
                try {
                    thread.join(CLOSE_WAIT_MILLISECONDS);
                }
                catch ( InterruptedException e ) {
                    Thread.currentThread().interrupt();
                }
            }
            if ( !thread.isAlive() ) {
                input.close();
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
