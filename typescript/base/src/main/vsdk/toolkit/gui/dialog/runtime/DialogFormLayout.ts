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
    @param definitionRef a form dialog
    @return its text inputs and buttons, depth first in the order of the
    definition (the children of rows and columns in place of them)
    @throws IllegalArgumentException for an element of another kind
    ("Unsupported form element: " + kind)
    */
    /// BORROW: `definitionRef`: valid during the call
    public static flattenFormElements(definitionRef: WidgetDialog): WidgetDialogElement[] {
        const leaves: WidgetDialogElement[] = [];

        for (const element of definitionRef.getElements()) {
            DialogFormLayout.addFormElement(element, leaves);
        }
        return leaves;
    }

    /// BORROW: `elementRef`: element of the dialog definition, added to `leaves`; valid while the definition lives
    private static addFormElement(elementRef: WidgetDialogElement, leaves: WidgetDialogElement[]): void {
        const kind: string = elementRef.getKind();

        if (DialogFormLayout.KIND_TEXT_INPUT === kind || DialogFormLayout.KIND_BUTTON === kind) {
            leaves.push(elementRef);
        } else if (DialogFormLayout.KIND_ROW === kind || DialogFormLayout.KIND_COLUMN === kind) {
            for (const child of elementRef.getChildren()) {
                DialogFormLayout.addFormElement(child, leaves);
            }
        } else {
            throw new IllegalArgumentException("Unsupported form element: " + kind);
        }
    }

    /**
    @param definitionRef a file dialog
    @return the filters (`fileFilter` children of its top level
    `fileChooser` elements), in order
    */
    /// BORROW: `definitionRef`: valid during the call
    public static collectFileFilters(definitionRef: WidgetDialog): DialogFileFilter[] {
        const filters: DialogFileFilter[] = [];

        for (const element of definitionRef.getElements()) {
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
