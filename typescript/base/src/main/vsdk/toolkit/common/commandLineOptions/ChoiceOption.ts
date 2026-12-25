import { StringBuilder } from "../../../../java/lang/StringBuilder.js";
import type { CommandLineChoice } from "./CommandLineChoice.js";
import { CommandLineChoiceTable } from "./CommandLineChoiceTable.js";
import type { CommandLineDiagnostics } from "./CommandLineDiagnostics.js";
import { CommandLineOption } from "./CommandLineOption.js";

/**
An option whose value is one of a table of choices, matched exactly. The
value is the `value` of the chosen `CommandLineChoice`.
*/
export class ChoiceOption extends CommandLineOption {
    /// BORROW: static table of the program; must outlive this option
    private readonly choicesRef: readonly CommandLineChoice[];
    private readonly defaultValue: number;
    private value: number;

    /**
    @param choicesRef table of choices, which must outlive the option (a static
    table)
    @param defaultValue the `value` of one of the choices
    */
    /// BORROW: `choicesRef`: kept in attribute `choicesRef`
    public constructor(
        name: string,
        valueName: string,
        description: string,
        choicesRef: readonly CommandLineChoice[],
        defaultValue: number,
    ) {
        super(name, 1, valueName, description);
        this.choicesRef = choicesRef;
        this.defaultValue = defaultValue;
        this.value = defaultValue;
    }

    /**
    @return the index of the choice called `name`, or -1
    */
    public findChoice(name: string): number {
        for (let i = 0; i < this.choicesRef.length; i++) {
            if (name === this.choicesRef[i]?.getName()) {
                return i;
            }
        }
        return -1;
    }

    /**
    Appends the names of the choices separated by ", "
    */
    public appendChoiceNames(out: StringBuilder): void {
        for (let i = 0; i < this.choicesRef.length; i++) {
            if (i > 0) {
                out.append(", ");
            }
            out.append(this.choicesRef[i]?.getName() ?? "");
        }
    }

    /// BORROW: `valuesRef`: valid during the call
    protected override parseValues(valuesRef: readonly string[], diagnostics: CommandLineDiagnostics): boolean {
        const text = valuesRef[0] ?? "";
        const index = this.findChoice(text);
        /// BORROW: element of `choicesRef`; valid in this function
        const choiceRef = this.choicesRef[index];
        if (choiceRef === undefined) {
            const problem = new StringBuilder();
            problem.append("'" + text + "' is not one of ");
            this.appendChoiceNames(problem);
            this.reportValueError(diagnostics, problem.toString());
            return false;
        }
        this.value = choiceRef.getValue();
        return true;
    }

    public getValue(): number {
        return this.value;
    }

    public getDefaultValue(): number {
        return this.defaultValue;
    }

    public getChoiceCount(): number {
        return this.choicesRef.length;
    }

    public getChoice(index: number): CommandLineChoice | undefined {
        return this.choicesRef[index];
    }

    /**
    @return the name of the choice with the given value, or null
    */
    public getChoiceName(choiceValue: number): string | null {
        /// BORROW: element of `choicesRef`; valid in this function
        for (const choiceRef of this.choicesRef) {
            if (choiceRef.getValue() === choiceValue) {
                return choiceRef.getName();
            }
        }
        return null;
    }

    public override appendDefaultValue(out: StringBuilder): void {
        const name = this.getChoiceName(this.defaultValue);
        if (name !== null) {
            out.append(name);
        }
    }

    public override appendCurrentValue(out: StringBuilder): void {
        const name = this.getChoiceName(this.value);
        if (name !== null) {
            out.append(name);
        }
    }

    /**
    One line per choice: its name, padded to the longest name, and its
    description
    */
    public override appendHelpDetails(out: StringBuilder, indent: string, markdown: boolean): void {
        CommandLineChoiceTable.append(out, indent, markdown, this.choicesRef);
    }

    public override checkDeclaration(): string {
        if (this.getChoiceName(this.defaultValue) === null) {
            return "default value is not one of the choices";
        }
        for (let i = 0; i < this.choicesRef.length; i++) {
            for (let j = i + 1; j < this.choicesRef.length; j++) {
                if (this.choicesRef[i]?.getName() === this.choicesRef[j]?.getName()) {
                    return "choice '" + (this.choicesRef[i]?.getName() ?? "") + "' declared twice";
                }
            }
        }
        return "";
    }
}
