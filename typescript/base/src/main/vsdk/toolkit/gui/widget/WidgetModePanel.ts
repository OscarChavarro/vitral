import type { Widget } from "./Widget.js";
import type { WidgetCommand } from "./WidgetCommand.js";
import { WidgetElement } from "./WidgetElement.js";
import { WidgetMode } from "./WidgetMode.js";

/**
A group of modes where one is active, each one with its own content: button groups and a catalog. The active mode is
the one whose command is active, so there is one state and not two.
*/
export class WidgetModePanel extends WidgetElement {
    private name: string | null = null;
    /// OWN: part of this object
    private readonly modes: WidgetMode[] = [];
    private activeIndex = -1;

    /// BORROW: `parentRef`: kept in attribute `contextRef`
    public constructor(parentRef: Widget) {
        super();
        this.contextRef = parentRef;
    }

    public getName(): string | null {
        return this.name;
    }

    public setName(newName: string | null): void {
        this.name = newName;
    }

    public getModes(): readonly WidgetMode[] {
        return this.modes;
    }

    /**
    Adds a mode; the first one that is enabled is the active one. Nothing is added when the context has no such command.
    */
    public addModeByName(commandName: string, buttonGroupNames: readonly string[], catalogName: string | null): void {
        /// BORROW: result of `Widget.getCommandByName`; valid in this function
        const commandRef: WidgetCommand | null =
            this.contextRef === null ? null : this.contextRef.getCommandByName(commandName);

        if (commandRef === null) {
            return;
        }
        this.modes.push(new WidgetMode(commandRef, buttonGroupNames, catalogName));
        if (this.activeIndex < 0 && commandRef.isEnabled()) {
            this.setActiveMode(commandName);
        }
    }

    /// BORROW (return): element of `modes`, or null when there is no enabled mode
    public getActiveMode(): WidgetMode | null {
        return this.modes[this.activeIndex] ?? null;
    }

    /**
    @param commandName id of the command of the mode
    @return false, and no change, when there is no such mode or it is disabled
    */
    public setActiveMode(commandName: string): boolean {
        const index = this.modes.findIndex((mode) => mode.getCommand().getId() === commandName);
        if (index < 0 || !this.modes[index]!.getCommand().isEnabled()) {
            return false;
        }
        this.activeIndex = index;
        this.modes.forEach((mode, i) => mode.getCommand().setActive(i === index));
        return true;
    }
}
