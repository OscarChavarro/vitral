import { afterEach, describe, expect, it, vi } from "vitest";
import { Exception } from "java/lang/Exception.js";
import { ByteArrayOutputStream } from "java/io/ByteArrayOutputStream.js";
import { LogFile } from "vsdk/toolkit/common/logging/LogFile.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";

describe("LoggerTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        Logger.setOutput(null);
        vi.restoreAllMocks();
    });

    it("writes to console.error without an output", () => {
        // 1. Arrange
        const report = vi.spyOn(console, "error").mockImplementation(() => {});

        // Action
        Logger.reportMessage(null, Logger.WARNING, "load", "the default output");

        // Assert
        expect(Logger.getOutput()).toBeNull();
        expect(String(report.mock.calls[0]?.[0])).toContain("the default output");
    });

    it("writes every line of the report into an open log instead", () => {
        // 1. Arrange
        const report = vi.spyOn(console, "error").mockImplementation(() => {});
        const file = new ByteArrayOutputStream();
        const log = new LogFile();
        log.open(file);
        Logger.setOutput(log);

        // Action
        Logger.reportMessageWithException(null, Logger.ERROR, "load", "into the log", new Exception("the cause"));

        // Assert
        const text = file.toString();
        expect(text).toContain("into the log");
        expect(text).toContain("the cause");
        expect(text.endsWith("---------------------------------------------------------------------------\n")).toBe(
            true,
        );
        expect(report).not.toHaveBeenCalled();
    });

    it("writes to console.error again when the log is closed", () => {
        // 1. Arrange
        const report = vi.spyOn(console, "error").mockImplementation(() => {});
        const log = new LogFile();
        log.open(new ByteArrayOutputStream());
        Logger.setOutput(log);
        log.close();

        // Action
        Logger.reportMessage(null, Logger.WARNING, "load", "after the log");

        // Assert
        expect(String(report.mock.calls[0]?.[0])).toContain("after the log");
    });

    it("writes Java's exception separator and null diagnostic", () => {
        // 1. Arrange
        const report = vi.spyOn(console, "error").mockImplementation(() => {});

        const separator = "---------------------------------------------------------------------------";

        // Action
        Logger.reportMessageWithException(null, Logger.WARNING, "load", "text", null);

        // Assert
        expect(report.mock.calls.slice(1)).toEqual([
            [separator],
            ["Given exception is null! not reporting details!"],
            [separator],
        ]);
    });

    it("retains the cause and throws the Java fatal message when process exit is disabled", () => {
        // 1. Arrange
        vi.spyOn(console, "error").mockImplementation(() => {});
        const cause = new Exception("read failed");
        Logger.setWithSystemExit(false);

        // Action / Assert
        try {
            Logger.reportMessageWithException(null, Logger.FATAL_ERROR, "load", "failed", cause);
            expect.unreachable("the fatal error must be propagated");
        } catch (error) {
            expect(error).toBeInstanceOf(VSDKFatalException);
            expect((error as VSDKFatalException).getCause()).toBe(cause);
            expect((error as VSDKFatalException).getMessage()).toBe("VSDK fatal error at load: failed");
        }

        // 1. Arrange
        Logger.setWithFatalExceptions(false);

        // Action / Assert
        expect(() => Logger.reportMessage(null, Logger.FATAL_ERROR, null, null)).not.toThrow();
    });
});
