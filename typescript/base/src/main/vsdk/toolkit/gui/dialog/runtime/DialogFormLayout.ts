import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import { DialogFileFilter } from "../components/DialogFileFilter.js";
import type { WidgetDialog, WidgetDialogElement } from "../../widget/WidgetDialog.js";

/**
Port of `vsdk.toolkit.gui.dialog.runtime.DialogFormLayout`.

Form logic shared by the dialog hosts of the window systems (Swing, Xt,
GTK 4): which elements of a `WidgetDialog` become widgets, in which order,
and the file filters of its file choosers. A form shows its text inputs
(a label and a text field each) and its buttons; rows and columns only
group them.

Java's `WidgetDialog.Element` is `WidgetDialogElement` here, whose getters
are read only fields; its `List`s are arrays.
*/
export class DialogFormLayout {
    public static readonly KIND_TEXT_INPUT: string = "textInput";
    public static readonly KIND_BUTTON: string = "button";
    public static readonly KIND_ROW: string = "row";
    public static readonly KIND_COLUMN: string = "column";
    public static readonly KIND_FILE_CHOOSER: string = "fileChooser";
    public static readonly KIND_FILE_FILTER: string = "fileFilter";

    private constructor() {}

    /**
    @param definition a form dialog
    @return its text inputs and buttons, depth first in the order of the
    definition (the children of rows and columns in place of them)
    @throws IllegalArgumentException for an element of another kind
    ("Unsupported form element: " + kind)
    */
    public static flattenFormElements(definition: WidgetDialog): WidgetDialogElement[] {
        const leaves: WidgetDialogElement[] = [];

        for (const element of definition.getElements()) {
            DialogFormLayout.addFormElement(element, leaves);
        }
        return leaves;
    }

    private static addFormElement(element: WidgetDialogElement, leaves: WidgetDialogElement[]): void {
        const kind: string = element.getKind();

        if (DialogFormLayout.KIND_TEXT_INPUT === kind || DialogFormLayout.KIND_BUTTON === kind) {
            leaves.push(element);
        } else if (DialogFormLayout.KIND_ROW === kind || DialogFormLayout.KIND_COLUMN === kind) {
            for (const child of element.getChildren()) {
                DialogFormLayout.addFormElement(child, leaves);
            }
        } else {
            throw new IllegalArgumentException("Unsupported form element: " + kind);
        }
    }

    /**
    @param definition a file dialog
    @return the filters (`fileFilter` children of its top level
    `fileChooser` elements), in order
    */
    public static collectFileFilters(definition: WidgetDialog): DialogFileFilter[] {
        const filters: DialogFileFilter[] = [];

        for (const element of definition.getElements()) {
            if (DialogFormLayout.KIND_FILE_CHOOSER !== element.getKind()) {
                continue;
            }
            for (const filter of element.getChildren()) {
                if (DialogFormLayout.KIND_FILE_FILTER === filter.getKind()) {
                    filters.push(new DialogFileFilter(filter.getBinding()!, filter.getLabelKey()!));
                }
            }
        }
        return filters;
    }
}
