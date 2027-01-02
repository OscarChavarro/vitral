import {
    WidgetCatalog,
    WidgetModePanel,
    type RGBAImageUncompressed,
    type Widget,
    type WidgetCommand,
} from "@vitral/base";
import { HtmlActionEvent, type HtmlActionListener } from "./HtmlActionListener.js";
import { HtmlImageRenderer } from "./HtmlImageRenderer.js";

/** How the button of a command is shown. */
export interface HtmlCommandButtonStyle {
    readonly showIcon: boolean;
    readonly showText: boolean;
}

/**
A button that shows the state of its `WidgetCommand`: active, disabled with a reason, and shortcut. `update` shows the
state again when the command changed.

A disabled one can still have the focus, so that its reason can be read, and it sends nothing. The event that the
listener receives has the id of the command.
*/
export class HtmlCommandButton {
    private static readonly SVG = "http://www.w3.org/2000/svg";

    private readonly element: HTMLButtonElement;
    private shownIcon: RGBAImageUncompressed | null = null;
    private readonly image: HTMLImageElement | null = null;

    public constructor(
        private readonly command: WidgetCommand,
        listener: HtmlActionListener,
        style: HtmlCommandButtonStyle,
    ) {
        const button = document.createElement("button");
        this.element = button;
        button.type = "button";
        button.name = command.getId() ?? "";
        button.className = "vitral-command-button";
        const outline = command.getIconOutline();
        const hasIcon = style.showIcon && (outline !== null || command.getIcon() !== null);
        if (hasIcon && outline !== null) {
            button.appendChild(HtmlCommandButton.createOutline(outline));
        } else if (hasIcon) {
            this.image = document.createElement("img");
            this.image.alt = "";
            this.image.draggable = false;
            button.appendChild(this.image);
        }
        if (style.showText || !hasIcon) {
            const text = document.createElement("span");
            text.className = "vitral-command-button-text";
            text.textContent = command.getName() ?? "";
            button.appendChild(text);
        }
        button.addEventListener("click", (): void => {
            if (command.isEnabled()) {
                listener.actionPerformed(new HtmlActionEvent(button, 1, command.getId() ?? ""));
            }
        });
        this.update();
    }

    public getElement(): HTMLButtonElement {
        return this.element;
    }

    public update(): void {
        const { command, element } = this;
        const shortcut = command.getShortcut();
        const reason = command.getDisabledReason();
        const name = command.getName() ?? "";
        const brief = command.getBriefDescription();
        const title = [name + (shortcut === null ? "" : " (" + shortcut + ")"), brief, reason];
        element.title = title.filter((line) => line !== null && line !== "").join("\n");
        element.setAttribute("aria-label", name);
        element.setAttribute("aria-pressed", String(command.isActive()));
        element.setAttribute("aria-disabled", String(reason !== null));
        if (shortcut !== null) {
            element.setAttribute("aria-keyshortcuts", shortcut.replace("Ctrl", "Control"));
        }
        const icon = command.getIcon();
        if (this.image !== null && icon !== null && icon !== this.shownIcon) {
            this.image.src = HtmlImageRenderer.exportToDataUrl(icon);
            this.shownIcon = icon;
        }
    }

    private static createOutline(outline: string): SVGElement {
        const svg = document.createElementNS(HtmlCommandButton.SVG, "svg");
        svg.setAttribute("viewBox", "0 0 24 24");
        svg.setAttribute("aria-hidden", "true");
        const path = document.createElementNS(HtmlCommandButton.SVG, "path");
        path.setAttribute("d", outline);
        svg.appendChild(path);
        return svg;
    }
}

/** A row of `HtmlCommandButton`, from a button group of the GUI definition. */
export class HtmlCommandButtonGroup {
    private readonly element = document.createElement("div");
    private readonly buttons: HtmlCommandButton[] = [];

    public constructor(context: Widget, name: string, listener: HtmlActionListener) {
        const group = context.getButtonGroup(name);
        this.element.className = "vitral-command-group";
        this.element.setAttribute("role", "group");
        this.element.setAttribute("aria-label", context.getMessage(name));
        const style = { showIcon: group?.isShowIconsSet() ?? false, showText: group?.isShowTextSet() ?? false };
        for (const command of group?.getCommands() ?? []) {
            const button = new HtmlCommandButton(command, listener, style);
            this.buttons.push(button);
            this.element.appendChild(button.getElement());
        }
    }

    public getElement(): HTMLElement {
        return this.element;
    }

    public update(): void {
        this.buttons.forEach((button) => button.update());
    }
}

/**
A `WidgetCatalog`: its categories, the items of the page, and the buttons that turn the page. The choice of an item
goes to the listener, as any other command; the category and the page change only here.
*/
export class HtmlCatalogPanel {
    private readonly element = document.createElement("div");
    private readonly categories = document.createElement("div");
    private readonly items = document.createElement("div");
    private readonly pages = document.createElement("div");
    private readonly pageText = document.createElement("span");
    private readonly previous: HTMLButtonElement;
    private readonly next: HTMLButtonElement;
    private shownItems: readonly WidgetCommand[] = [];
    private buttons: HtmlCommandButton[] = [];

    public constructor(
        context: Widget,
        private readonly catalog: WidgetCatalog,
        private readonly listener: HtmlActionListener,
    ) {
        this.element.className = "vitral-catalog";
        this.categories.className = "vitral-catalog-categories";
        this.items.className = "vitral-catalog-items";
        this.pages.className = "vitral-catalog-pages";
        this.previous = this.createPageButton("\u2039", context.getMessage("Previous page"), -1);
        this.next = this.createPageButton("\u203a", context.getMessage("Next page"), 1);
        this.pages.append(this.previous, this.pageText, this.next);
        this.element.append(this.categories, this.items, this.pages);
        this.update();
    }

    public getElement(): HTMLElement {
        return this.element;
    }

    public update(): void {
        this.updateCategories();
        const items = this.catalog.getPageItems();
        const isSame = items.length === this.shownItems.length && items.every((item, i) => item === this.shownItems[i]);
        if (isSame) {
            this.buttons.forEach((button) => button.update());
        } else {
            this.shownItems = [...items];
            const style = { showIcon: true, showText: true };
            this.buttons = items.map((item) => new HtmlCommandButton(item, this.listener, style));
            this.items.replaceChildren(...this.buttons.map((button) => button.getElement()));
        }
        const count = this.catalog.getPageCount();
        this.pages.hidden = count === 1;
        this.pageText.textContent = this.catalog.getPage() + 1 + "/" + count;
        this.previous.disabled = this.catalog.getPage() === 0;
        this.next.disabled = this.catalog.getPage() === count - 1;
    }

    private updateCategories(): void {
        const categories = this.catalog.getCategories();
        // One category needs no button to be chosen
        this.categories.hidden = categories.length < 2;
        if (this.categories.childElementCount !== categories.length) {
            this.categories.replaceChildren(
                ...categories.map((category) => {
                    const button = document.createElement("button");
                    button.type = "button";
                    button.textContent = category.getName();
                    button.addEventListener("click", (): void => {
                        this.catalog.setCurrentCategory(category.getId());
                        this.update();
                    });
                    return button;
                }),
            );
        }
        categories.forEach((category, i) =>
            this.categories.children[i]!.setAttribute(
                "aria-pressed",
                String(category === this.catalog.getCurrentCategory()),
            ),
        );
    }

    private createPageButton(text: string, label: string, step: number): HTMLButtonElement {
        const button = document.createElement("button");
        button.type = "button";
        button.textContent = text;
        button.title = label;
        button.setAttribute("aria-label", label);
        button.addEventListener("click", (): void => {
            this.catalog.turnPage(step);
            this.update();
        });
        return button;
    }
}

/**
A `WidgetModePanel`: the buttons of its modes, and the content of the active one. They are two elements, as a bar can
have something between them. A click in a mode goes to the listener, which changes the mode and calls `update`.
*/
export class HtmlModePanel {
    private readonly modesElement = document.createElement("div");
    private readonly contentElement = document.createElement("div");
    private readonly modeButtons: HtmlCommandButton[];
    /** What each mode shows, by the id of its command */
    private readonly contents = new Map<string, (HtmlCommandButtonGroup | HtmlCatalogPanel)[]>();
    private shownMode: string | null = null;

    public constructor(
        context: Widget,
        private readonly panel: WidgetModePanel,
        listener: HtmlActionListener,
    ) {
        this.modesElement.className = "vitral-modes";
        this.contentElement.className = "vitral-mode-content";
        const style = { showIcon: true, showText: true };
        this.modeButtons = panel.getModes().map((mode) => new HtmlCommandButton(mode.getCommand(), listener, style));
        this.modesElement.append(...this.modeButtons.map((button) => button.getElement()));
        for (const mode of panel.getModes()) {
            const parts: (HtmlCommandButtonGroup | HtmlCatalogPanel)[] = mode
                .getButtonGroupNames()
                .map((name) => new HtmlCommandButtonGroup(context, name, listener));
            const catalog = mode.getCatalogName() === null ? null : context.getCatalog(mode.getCatalogName()!);
            if (catalog !== null) {
                parts.push(new HtmlCatalogPanel(context, catalog, listener));
            }
            this.contents.set(mode.getCommand().getId() ?? "", parts);
        }
        this.update();
    }

    public getModesElement(): HTMLElement {
        return this.modesElement;
    }

    public getContentElement(): HTMLElement {
        return this.contentElement;
    }

    public update(): void {
        this.modeButtons.forEach((button) => button.update());
        const mode = this.panel.getActiveMode()?.getCommand().getId() ?? null;
        const parts = this.contents.get(mode ?? "") ?? [];
        parts.forEach((part) => part.update());
        if (mode !== this.shownMode) {
            this.shownMode = mode;
            this.contentElement.replaceChildren(...parts.map((part) => part.getElement()));
        }
    }
}
