import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";

/**
An option that names a file and can be given several times: each one adds a
file (`--overlay a.png --overlay b.png`), in the order given. The default is
the empty list. `--print-configuration` writes the option once per file.
With `takeFilesUntilNextOption`, each time takes also the files that follow
(`--overlay a.png b.png`), and they are written after one option.
*/
export class FileListOption extends CommandLineOption {
    private readonly files: string[] = [];
    private openEnded = false;

    public constructor(name: string, description: string) {
        super(name, 1, "FILE", description);
    }

    public takeFilesUntilNextOption(): void {
        this.openEnded = true;
    }

    public override isOpenEnded(): boolean {
        return this.openEnded;
    }

    /// BORROW: `valuesRef`: valid during the call
    protected override parseValues(valuesRef: readonly string[], _diagnostics: CommandLineDiagnostics): boolean {
        this.files.push(valuesRef[0] ?? "");
        return true;
    }

    public getValueListSize(): number {
        return this.files.length;
    }

    public getValueAt(index: number): string {
        return this.files[index] ?? "";
    }

    public override hasValue(): boolean {
        return this.files.length > 0;
    }

    public override appendDefaultValue(_out: StringBuilder): void {}

    public override appendCurrentValue(out: StringBuilder): void {
        out.append(this.files.join(" "));
    }

    public override getOccurrenceCount(): number {
        return this.getValueListSize();
    }

    public override appendOccurrence(index: number, out: StringBuilder): void {
        out.append(this.getValueAt(index));
    }

    public override appendHelpDetails(out: StringBuilder, indent: string, _markdown: boolean): void {
        out.append(indent);
        out.append(this.openEnded ? "Takes every file up to the next option.\n" : "Can be given several times.\n");
    }
}
