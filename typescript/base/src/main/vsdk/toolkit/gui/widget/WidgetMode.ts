import type { WidgetCommand } from "./WidgetCommand.js";

/** A mode of a WidgetModePanel: the command that shows it, and the names of what it shows. */
export class WidgetMode {
    /// BORROW: command of the `Widget` context, which outlives this object
    private readonly commandRef: WidgetCommand;
    private readonly buttonGroupNames: readonly string[];
    private readonly catalogName: string | null;

    /// BORROW: `commandRef`: kept in attribute `commandRef`
    public constructor(commandRef: WidgetCommand, buttonGroupNames: readonly string[], catalogName: string | null) {
        this.commandRef = commandRef;
        this.buttonGroupNames = Object.freeze([...buttonGroupNames]);
        this.catalogName = catalogName;
    }

    /// BORROW (return): attribute `commandRef`
    public getCommand(): WidgetCommand {
        return this.commandRef;
    }

    public getButtonGroupNames(): readonly string[] {
        return this.buttonGroupNames;
    }

    /**
    @return the name of its WidgetCatalog, or null when it has none
    */
    public getCatalogName(): string | null {
        return this.catalogName;
    }
}
