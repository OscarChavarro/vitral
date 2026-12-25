import type { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineChoice } from "./CommandLineChoice.js";
import { CommandLineChoiceTable } from "./CommandLineChoiceTable.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";

/**
An option whose value is a comma separated list of choices
(`--with lights,shadows`). The default is the empty list; a choice may not
appear twice. The values are the `value`s of the chosen choices, in the
order given.
*/
export class ChoiceListOption extends CommandLineOption {
    /// BORROW: static table of the program; must outlive this option
    private readonly choicesRef: readonly CommandLineChoice[];
    private values: number[] = [];

    /// BORROW: `choicesRef`: kept in attribute `choicesRef`
    public constructor(name: string, valueName: string, description: string, choicesRef: readonly CommandLineChoice[]) {
        super(name, 1, valueName, description);
        this.choicesRef = choicesRef;
    }

    private findChoice(name: string): number {
        for (let i = 0; i < this.choicesRef.length; i++) {
            if (name === this.choicesRef[i]?.getName()) {
                return i;
            }
        }
        return -1;
    }

    protected override parseValues(texts: readonly string[], diagnostics: CommandLineDiagnostics): boolean {
        const parsed: number[] = [];
        const text = texts[0] ?? "";
        let begin = 0;
        while (begin <= text.length) {
            let comma = text.indexOf(",", begin);
            if (comma < 0) {
                comma = text.length;
            }
            const name = text.substring(begin, comma);
            /// BORROW: element of `choicesRef`; valid in this function
            const choiceRef = this.choicesRef[this.findChoice(name)];
            if (choiceRef === undefined) {
                let problem = "'" + name + "' is not one of ";
                for (let i = 0; i < this.choicesRef.length; i++) {
                    if (i > 0) {
                        problem += ", ";
                    }
                    problem += this.choicesRef[i]?.getName() ?? "";
                }
                this.reportValueError(diagnostics, problem);
                return false;
            }
            if (parsed.includes(choiceRef.getValue())) {
                this.reportValueError(diagnostics, "'" + name + "' is given twice");
                return false;
            }
            parsed.push(choiceRef.getValue());
            begin = comma + 1;
        }
        this.values = parsed;
        return true;
    }

    public getValueListSize(): number {
        return this.values.length;
    }

    public getValueAt(index: number): number {
        return this.values[index] ?? 0;
    }

    public containsValue(choiceValue: number): boolean {
        return this.values.includes(choiceValue);
    }

    public override hasValue(): boolean {
        return this.values.length > 0;
    }

    public override appendDefaultValue(_out: StringBuilder): void {}

    public override appendCurrentValue(out: StringBuilder): void {
        for (let i = 0; i < this.values.length; i++) {
            if (i > 0) {
                out.append(",");
            }
            /// BORROW: element of `choicesRef`; valid in this function
            for (const choiceRef of this.choicesRef) {
                if (choiceRef.getValue() === this.values[i]) {
                    out.append(choiceRef.getName());
                    break;
                }
            }
        }
    }

    public override appendHelpDetails(out: StringBuilder, indent: string, markdown: boolean): void {
        CommandLineChoiceTable.append(out, indent, markdown, this.choicesRef);
    }
}
