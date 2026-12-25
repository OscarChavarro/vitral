package vsdk.toolkit.io.wrapper;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import vsdk.toolkit.common.logging.Logger;

/**
Opens a file through the program that compresses it, chosen by its extension
(`.gz`, `.Z`, `.bz` and `.bz2`), or the output or the input of a command, for
a name `|command`. Other files are opened directly. The programs run in a
POSIX shell, with the name of the file quoted.
*/
public class FileUncompressWrapper {
    /// Extension, program that reads and program that writes
    /// BORROW: constant.
    private static final String[][] COMPRESSORS = {
        {".gz", "gunzip", "gzip"},
        {".Z", "uncompress", "compress"},
        {".bz", "bunzip", "bzip"},
        {".bz2", "bunzip2", "bzip2"}
    };

    /**
    @param fileName name of the file, or `|command`
    @param isPipeRef if not null, its first element is set to 1 when the stream
    is the output of a program, and to 0 otherwise
    @return the stream, or null if it can not be opened
    */
    /// BORROW: `isPipeRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static InputStream openInputStreamCompressWrapper(String fileName, int[] isPipeRef) {
        setPipeFlag(isPipeRef, false);
        if ( isInvalidFileName(fileName) ) {
            return null;
        }

        String command = pipeCommand(fileName, StreamOpenMode.READ);
        /// OWN: returned to the caller.
        InputStream stream = null;
        if ( command != null ) {
            stream = openPipeInputStream(command);
        }
        else {
            File file = new File(fileName);
            if ( file.isFile() && file.canRead() ) {
                try {
                    stream = new FileInputStream(fileName);
                }
                catch ( Exception ignored ) {
                    stream = null;
                }
            }
        }

        if ( stream == null ) {
            reportOpenFailure(fileName, "reading");
            return null;
        }
        setPipeFlag(isPipeRef, command != null);
        return stream;
    }

    /**
    @param fileName name of the file, or `|command`
    @param isPipeRef if not null, its first element is set to 1 when the stream
    is the input of a program, and to 0 otherwise
    @return the stream, or null if it can not be opened
    */
    /// BORROW: `isPipeRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static OutputStream openOutputStreamCompressWrapper(String fileName, int[] isPipeRef) {
        setPipeFlag(isPipeRef, false);
        if ( isInvalidFileName(fileName) ) {
            return null;
        }

        String command = pipeCommand(fileName, StreamOpenMode.WRITE);
        /// OWN: returned to the caller.
        OutputStream stream = null;
        if ( command != null ) {
            stream = openPipeOutputStream(command);
        }
        else if ( !new File(fileName).isDirectory() ) {
            try {
                stream = new FileOutputStream(fileName);
            }
            catch ( Exception ignored ) {
                stream = null;
            }
        }

        if ( stream == null ) {
            reportOpenFailure(fileName, "writing");
            return null;
        }
        setPipeFlag(isPipeRef, command != null);
        return stream;
    }

    /// OWN: `stream`: released by the callee.
    public static void closeInputStream(InputStream stream) {
        if ( stream == null ) {
            return;
        }
        try {
            stream.close();
        }
        catch ( Exception ignored ) {
        }
    }

    /// OWN: `stream`: released by the callee.
    public static void closeOutputStream(OutputStream stream) {
        if ( stream == null ) {
            return;
        }
        try {
            stream.close();
        }
        catch ( Exception ignored ) {
        }
    }

    /// BORROW: `isPipeRef`: valid during the call.
    private static void setPipeFlag(int[] isPipeRef, boolean pipe) {
        if ( isPipeRef != null && isPipeRef.length > 0 ) {
            isPipeRef[0] = pipe ? 1 : 0;
        }
    }

    private static void reportOpenFailure(String fileName, String action) {
        Logger.reportMessage(null, Logger.ERROR, "",
            String.format("Can't open file '%s' for %s", fileName, action));
    }

    private static boolean isInvalidFileName(String fileName) {
        return fileName == null || fileName.isEmpty() || fileName.endsWith("/");
    }

    /**
    @return the shell command that reads or writes the file, or null if it
    is opened directly
    */
    private static String pipeCommand(String fileName, StreamOpenMode openMode) {
        if ( fileName.charAt(0) == '|' ) {
            return fileName.substring(1);
        }
        for ( String[] compressor : COMPRESSORS ) {
            if ( fileName.endsWith(compressor[0]) ) {
                if ( openMode == StreamOpenMode.READ ) {
                    return compressor[1] + " < " + shellQuoted(fileName);
                }
                return compressor[2] + " > " + shellQuoted(fileName);
            }
        }
        return null;
    }

    /// The text as one word of a POSIX shell, between single quotes
    private static String shellQuoted(String text) {
        return "'" + text.replace("'", "'\\''") + "'";
    }

    /// OWN (return): new object; the caller holds it.
    private static InputStream openPipeInputStream(String command) {
        /// OWN: used only in this method, returned to the caller.
        PipeInputStream pipeStream = new PipeInputStream(command);
        if ( !pipeStream.isOpen() ) {
            return null;
        }
        return pipeStream;
    }

    /// OWN (return): new object; the caller holds it.
    private static OutputStream openPipeOutputStream(String command) {
        /// OWN: used only in this method, returned to the caller.
        PipeOutputStream pipeStream = new PipeOutputStream(command);
        if ( !pipeStream.isOpen() ) {
            return null;
        }
        return pipeStream;
    }
}
