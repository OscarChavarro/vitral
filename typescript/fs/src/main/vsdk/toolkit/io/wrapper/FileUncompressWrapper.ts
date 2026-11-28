import { InputStream } from "@vitral/base/java/io/InputStream";
import { OutputStream } from "@vitral/base/java/io/OutputStream";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { File } from "../../../../java/io/File.js";
import { FileInputStream } from "../../../../java/io/FileInputStream.js";
import { FileOutputStream } from "../../../../java/io/FileOutputStream.js";
import { PipeInputStream } from "./PipeInputStream.js";
import { PipeOutputStream } from "./PipeOutputStream.js";
import { StreamOpenMode } from "./StreamOpenMode.js";

export class FileUncompressWrapper {
    public static openInputStreamCompressWrapper(fileName: string | null, isPipe: number[] | null): InputStream | null {
        if (isPipe !== null && isPipe.length > 0) {
            isPipe[0] = 0;
        }
        if (FileUncompressWrapper.isInvalidFileName(fileName)) {
            return null;
        }

        const commandLength = fileName!.length + 20;
        const command: string[] = [""];
        const pipeFlag = FileUncompressWrapper.buildPipeCommand(fileName, StreamOpenMode.READ, command, commandLength);

        let stream: InputStream | null = null;
        if (pipeFlag) {
            stream = FileUncompressWrapper.openPipeInputStream(command[0]!);
        } else {
            const file = new File(fileName!);
            if (file.exists() && file.canRead() && file.isFile()) {
                try {
                    stream = new FileInputStream(fileName!);
                } catch {
                    stream = null;
                }
            }
        }

        if (stream === null) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "",
                `Can't open file '${fileName}' for ${FileUncompressWrapper.modeToLogAction(StreamOpenMode.READ)}`,
            );
            if (isPipe !== null && isPipe.length > 0) {
                isPipe[0] = 0;
            }
            return null;
        }

        if (isPipe !== null && isPipe.length > 0) {
            isPipe[0] = pipeFlag ? 1 : 0;
        }
        return stream;
    }

    public static openOutputStreamCompressWrapper(
        fileName: string | null,
        isPipe: number[] | null,
    ): OutputStream | null {
        if (isPipe !== null && isPipe.length > 0) {
            isPipe[0] = 0;
        }
        if (FileUncompressWrapper.isInvalidFileName(fileName)) {
            return null;
        }

        const commandLength = fileName!.length + 20;
        const command: string[] = [""];
        const pipeFlag = FileUncompressWrapper.buildPipeCommand(fileName, StreamOpenMode.WRITE, command, commandLength);

        let stream: OutputStream | null = null;
        if (pipeFlag) {
            stream = FileUncompressWrapper.openPipeOutputStream(command[0]!);
        } else {
            const file = new File(fileName!);
            if (!file.isDirectory()) {
                try {
                    stream = new FileOutputStream(fileName!);
                } catch {
                    stream = null;
                }
            }
        }

        if (stream === null) {
            Logger.reportMessage(
                null,
                Logger.ERROR,
                "",
                `Can't open file '${fileName}' for ${FileUncompressWrapper.modeToLogAction(StreamOpenMode.WRITE)}`,
            );
            if (isPipe !== null && isPipe.length > 0) {
                isPipe[0] = 0;
            }
            return null;
        }

        if (isPipe !== null && isPipe.length > 0) {
            isPipe[0] = pipeFlag ? 1 : 0;
        }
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

    private static modeToLogAction(mode: StreamOpenMode): string {
        return mode === StreamOpenMode.READ ? "reading" : "writing";
    }

    private static isInvalidFileName(fileName: string | null): boolean {
        if (fileName === null || fileName.length === 0 || fileName.endsWith("/")) {
            return true;
        }
        return false;
    }

    /** `command` is Java's `StringBuilder`, as a one element array. */
    private static buildPipeCommand(
        fileName: string | null,
        openMode: StreamOpenMode,
        command: string[] | null,
        commandLength: number,
    ): boolean {
        if (fileName === null || command === null || commandLength <= 0) {
            return false;
        }

        command[0] = "";

        if (fileName.charAt(0) === "|") {
            command[0] += fileName.substring(1);
            return true;
        }

        const dot = fileName.lastIndexOf(".");
        const ext = dot >= 0 ? fileName.substring(dot) : null;
        if (ext === ".gz") {
            if (openMode === StreamOpenMode.READ) {
                command[0] += "gunzip < " + fileName;
            } else {
                command[0] += "gzip > " + fileName;
            }
        } else if (ext === ".Z") {
            if (openMode === StreamOpenMode.READ) {
                command[0] += "uncompress < " + fileName;
            } else {
                command[0] += "compress > " + fileName;
            }
        } else if (ext === ".bz") {
            if (openMode === StreamOpenMode.READ) {
                command[0] += "bunzip < " + fileName;
            } else {
                command[0] += "bzip > " + fileName;
            }
        } else if (ext === ".bz2") {
            if (openMode === StreamOpenMode.READ) {
                command[0] += "bunzip2 < " + fileName;
            } else {
                command[0] += "bzip2 > " + fileName;
            }
        } else {
            return false;
        }
        return true;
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
