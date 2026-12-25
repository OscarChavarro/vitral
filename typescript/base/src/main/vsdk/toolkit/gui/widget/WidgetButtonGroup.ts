import type { Widget } from "./Widget.js";
import type { WidgetCommand } from "./WidgetCommand.js";
import { WidgetElement } from "./WidgetElement.js";

export class WidgetButtonGroup extends WidgetElement {
    /// BORROW: commands of the `Widget` context; released with this object
    private readonly commands: WidgetCommand[];
    private name: string | null = null;

    private showText = false;
    private showIcons = false;
    private showTitle = false;
    private direction = 0;

    public static readonly HORIZONTAL = 1;
    public static readonly VERTICAL = 2;

    /// BORROW: `parentRef`: kept in attribute `contextRef`
    public constructor(parentRef: Widget) {
        super();
        this.commands = [];
        this.contextRef = parentRef;
    }

    public setShowText(f: boolean): void {
        this.showText = f;
    }

    public setShowIcons(f: boolean): void {
        this.showIcons = f;
    }

    public setTitle(f: boolean): void {
        this.showTitle = f;
    }

    public setDirection(d: number): void {
        this.direction = d;
    }

    public getDirection(): number {
        return this.direction;
    }

    public isShowTextSet(): boolean {
        return this.showText;
    }

    public isShowIconsSet(): boolean {
        return this.showIcons;
    }

    public isShowTitleSet(): boolean {
        return this.showTitle;
    }

    public getCommands(): WidgetCommand[] {
        return this.commands;
    }

    public setName(n: string | null): void {
        this.name = n;
    }

    public getName(): string | null {
        return this.name;
    }

    public addCommandByName(commandName: string): void {
        /// BORROW: result of `Widget.getCommandByName`; valid in this function
        const commandRef: WidgetCommand | null =
            this.contextRef === null ? null : this.contextRef.getCommandByName(commandName);

        if (commandRef !== null) {
            this.commands.push(commandRef);
        }
    }
}
