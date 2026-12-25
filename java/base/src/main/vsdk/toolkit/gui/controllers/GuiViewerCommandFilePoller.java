package vsdk.toolkit.gui.controllers;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;

/**
Reads the `GuiViewerCommand` lines a host appends to an NDJSON file: each
`poll` reads the complete lines written since the previous one and pushes
their commands into a queue. A last line without its `\n` is still being
written, so it waits for the next poll. It needs no threads nor network, so
it works on every platform of Vitral.

A missing file has no commands yet. A file shorter than what was already
read was written again from its start, and is read again from it.
*/
public class GuiViewerCommandFilePoller
{
    private final File file;
    private long consumedBytes;

    public GuiViewerCommandFilePoller(File file)
    {
        this.file = file;
        this.consumedBytes = 0;
    }

    public File getFile()
    {
        return file;
    }

    /** The bytes of the file read so far, up to the end of a line. */
    public long getConsumedBytes()
    {
        return consumedBytes;
    }

    /**
    Pushes into the queue the commands of the complete lines appended to the
    file since the previous poll. Malformed lines are skipped (see
    `GuiViewerCommand.fromJson`).
    @return how many commands were pushed
    @throws IOException when the file exists but cannot be read
    */
    /// BORROW: `queueRef`: valid during the call.
    public int poll(GuiViewerCommandQueue queueRef) throws IOException
    {
        if ( !file.isFile() ) {
            return 0;
        }
        byte[] appended;
        try ( RandomAccessFile input = new RandomAccessFile(file, "r") ) {
            long length = input.length();
            if ( length < consumedBytes ) {
                consumedBytes = 0;
            }
            if ( length == consumedBytes ) {
                return 0;
            }
            appended = new byte[(int)(length - consumedBytes)];
            input.seek(consumedBytes);
            input.readFully(appended);
        }

        int pushed = 0;
        int lineStart = 0;
        ByteArrayOutputStream line = new ByteArrayOutputStream();
        for ( int i = 0; i < appended.length; i++ ) {
            if ( appended[i] != '\n' ) {
                continue;
            }
            line.reset();
            line.write(appended, lineStart, i - lineStart);
            lineStart = i + 1;
            String text = line.toString(StandardCharsets.UTF_8).strip();
            if ( text.isEmpty() ) {
                continue;
            }
            /// OWN: used only in this method; released at its end.
            GuiViewerCommand command = GuiViewerCommand.fromJson(text);
            if ( command != null ) {
                queueRef.push(command);
                pushed++;
            }
        }
        consumedBytes += lineStart;
        return pushed;
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
