import { InputStream } from "@vitral/base/java/io/InputStream";
import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { FileOutputStream } from "../../../../java/io/FileOutputStream.js";
import { PipeInputStream } from "./PipeInputStream.js";
import { PipeOutputStream } from "./PipeOutputStream.js";
import { StreamOpenMode } from "./StreamOpenMode.js";

/**
Opens a file through the program that compresses it, chosen by its extension
(`.gz`, `.Z`, `.bz` and `.bz2`), or the output or the input of a command, for
a name `|command`. Other files are opened directly. The programs run in a
POSIX shell, with the name of the file quoted.
*/
export class FileUncompressWrapper {
    /** Extension, program that reads and program that writes */
    private static readonly COMPRESSORS: readonly (readonly [string, string, string])[] = [
        [".gz", "gunzip", "gzip"],
        [".Z", "uncompress", "compress"],
        [".bz", "bunzip", "bzip"],
        [".bz2", "bunzip2", "bzip2"],
    ];

    /**
    @param fileName name of the file, or `|command`
    @param isPipe if not null, its first element is set to 1 when the stream
    is the output of a program, and to 0 otherwise
    @return the stream, or null if it can not be opened
    */
    public static openInputStreamCompressWrapper(fileName: string | null, isPipe: number[] | null): InputStream | null {
        FileUncompressWrapper.setPipeFlag(isPipe, false);
        if (fileName === null || FileUncompressWrapper.isInvalidFileName(fileName)) {
            return null;
        }

        const command = FileUncompressWrapper.pipeCommand(fileName, StreamOpenMode.READ);
        let stream: InputStream | null = null;
        if (command !== null) {
            stream = FileUncompressWrapper.openPipeInputStream(command);
        } else {
            const file = new File(fileName);
            if (file.isFile() && file.canRead()) {
                try {
                    stream = new FileInputStream(fileName);
                } catch {
                    stream = null;
                }
            }
        }

        if (stream === null) {
            FileUncompressWrapper.reportOpenFailure(fileName, "reading");
            return null;
        }
        FileUncompressWrapper.setPipeFlag(isPipe, command !== null);
        return stream;
    }

    /**
    @param fileName name of the file, or `|command`
    @param isPipe if not null, its first element is set to 1 when the stream
    is the input of a program, and to 0 otherwise
    @return the stream, or null if it can not be opened
    */
    public static openOutputStreamCompressWrapper(
        fileName: string | null,
        isPipe: number[] | null,
    ): OutputStream | null {
        FileUncompressWrapper.setPipeFlag(isPipe, false);
        if (fileName === null || FileUncompressWrapper.isInvalidFileName(fileName)) {
            return null;
        }

        const command = FileUncompressWrapper.pipeCommand(fileName, StreamOpenMode.WRITE);
        let stream: OutputStream | null = null;
        if (command !== null) {
            stream = FileUncompressWrapper.openPipeOutputStream(command);
        } else if (!new File(fileName).isDirectory()) {
            try {
                stream = new FileOutputStream(fileName);
            } catch {
                stream = null;
            }
        }

        if (stream === null) {
            FileUncompressWrapper.reportOpenFailure(fileName, "writing");
            return null;
        }
        FileUncompressWrapper.setPipeFlag(isPipe, command !== null);
        return stream;
    }

    public static closeInputStream(stream: InputStream | null): void {
        if (stream === null) {
            return;
        }
        try {
            stream.close();
        } catch {
            // ignored
        }
    }

    public static closeOutputStream(stream: OutputStream | null): void {
        if (stream === null) {
            return;
        }
        try {
            stream.close();
        } catch {
            // ignored
        }
    }

    private static setPipeFlag(isPipe: number[] | null, pipe: boolean): void {
        if (isPipe !== null && isPipe.length > 0) {
            isPipe[0] = pipe ? 1 : 0;
        }
    }

    private static reportOpenFailure(fileName: string, action: string): void {
        Logger.reportMessage(null, Logger.ERROR, "", `Can't open file '${fileName}' for ${action}`);
    }

    private static isInvalidFileName(fileName: string): boolean {
        return fileName.length === 0 || fileName.endsWith("/");
    }

    /**
    @return the shell command that reads or writes the file, or null if it
    is opened directly
    */
    private static pipeCommand(fileName: string, openMode: StreamOpenMode): string | null {
        if (fileName.charAt(0) === "|") {
            return fileName.substring(1);
        }
        for (const [extension, reader, writer] of FileUncompressWrapper.COMPRESSORS) {
            if (fileName.endsWith(extension)) {
                if (openMode === StreamOpenMode.READ) {
                    return reader + " < " + FileUncompressWrapper.shellQuoted(fileName);
                }
                return writer + " > " + FileUncompressWrapper.shellQuoted(fileName);
            }
        }
        return null;
    }

    /** The text as one word of a POSIX shell, between single quotes */
    private static shellQuoted(text: string): string {
        return "'" + text.replace(/'/g, "'\\''") + "'";
    }

    private static openPipeInputStream(command: string): InputStream | null {
        const pipeStream = new PipeInputStream(command);
        if (!pipeStream.isOpen()) {
            return null;
        }
        return pipeStream;
    }

    private static openPipeOutputStream(command: string): OutputStream | null {
        const pipeStream = new PipeOutputStream(command);
        if (!pipeStream.isOpen()) {
            return null;
        }
        return pipeStream;
    }
}
