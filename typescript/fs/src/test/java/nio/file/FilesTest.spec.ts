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

describe("FilesTest", () => {
    it("pathNames", () => {
        // 1. Arrange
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
            // Action
            const path = Path.of(name);

            // Assert
            expect(path.toString()).toBe(expected);
            expect(new File(name).toPath().toString()).toBe(expected);
        }
    });

    it("deleteIfExists", () => {
        // 1. Arrange
        const dir = newDirectory();

        // Action
        const isFirstDeleted = deleteIfExists(dir + "/none");

        // Assert
        expect(isFirstDeleted).toBe(false);

        // 1. Arrange
        touch(dir + "/f");

        // Action
        const isSecondDeleted = deleteIfExists(dir + "/f");
        const isLeft = new File(dir + "/f").exists();
        const isThirdDeleted = deleteIfExists(dir + "/f");

        // Assert
        expect(isSecondDeleted).toBe(true);
        expect(isLeft).toBe(false);
        expect(isThirdDeleted).toBe(false);

        // 1. Arrange
        touch(dir + "/f");

        // Action
        const isFourthDeleted = deleteIfExists(dir + "/f/");

        // Assert
        expect(isFourthDeleted).toBe(true);

        // 1. Arrange
        touch(dir + "/f");

        // Action / Assert
        expect(() => deleteIfExists(dir + "/f/x")).toThrow(IOException);

        expect(() => deleteIfExists(dir)).toThrow(IOException);

        expect(() => deleteIfExists("")).toThrow(IOException);

        // Action
        const isFifthDeleted = deleteIfExists(dir + "/f");
        const isDirDeleted = deleteIfExists(dir);

        // Assert
        expect(isFifthDeleted).toBe(true);
        expect(isDirDeleted).toBe(true);
        expect(new File(dir).exists()).toBe(false);
    });

    it("renameTo", () => {
        // 1. Arrange
        const dir = newDirectory();
        const f = new File(dir + "/f");
        const g = new File(dir + "/g");

        // Action
        const isFirstRenamed = f.renameTo(g);

        // Assert
        expect(isFirstRenamed).toBe(false);

        // 1. Arrange
        touch(f.getPath().toString());

        // Action
        const isSecondRenamed = f.renameTo(g);

        // Assert
        expect(isSecondRenamed).toBe(true);
        expect(f.exists()).toBe(false);
        expect(g.exists()).toBe(true);

        // 1. Arrange
        touch(f.getPath().toString());

        // Action
        const isThirdRenamed = g.renameTo(f);
        const isFourthRenamed = f.renameTo(f);

        // Assert
        expect(isThirdRenamed).toBe(true);
        expect(g.exists()).toBe(false);
        expect(isFourthRenamed).toBe(true);

        // Action
        const isFifthRenamed = new File(dir + "/f/").renameTo(g);
        const isSixthRenamed = g.renameTo(new File(dir));
        const isSeventhRenamed = g.renameTo(new File(""));
        const isEighthRenamed = new File("").renameTo(f);
        const isNinthRenamed = g.renameTo(new File(dir + "/none/g"));
        const isFirstDeleted = deleteIfExists(g.getPath().toString());
        const isDirDeleted = deleteIfExists(dir);

        // Assert
        expect(isFifthRenamed).toBe(true);
        expect(isSixthRenamed).toBe(false);
        expect(isSeventhRenamed).toBe(false);
        expect(isEighthRenamed).toBe(false);
        expect(isNinthRenamed).toBe(false);
        expect(isFirstDeleted).toBe(true);
        expect(isDirDeleted).toBe(true);
    });

    it("readString", () => {
        // 1. Arrange
        const dir = newDirectory();
        const name = dir + "/f";

        // Action / Assert
        expect(() => Files.readString(Path.of(name))).toThrow(IOException);

        expect(() => Files.readString(Path.of(dir))).toThrow(IOException);

        expect(() => Files.readString(Path.of(""))).toThrow(IOException);

        touch(name);

        // Action
        const actualText = Files.readString(Path.of(name));
        const os = new FileOutputStream(name);
        for (let i = 0; i < 5000; i++) {
            os.write(0x61 + (i % 26));
        }
        os.close();
        const text = Files.readString(Path.of(name));
        const isNameDeleted = deleteIfExists(name);
        const isDirDeleted = deleteIfExists(dir);

        // Assert
        expect(actualText).toBe("");
        expect(text.length).toBe(5000);
        expect(text.charCodeAt(4999)).toBe(0x61 + (4999 % 26));
        expect(isNameDeleted).toBe(true);
        expect(isDirDeleted).toBe(true);
    });
});
