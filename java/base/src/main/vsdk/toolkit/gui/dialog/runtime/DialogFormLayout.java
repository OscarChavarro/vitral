package vsdk.toolkit.gui.dialog.runtime;

// Java basic classes
import java.util.ArrayList;
import java.util.List;

// VSDK classes
import vsdk.toolkit.gui.dialog.components.DialogFileFilter;
import vsdk.toolkit.gui.widget.WidgetDialog;

/**
Form logic shared by the dialog hosts of the window systems (Swing, Xt,
GTK 4): which elements of a `WidgetDialog` become widgets, in which order,
and the file filters of its file choosers. A form shows its text inputs
(a label and a text field each) and its buttons; rows and columns only
group them.
*/
public final class DialogFormLayout
{
    public static final String KIND_TEXT_INPUT = "textInput";
    public static final String KIND_BUTTON = "button";
    public static final String KIND_ROW = "row";
    public static final String KIND_COLUMN = "column";
    public static final String KIND_FILE_CHOOSER = "fileChooser";
    public static final String KIND_FILE_FILTER = "fileFilter";

    private DialogFormLayout()
    {
    }

    /**
    @param definitionRef a form dialog
    @return its text inputs and buttons, depth first in the order of the
    definition (the children of rows and columns in place of them)
    @throws IllegalArgumentException for an element of another kind
    ("Unsupported form element: " + kind)
    */
    /// BORROW: `definitionRef`: valid during the call.
    public static List<WidgetDialog.Element> flattenFormElements(
        WidgetDialog definitionRef)
    {
        ArrayList<WidgetDialog.Element> leaves =
            new ArrayList<WidgetDialog.Element>();

        /// BORROW: element of the list of `definition.getElements`; valid in this loop.
        for ( WidgetDialog.Element elementRef : definitionRef.getElements() ) {
            addFormElement(elementRef, leaves);
        }
        return leaves;
    }

    /// BORROW: `elementRef`: element of the dialog definition, added to `leaves`; valid while the
    /// definition lives.
    private static void addFormElement(WidgetDialog.Element elementRef,
                                       ArrayList<WidgetDialog.Element> leaves)
    {
        String kind = elementRef.getKind();

        if ( KIND_TEXT_INPUT.equals(kind) || KIND_BUTTON.equals(kind) ) {
            leaves.add(elementRef);
        }
        else if ( KIND_ROW.equals(kind) || KIND_COLUMN.equals(kind) ) {
            /// BORROW: element of the list of `element.getChildren`; valid in this loop.
            for ( WidgetDialog.Element childRef : elementRef.getChildren() ) {
                addFormElement(childRef, leaves);
            }
        }
        else {
            throw new IllegalArgumentException(
                "Unsupported form element: " + kind);
        }
    }

    /**
    @param definitionRef a file dialog
    @return the filters (`fileFilter` children of its top level
    `fileChooser` elements), in order
    */
    /// BORROW: `definitionRef`: valid during the call.
    public static List<DialogFileFilter> collectFileFilters(
        WidgetDialog definitionRef)
    {
        ArrayList<DialogFileFilter> filters = new ArrayList<DialogFileFilter>();

        for ( WidgetDialog.Element element : definitionRef.getElements() ) {
            if ( !KIND_FILE_CHOOSER.equals(element.getKind()) ) {
                continue;
            }
            for ( WidgetDialog.Element filter : element.getChildren() ) {
                if ( KIND_FILE_FILTER.equals(filter.getKind()) ) {
                    filters.add(new DialogFileFilter(filter.getBinding(),
                        filter.getLabelKey()));
                }
            }
        }
        return filters;
    }
}
