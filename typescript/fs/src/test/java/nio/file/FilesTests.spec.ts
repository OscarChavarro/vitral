import { mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { describe, expect, it, onTestFinished } from "vitest";
import { IOException } from "@vitral/base/java/io/IOException";
import { File } from "../../../../main/java/io/File";
import { FileOutputStream } from "../../../../main/java/io/FileOutputStream";
import { Files } from "../../../../main/java/nio/file/Files";
import { Path } from "../../../../main/java/nio/file/Path";

// The expected values are the ones of the JDK 17 in Linux.

/** A new directory. The test deletes what it leaves in it; this is for the failed ones. */
function newDirectory(): string {
    const name = mkdtempSync(join(tmpdir(), "vitralFiles"));
    onTestFinished(() => rmSync(name, { recursive: true, force: true }));
    return name;
}

function touch(name: string): void {
    const os = new FileOutputStream(name);
    expect(os.getFD().valid()).toBe(true);
    os.close();
}

function deleteIfExists(name: string): boolean {
    return Files.deleteIfExists(new File(name).toPath());
}

describe("FilesTests", () => {
    it("pathNames", () => {
        const names: [string, string][] = [
            ["", ""],
            ["/", "/"],
            ["//", "/"],
            ["a", "a"],
            ["a/", "a"],
            ["a//b", "a/b"],
            ["/a//b///", "/a/b"],
            ["./a", "./a"],
            ["a/../b", "a/../b"],
        ];
        for (const [name, expected] of names) {
            expect(Path.of(name).toString()).toBe(expected);
            expect(new File(name).toPath().toString()).toBe(expected);
        }
    });

    it("deleteIfExists", () => {
        const dir = newDirectory();
        expect(deleteIfExists(dir + "/none")).toBe(false);
        touch(dir + "/f");
        expect(deleteIfExists(dir + "/f")).toBe(true);
        expect(new File(dir + "/f").exists()).toBe(false);
        expect(deleteIfExists(dir + "/f")).toBe(false);
        touch(dir + "/f");
        expect(deleteIfExists(dir + "/f/")).toBe(true);
        touch(dir + "/f");
        expect(() => deleteIfExists(dir + "/f/x")).toThrow(IOException);
        expect(() => deleteIfExists(dir)).toThrow(IOException);
        expect(() => deleteIfExists("")).toThrow(IOException);
        expect(deleteIfExists(dir + "/f")).toBe(true);
        expect(deleteIfExists(dir)).toBe(true);
        expect(new File(dir).exists()).toBe(false);
    });

    it("renameTo", () => {
        const dir = newDirectory();
        const f = new File(dir + "/f");
        const g = new File(dir + "/g");
        expect(f.renameTo(g)).toBe(false);
        touch(f.getPath().toString());
        expect(f.renameTo(g)).toBe(true);
        expect(f.exists()).toBe(false);
        expect(g.exists()).toBe(true);
        touch(f.getPath().toString());
        expect(g.renameTo(f)).toBe(true);
        expect(g.exists()).toBe(false);
        expect(f.renameTo(f)).toBe(true);
        expect(new File(dir + "/f/").renameTo(g)).toBe(true);
        expect(g.renameTo(new File(dir))).toBe(false);
        expect(g.renameTo(new File(""))).toBe(false);
        expect(new File("").renameTo(f)).toBe(false);
        expect(g.renameTo(new File(dir + "/none/g"))).toBe(false);
        expect(deleteIfExists(g.getPath().toString())).toBe(true);
        expect(deleteIfExists(dir)).toBe(true);
    });

    it("readString", () => {
        const dir = newDirectory();
        const name = dir + "/f";
        expect(() => Files.readString(Path.of(name))).toThrow(IOException);
        expect(() => Files.readString(Path.of(dir))).toThrow(IOException);
        expect(() => Files.readString(Path.of(""))).toThrow(IOException);
        touch(name);
        expect(Files.readString(Path.of(name))).toBe("");
        const os = new FileOutputStream(name);
        for (let i = 0; i < 5000; i++) {
            os.write(0x61 + (i % 26));
        }
        os.close();
        const text = Files.readString(Path.of(name));
        expect(text.length).toBe(5000);
        expect(text.charCodeAt(4999)).toBe(0x61 + (4999 % 26));
        expect(deleteIfExists(name)).toBe(true);
        expect(deleteIfExists(dir)).toBe(true);
    });
});
