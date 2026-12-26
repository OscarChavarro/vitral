import { spawnSync } from "node:child_process";
import * as fs from "node:fs";
import * as os from "node:os";
import * as path from "node:path";
import { afterEach, beforeEach, describe, expect, it } from "vitest";
import { ClosedChannelException } from "@vitral/base/java/nio/channels/ClosedChannelException";
import { OverlappingFileLockException } from "@vitral/base/java/nio/channels/OverlappingFileLockException";
import { FileOutputStream } from "../../../../main/java/io/FileOutputStream.js";

const hasFlock = spawnSync("flock", ["--version"]).status === 0;

/** The exclusive lock of a file, between its streams and other programs. */
describe("FileLockTest", () => {
    let folder = "";
    let file = "";

    beforeEach(() => {
        folder = fs.mkdtempSync(path.join(os.tmpdir(), "vitralFileLock"));
        file = path.join(folder, "file");
    });

    afterEach(() => {
        fs.rmSync(folder, { recursive: true });
    });

    // Exit status of the shell command `flock`, which asks for the same lock
    const lockFromShell = (): number | null => spawnSync("flock", ["--nonblock", file, "true"]).status;

    it.skipIf(!hasFlock)("is refused while another stream has it", () => {
        const first = new FileOutputStream(file);
        const lock = first.getChannel().tryLock();
        expect(lock).not.toBeNull();
        expect(lock!.isValid()).toBe(true);

        const second = new FileOutputStream(file);
        expect(() => second.getChannel().tryLock()).toThrow(OverlappingFileLockException);
        expect(() => first.getChannel().tryLock()).toThrow(OverlappingFileLockException);

        lock!.release();
        expect(lock!.isValid()).toBe(false);
        lock!.release();
        expect(second.getChannel().tryLock()).not.toBeNull();
        first.close();
        second.close();
    });

    it.skipIf(!hasFlock)("is released when the stream is closed", () => {
        const first = new FileOutputStream(file);
        const lock = first.getChannel().tryLock();
        expect(lock).not.toBeNull();
        first.close();
        expect(lock!.isValid()).toBe(false);
        expect(() => lock!.release()).toThrow(ClosedChannelException);

        const second = new FileOutputStream(file);
        expect(second.getChannel().tryLock()).not.toBeNull();
        second.close();
    });

    it.skipIf(!hasFlock)("is the one of the shell command", () => {
        const stream = new FileOutputStream(file);
        expect(lockFromShell()).toBe(0);
        const lock = stream.getChannel().tryLock();
        expect(lock).not.toBeNull();
        expect(lockFromShell()).not.toBe(0);
        lock!.release();
        expect(lockFromShell()).toBe(0);
        stream.close();
    });

    it("needs an open channel", () => {
        const stream = new FileOutputStream(file);
        stream.close();
        expect(() => stream.getChannel().tryLock()).toThrow(ClosedChannelException);
        expect(() => stream.getChannel().position()).toThrow(ClosedChannelException);
        expect(() => stream.getChannel().position(-1)).toThrow(ClosedChannelException);
        expect(() => stream.getChannel().size()).toThrow(ClosedChannelException);
    });
});
