import { afterEach, describe, expect, it, vi } from "vitest";
import { Exception } from "java/lang/Exception.js";
import { Logger } from "vsdk/toolkit/common/logging/Logger.js";
import { VSDKFatalException } from "vsdk/toolkit/common/VSDKFatalException.js";

describe("LoggerTest", () => {
    afterEach(() => {
        Logger.setWithSystemExit(true);
        Logger.setWithFatalExceptions(true);
        vi.restoreAllMocks();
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
