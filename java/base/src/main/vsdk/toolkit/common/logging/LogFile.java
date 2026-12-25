package vsdk.toolkit.common.logging;

import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;

/**
A text that a program writes piece by piece while it runs (a trace, a debug
log), in a file or in any other output stream. A log never stops the
program: when a write fails the log closes itself and writes nothing more.
Logger writes its reports into one when it is given one with
Logger.setOutput; by default they go to System.err.
*/
public final class LogFile
{
    /// BORROW: stream in use, null when the log is not open: made by `open` with a file name and
    /// held only here, or the one of the caller; closed in `close` in both cases.
    private OutputStream streamRef;

    public LogFile()
    {
        streamRef = null;
    }

    /**
    Creates (or truncates) the file, closing what the log had open before.
    @return false when the file can not be created
    */
    public boolean open(String fileName)
    {
        close();
        try {
            streamRef = new FileOutputStream(fileName);
        }
        catch ( IOException e ) {
            streamRef = null;
        }
        return streamRef != null;
    }

    /**
    Writes into the stream from now on, closing what the log had open before;
    the log closes the stream when it is closed.
    @return false for a null stream
    */
    /// BORROW: `outputStreamRef`: stream of the caller; must outlive its use by this log, which
    /// closes it.
    public boolean open(OutputStream outputStreamRef)
    {
        close();
        streamRef = outputStreamRef;
        return streamRef != null;
    }

    public boolean isOpen()
    {
        return streamRef != null;
    }

    /**
    Appends the text, in UTF-8 (nothing when the log is not open).
    */
    public void write(String text)
    {
        if ( streamRef == null || text == null || text.length() == 0 ) {
            return;
        }
        try {
            streamRef.write(text.getBytes(StandardCharsets.UTF_8));
            streamRef.flush();
        }
        catch ( IOException e ) {
            close();
        }
    }

    public void close()
    {
        if ( streamRef == null ) {
            return;
        }
        /// BORROW: the stream that this log leaves; valid in this method.
        OutputStream closingRef = streamRef;
        streamRef = null;
        try {
            closingRef.close();
        }
        catch ( IOException e ) {
            // The log is closed anyway: nothing more is written to it
        }
    }
}
