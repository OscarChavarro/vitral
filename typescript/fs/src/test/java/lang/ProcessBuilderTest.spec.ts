import { describe, expect, it } from "vitest";
import { ProcessBuilder } from "../../../main/java/lang/ProcessBuilder";

describe("ProcessBuilderTest", () => {
    it("PipesBothStandardStreams", () => {
        // 1. Arrange
        const builder = new ProcessBuilder("tr a-z A-Z");
        const process = builder.start();
        const text = new TextEncoder().encode("abc\n");
        process.getOutputStream().writeBytes(text, 0, 4);
        process.getOutputStream().close();
        const buffer = new Uint8Array(16);
        let count = 0;
        let read: number;
        while ((read = process.getInputStream().readBytes(buffer, count, 16 - count)) > 0) {
            count += read;
        }

        // Action
        const exitCode = process.waitFor();
        const exitValue = process.exitValue();

        // Assert
        expect(count).toBe(4);
        expect(buffer[0]).toBe(0x41);
        expect(buffer[2]).toBe(0x43);
        expect(exitCode).toBe(0);
        expect(exitValue).toBe(0);
    });

    it("ExitValueOfTheCommand", () => {
        // 1. Arrange
        const builder = new ProcessBuilder("exit 3");

        // Action
        builder.redirectInput(ProcessBuilder.Redirect.INHERIT);
        const process = builder.start();
        const readValue = process.getInputStream().read();
        const exitCode = process.waitFor();

        // Assert
        expect(readValue).toBe(-1);
        expect(exitCode).toBe(3);
    });
});
