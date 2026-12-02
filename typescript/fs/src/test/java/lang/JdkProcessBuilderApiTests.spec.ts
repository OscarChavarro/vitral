import { describe, expect, it } from "vitest";
import { ProcessBuilder } from "../../../main/java/lang/ProcessBuilder";

describe("JdkProcessBuilderApiTest", () => {
    it("PipesBothStandardStreams", () => {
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
        expect(count).toBe(4);
        expect(buffer[0]).toBe(0x41);
        expect(buffer[2]).toBe(0x43);
        expect(process.waitFor()).toBe(0);
        expect(process.exitValue()).toBe(0);
    });

    it("ExitValueOfTheCommand", () => {
        const builder = new ProcessBuilder("exit 3");
        builder.redirectInput(ProcessBuilder.Redirect.INHERIT);
        const process = builder.start();
        expect(process.getInputStream().read()).toBe(-1);
        expect(process.waitFor()).toBe(3);
    });
});
