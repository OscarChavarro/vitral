import type { Widget } from "./Widget.js";
import { WidgetMenuElement } from "./WidgetMenuElement.js";

export class WidgetMenuItem extends WidgetMenuElement {
    private name: string | null;
    private commandName: string | null;
    private isSeparatorFlag: boolean;
    private isGrayedFlag = false;
    private isCheckableFlag = false;
    private isCheckedFlag = false;
    private mnemonic: string;
    private accelerator: string | null;

    public isSeparator(): boolean {
        return this.isSeparatorFlag;
    }

    /// BORROW: `cRef`: kept in attribute `contextRef`
    public constructor(cRef: Widget | null) {
        super();
        this.contextRef = cRef;
        this.name = null;
        this.commandName = null;
        this.isSeparatorFlag = false;
        this.mnemonic = "\0";
        this.accelerator = null;
    }

    public setName(n: string | null): void {
        this.name = this.processSimplifiedName(n);
        this.mnemonic = this.processMnemonic(n);
        this.accelerator = this.processAccelerator(n);
    }

    public getName(): string {
        if (this.name === null) return "No Name";
        return this.name;
    }

    public getCommandName(): string {
        if (this.commandName === null) return "IDC_NO_COMMAND";
        return this.commandName;
    }

    public setCommandName(a: string | null): void {
        this.commandName = a;
    }

    /**
    Applies a modifier of the item: CHECKED (a check box, marked), UNCHECKED
    (a check box, not marked), GRAYED (disabled), SEPARATOR, or else the name
    of its command.
    */
    public addModifier(m: string): void {
        if (m === "CHECKED") {
            this.isCheckableFlag = true;
            this.isCheckedFlag = true;
        } else if (m === "GRAYED") {
            this.isGrayedFlag = true;
        } else if (m === "UNCHECKED") {
            this.isCheckableFlag = true;
        } else if (m === "SEPARATOR") {
            this.isSeparatorFlag = true;
        } else {
            this.setCommandName(m);
        }
    }

    public isGrayed(): boolean {
        return this.isGrayedFlag;
    }

    public isCheckable(): boolean {
        return this.isCheckableFlag;
    }

    public isChecked(): boolean {
        return this.isCheckedFlag;
    }

    public override toStringAtLevel(level: number): string {
        const leadingSpace = WidgetMenuElement.indentation(level);
        let msg = leadingSpace + " - MenuItem ";

        if (this.isSeparatorFlag) {
            msg = msg + "--- SEPARATOR ---";
        } else {
            msg = msg + '"' + this.name + '"';
        }

        msg = msg + "\n";

        return msg;
    }

    public override toString(): string {
        return this.toStringAtLevel(0);
    }

    /**
    @return the accelerator of the name, as "Ctrl+O", or null if it has none
    */
    public getAccelerator(): string | null {
        return this.accelerator;
    }

    public getMnemonic(): string {
        return this.mnemonic;
    }
}
