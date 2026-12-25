import type { Widget } from "./Widget.js";
import { WidgetMenuElement } from "./WidgetMenuElement.js";

export class WidgetMenu extends WidgetMenuElement {
    /// ARENA: nodes of the menu tree of the `Widget` that holds this menu; released with this object
    private readonly children: WidgetMenuElement[];
    private name: string | null;
    private mnemonic: string;
    private accelerator: string | null;

    /// BORROW: `cRef`: kept in attribute `contextRef`
    public constructor(cRef: Widget | null) {
        super();
        this.contextRef = cRef;
        this.children = [];
        this.name = null;
        this.mnemonic = "\0";
        this.accelerator = null;
    }

    public getChildren(): WidgetMenuElement[] {
        return this.children;
    }

    public setName(n: string | null): void {
        this.name = this.processSimplifiedName(n);
        this.mnemonic = this.processMnemonic(n);
        this.accelerator = this.processAccelerator(n);
    }

    /// ARENA: `iRef`: added to `children`; released with the widget that holds this menu
    public addChild(iRef: WidgetMenuElement): void {
        this.children.push(iRef);
    }

    public override toStringAtLevel(level: number): string {
        const leadingSpace = WidgetMenuElement.indentation(level);
        let msg = leadingSpace + 'Menu "' + this.name + '"\n';

        let i: number;

        for (i = 0; i < this.children.length; i++) {
            msg = msg + this.children[i]!.toStringAtLevel(level + 1);
        }

        return msg;
    }

    public override toString(): string {
        return this.toStringAtLevel(0);
    }

    public getName(): string | null {
        return this.name;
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
