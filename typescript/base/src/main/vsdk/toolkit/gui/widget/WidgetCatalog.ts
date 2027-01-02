import type { Widget } from "./Widget.js";
import type { WidgetCatalogCategory } from "./WidgetCatalogCategory.js";
import type { WidgetCommand } from "./WidgetCommand.js";
import { WidgetElement } from "./WidgetElement.js";

/**
Items to choose from, by categories and with pages. It has the state (the category, the page and the item that is
chosen) and its rules, without drawing.

Each item is a WidgetCommand: its name, its description and its image are the ones of the catalog, and the chosen one is
the active one.
*/
export class WidgetCatalog extends WidgetElement {
    private static readonly DEFAULT_PAGE_SIZE = 8;

    private name: string | null = null;
    /// OWN: part of this object
    private readonly categories: WidgetCatalogCategory[] = [];
    private pageSize = WidgetCatalog.DEFAULT_PAGE_SIZE;
    private categoryIndex = 0;
    private page = 0;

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

    public getPageSize(): number {
        return this.pageSize;
    }

    /**
    Changes how many items a page has, and goes to the page where the first one of before is
    @param size 1 or more; another value is taken as 1
    */
    public setPageSize(size: number): void {
        const first = this.page * this.pageSize;
        this.pageSize = Math.max(1, Math.trunc(size));
        this.page = Math.trunc(first / this.pageSize);
        this.fitPage();
    }

    public getCategories(): readonly WidgetCatalogCategory[] {
        return this.categories;
    }

    /// OWN: `category`: ownership passes to this catalog
    public addCategory(category: WidgetCatalogCategory): void {
        this.categories.push(category);
    }

    /// BORROW (return): element of `categories`, or null
    public getCategoryById(id: string): WidgetCatalogCategory | null {
        return this.categories.find((category) => category.getId() === id) ?? null;
    }

    /// BORROW (return): element of `categories`, or null when there is none
    public getCurrentCategory(): WidgetCatalogCategory | null {
        return this.categories[this.categoryIndex] ?? null;
    }

    /**
    Shows the first page of a category
    @return false, and no change, when there is no such category
    */
    public setCurrentCategory(id: string): boolean {
        const index = this.categories.findIndex((category) => category.getId() === id);
        if (index < 0) {
            return false;
        }
        this.categoryIndex = index;
        this.page = 0;
        return true;
    }

    /**
    @return the page that is shown, from 0
    */
    public getPage(): number {
        this.fitPage();
        return this.page;
    }

    /**
    @return pages of the current category, 1 at least
    */
    public getPageCount(): number {
        const count = this.getCurrentCategory()?.getItems().length ?? 0;
        return Math.max(1, Math.ceil(count / this.pageSize));
    }

    /**
    Goes some pages forward, or back with a negative number, until the first or the last one
    */
    public turnPage(count: number): void {
        this.page += Math.trunc(count);
        this.fitPage();
    }

    public getPageItems(): readonly WidgetCommand[] {
        const first = this.getPage() * this.pageSize;
        return (
            this.getCurrentCategory()
                ?.getItems()
                .slice(first, first + this.pageSize) ?? []
        );
    }

    /// BORROW (return): the chosen item, in any category, or null
    public getChosenItem(): WidgetCommand | null {
        return this.listItems().find((item) => item.isActive()) ?? null;
    }

    /**
    Chooses an item and shows its page
    @param id the one of the item, or null for none
    @return false, and no change, when there is no such item or it is disabled
    */
    public chooseItem(id: string | null): boolean {
        if (id === null) {
            this.listItems().forEach((item) => item.setActive(false));
            return true;
        }
        for (let i = 0; i < this.categories.length; i++) {
            const index = this.categories[i]!.getItems().findIndex((item) => item.getId() === id);
            if (index >= 0) {
                if (!this.categories[i]!.getItems()[index]!.isEnabled()) {
                    return false;
                }
                this.listItems().forEach((item) => item.setActive(item.getId() === id));
                this.categoryIndex = i;
                this.page = Math.trunc(index / this.pageSize);
                return true;
            }
        }
        return false;
    }

    private listItems(): WidgetCommand[] {
        return this.categories.flatMap((category) => [...category.getItems()]);
    }

    private fitPage(): void {
        this.page = Math.max(0, Math.min(this.page, this.getPageCount() - 1));
    }
}
