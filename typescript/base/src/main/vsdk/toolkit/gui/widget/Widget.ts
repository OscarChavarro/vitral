import { PresentationElement } from "../PresentationElement.js";
import type { WidgetVariable } from "./variable/WidgetVariable.js";
import type { WidgetButtonGroup } from "./WidgetButtonGroup.js";
import type { WidgetCatalog } from "./WidgetCatalog.js";
import type { WidgetCommand } from "./WidgetCommand.js";
import type { WidgetDialog } from "./WidgetDialog.js";
import type { WidgetMenu } from "./WidgetMenu.js";
import type { WidgetModePanel } from "./WidgetModePanel.js";

/**
In order to understand this class, the following concepts must be taken into
account: - WidgetVariable - WidgetCommand - Reflection (introspection) design
pattern - Menubars, buttons bars, and other are based upon WidgetCommands -
Dialogs are based upon WidgetVariables and WidgetCommands - Dialogs and menus are
hierarchical
*/
export class Widget extends PresentationElement {
    // Basic / fundamental / atomic elements

    /// ARENA: elements of this widget, which holds them until its end
    private readonly commandList: WidgetCommand[];
    /// ARENA: elements of this widget, which holds them until its end
    private readonly variableList: WidgetVariable[];
    private readonly messagesTable: Map<string, string>;
    // Composite elements
    /// ARENA: menu bar of this widget, which holds it until its end or until it is replaced; or null
    private menubarRef: WidgetMenu | null;
    /// ARENA: elements of this widget, which holds them until its end; they can also be children of another menu
    private readonly popupMenuList: WidgetMenu[];
    /// ARENA: elements of this widget, which holds them until its end
    private readonly buttonGroupList: WidgetButtonGroup[];
    /// ARENA: elements of this widget, which holds them until its end; they can also be children of another dialog
    private dialogList: WidgetDialog[];

    /// ARENA: elements of this widget, which holds them until its end
    private readonly catalogList: WidgetCatalog[];
    /// ARENA: elements of this widget, which holds them until its end
    private readonly modePanelList: WidgetModePanel[];

    public getDialogList(): WidgetDialog[] {
        return this.dialogList;
    }

    public setDialogList(dialogList: WidgetDialog[]): void {
        this.dialogList = dialogList;
    }

    public constructor() {
        super();
        this.menubarRef = null;
        this.popupMenuList = [];
        this.commandList = [];
        this.buttonGroupList = [];
        this.messagesTable = new Map<string, string>();
        /*
         * TODO variableList should be hashMap
         */
        this.variableList = [];
        this.dialogList = [];
        this.catalogList = [];
        this.modePanelList = [];
    }

    public addMessage(id: string, message: string): void {
        this.messagesTable.set(id, message);
    }

    public getMessage(id: string): string {
        const msg: string | undefined = this.messagesTable.get(id);

        if (msg === undefined) {
            return id;
        }
        return msg;
    }

    /// OWN: `m`: ownership passes to this widget, which holds it until its end or until it is replaced
    public setMenubar(m: WidgetMenu | null): void {
        this.menubarRef = m;
    }

    /// BORROW (return): attribute `menubarRef`
    public getMenubar(): WidgetMenu | null {
        return this.menubarRef;
    }

    /// BORROW (return): command of `commandList`, or null; owned by this widget
    public getCommandByName(name: string): WidgetCommand | null {
        /// BORROW: `candidateRef`; valid in this function
        let commandRef: WidgetCommand | null = null;
        /// BORROW: element of `commandList`; valid in this function
        let candidateRef: WidgetCommand;
        let i: number;

        for (i = 0; i < this.commandList.length; i++) {
            candidateRef = this.commandList[i]!;
            if (candidateRef.getId() === name) {
                commandRef = candidateRef;
                break;
            }
        }
        return commandRef;
    }

    /// BORROW (return): group of `buttonGroupList`, or null; owned by this widget
    public getButtonGroup(name: string | null): WidgetButtonGroup | null {
        if (name === null) {
            return null;
        }

        /// BORROW: `candidateRef`; valid in this function
        let groupRef: WidgetButtonGroup | null = null;
        /// BORROW: element of `buttonGroupList`; valid in this function
        let candidateRef: WidgetButtonGroup;
        let i: number;

        for (i = 0; i < this.buttonGroupList.length; i++) {
            candidateRef = this.buttonGroupList[i]!;
            if (candidateRef.getName() === name) {
                groupRef = candidateRef;
                break;
            }
        }
        return groupRef;
    }

    /// BORROW (return): menu of `popupMenuList`, or null; owned by this widget
    public getPopup(name: string | null): WidgetMenu | null {
        /// BORROW: `candidateRef`; valid in this function
        let menuRef: WidgetMenu | null = null;
        /// BORROW: element of `popupMenuList`; valid in this function
        let candidateRef: WidgetMenu;

        let i: number;
        for (i = 0; i < this.popupMenuList.length; i++) {
            candidateRef = this.popupMenuList[i]!;
            if (candidateRef.getName() === name) {
                menuRef = candidateRef;
                break;
            }
        }
        return menuRef;
    }

    /// OWN: `p`: ownership passes to this widget; released with it
    public addPopupMenu(p: WidgetMenu): void {
        this.popupMenuList.push(p);
    }

    /// OWN: `c`: ownership passes to this widget; released with it
    public addCommand(c: WidgetCommand): void {
        this.commandList.push(c);
    }

    /// OWN: `b`: ownership passes to this widget; released with it
    public addButtonGroup(b: WidgetButtonGroup): void {
        this.buttonGroupList.push(b);
    }

    /// OWN: `dialog`: ownership passes to this widget; released with it
    public addDialog(dialog: WidgetDialog): void {
        this.dialogList.push(dialog);
    }

    public getCommandList(): readonly WidgetCommand[] {
        return this.commandList;
    }

    /// OWN: `catalog`: ownership passes to this widget; released with it
    public addCatalog(catalog: WidgetCatalog): void {
        this.catalogList.push(catalog);
    }

    /// BORROW (return): catalog of `catalogList`, or null; owned by this widget
    public getCatalog(name: string): WidgetCatalog | null {
        return this.catalogList.find((catalog) => catalog.getName() === name) ?? null;
    }

    /// OWN: `panel`: ownership passes to this widget; released with it
    public addModePanel(panel: WidgetModePanel): void {
        this.modePanelList.push(panel);
    }

    /// BORROW (return): panel of `modePanelList`, or null; owned by this widget
    public getModePanel(name: string): WidgetModePanel | null {
        return this.modePanelList.find((panel) => panel.getName() === name) ?? null;
    }

    /** Returns a dialog definition by its stable, shared identifier. */
    /// BORROW (return): dialog of `dialogList`, or null; owned by this widget
    public getDialogById(id: string): WidgetDialog | null {
        /// BORROW: element of `dialogList`; valid in this function
        for (const dialogRef of this.dialogList) {
            if (dialogRef.getId() === id) {
                return dialogRef;
            }
        }
        return null;
    }

    /// OWN: `variable`: ownership passes to this widget; released with it
    public addVariable(variable: WidgetVariable): void {
        this.variableList.push(variable);
    }

    /// BORROW (return): variable of `variableList`, or null; owned by this widget
    public getVariableByName(name: string): WidgetVariable | null {
        let i: number;
        for (i = 0; i < this.variableList.length; i++) {
            if (this.variableList[i]!.getName() === name) {
                return this.variableList[i]!;
            }
        }
        return null;
    }

    public override toString(): string {
        let msg = "= Widget report =========================================================\n";
        msg =
            msg +
            "Widget cache structure contains " +
            this.popupMenuList.length +
            " popup submenu structures registered\n";
        msg = msg + "Widget cache structure contains " + this.commandList.length + " commands registered\n";

        let i: number;
        /// BORROW: element of `commandList`; valid in this function
        let commandRef: WidgetCommand;
        for (i = 0; i < this.commandList.length; i++) {
            commandRef = this.commandList[i]!;
            msg = msg + commandRef.toString();
        }

        if (this.menubarRef === null) {
            msg = msg + "There is NO menubar!";
        } else {
            msg = msg + 'There is a menubar active, called "' + this.menubarRef.getName() + '"\n';
            msg = msg + "Dumping menubar tree structure...\n";
            msg = msg + this.menubarRef.toString();
        }

        /**
         * TODO print lists of WidgetDialogs and variables pending
         */

        //-----------------------------------------------------------------------------------
        /// BORROW: element of `dialogList`; valid in this function
        let dialogRef: WidgetDialog;
        for (i = 0; i < this.dialogList.length; i++) {
            dialogRef = this.dialogList[i]!;
            msg = msg + dialogRef.toString();
        }

        /// BORROW: element of `variableList`; valid in this function
        let variableRef: WidgetVariable;
        for (i = 0; i < this.variableList.length; i++) {
            variableRef = this.variableList[i]!;
            msg = msg + variableRef.toString();
        }
        //-----------------------------------------------------------------------------------
        msg = msg + "===========================================================================\n";

        return msg;
    }
}
