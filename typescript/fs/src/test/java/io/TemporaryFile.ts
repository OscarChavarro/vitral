import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { onTestFinished } from "vitest";

/** An empty file that is deleted when the test ends. */
export class TemporaryFile {
    private readonly path: string;

    public constructor() {
        const folder = mkdtempSync(join(tmpdir(), "vitralTest"));
        this.path = join(folder, "file");
        writeFileSync(this.path, "");
        onTestFinished(() => rmSync(folder, { recursive: true, force: true }));
    }

    public name(): string {
        return this.path;
    }

    public write(bytes: Uint8Array): void {
        writeFileSync(this.path, bytes);
    }
}
