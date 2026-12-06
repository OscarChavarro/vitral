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
    @param definition a form dialog
    @return its text inputs and buttons, depth first in the order of the
    definition (the children of rows and columns in place of them)
    @throws IllegalArgumentException for an element of another kind
    ("Unsupported form element: " + kind)
    */
    public static List<WidgetDialog.Element> flattenFormElements(
        WidgetDialog definition)
    {
        ArrayList<WidgetDialog.Element> leaves =
            new ArrayList<WidgetDialog.Element>();

        for ( WidgetDialog.Element element : definition.getElements() ) {
            addFormElement(element, leaves);
        }
        return leaves;
    }

    private static void addFormElement(WidgetDialog.Element element,
                                       ArrayList<WidgetDialog.Element> leaves)
    {
        String kind = element.getKind();

        if ( KIND_TEXT_INPUT.equals(kind) || KIND_BUTTON.equals(kind) ) {
            leaves.add(element);
        }
        else if ( KIND_ROW.equals(kind) || KIND_COLUMN.equals(kind) ) {
            for ( WidgetDialog.Element child : element.getChildren() ) {
                addFormElement(child, leaves);
            }
        }
        else {
            throw new IllegalArgumentException(
                "Unsupported form element: " + kind);
        }
    }

    /**
    @param definition a file dialog
    @return the filters (`fileFilter` children of its top level
    `fileChooser` elements), in order
    */
    public static List<DialogFileFilter> collectFileFilters(
        WidgetDialog definition)
    {
        ArrayList<DialogFileFilter> filters = new ArrayList<DialogFileFilter>();

        for ( WidgetDialog.Element element : definition.getElements() ) {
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
