import type { WidgetCommand } from "./WidgetCommand.js";

/** A category of a WidgetCatalog, with its items in order. */
export class WidgetCatalogCategory {
    private readonly id: string;
    private readonly name: string;
    /// BORROW: commands of the `Widget` context, which outlives this object
    private readonly items: WidgetCommand[] = [];

    public constructor(id: string, name: string) {
        this.id = id;
        this.name = name;
    }

    public getId(): string {
        return this.id;
    }

    public getName(): string {
        return this.name;
    }

    public getItems(): readonly WidgetCommand[] {
        return this.items;
    }

    /// BORROW: `itemRef`: kept in `items`
    public addItem(itemRef: WidgetCommand): void {
        this.items.push(itemRef);
    }

    public clear(): void {
        this.items.length = 0;
    }
}
