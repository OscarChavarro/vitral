package vsdk.toolkit.gui.widget;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

class WidgetDialogTest
{
    private static WidgetDialog.Element element(String kind, String action,
                                                WidgetDialog.Element... children)
    {
        return new WidgetDialog.Element(kind, kind + "Id", kind + "Label",
            kind + "Binding", action, List.of(children));
    }

    @Test
    void given_newDialog_when_readingIt_then_isAnEmptyVerticalDialog()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();

        // Action / Assert
        assertThat(dialog.getOrientation()).isEqualTo(WidgetDialog.ORIENTATION_VERTICAL);
        assertThat(dialog.isCollapsable()).isFalse();
        assertThat(dialog.isModal()).isFalse();
        assertThat(dialog.getElements()).isEmpty();
        assertThat(dialog.getChildren()).isEmpty();
        assertThat(dialog.getPendingCommandNames()).isEmpty();
        assertThat(dialog.getPendingVariableNames()).isEmpty();
        assertThat(dialog.getPendingDialogNames()).isEmpty();
        assertThat(dialog.getPendingDialogRefNames()).isEmpty();
    }

    @Test
    void given_nestedElements_when_findingThemByAction_then_searchesInDepth()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();
        WidgetDialog.Element accept = element("button", "accept");
        WidgetDialog.Element browse = element("button", "browse");
        WidgetDialog.Element row = element("row", null, element("textInput", null), browse);
        dialog.addElement(element("column", null, row));
        dialog.addElement(accept);

        // Action / Assert
        assertThat(dialog.getElementByAction("browse")).isSameAs(browse);
        assertThat(dialog.getElementByAction("accept")).isSameAs(accept);
        assertThat(dialog.getElementByAction("cancel")).isNull();
        assertThat(dialog.getElements()).hasSize(2);
        assertThat(row.getKind()).isEqualTo("row");
        assertThat(row.getId()).isEqualTo("rowId");
        assertThat(row.getLabelKey()).isEqualTo("rowLabel");
        assertThat(row.getBinding()).isEqualTo("rowBinding");
        assertThat(row.getAction()).isNull();
        assertThat(row.getChildren()).hasSize(2).endsWith(browse);
    }

    @Test
    void given_elementsAndTheirChildren_when_changingTheLists_then_theyAreReadOnly()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();
        ArrayList<WidgetDialog.Element> children = new ArrayList<>();
        WidgetDialog.Element row = new WidgetDialog.Element("row", null, null, null,
            null, children);
        dialog.addElement(row);

        // Action
        // The element copies the list of its children
        children.add(element("button", "accept"));

        // Assert
        assertThat(row.getChildren()).isEmpty();
        assertThatThrownBy(() -> row.getChildren().add(row))
            .isInstanceOf(UnsupportedOperationException.class);
        assertThatThrownBy(() -> dialog.getElements().add(row))
            .isInstanceOf(UnsupportedOperationException.class);
    }

    @Test
    void given_dialogWithPendingNames_when_printingIt_then_listsThem()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();
        dialog.setId("IDD_OPTIONS");
        dialog.setName("Options");
        dialog.setTitleKey("IDS_OPTIONS");
        dialog.setModal(true);
        dialog.setCollapsable(true);
        dialog.setOrientation(WidgetDialog.ORIENTATION_HORIZONTAL);
        dialog.getPendingCommandNames().add("IDC_ACCEPT");
        dialog.getPendingDialogRefNames().add("IDD_COLORS");
        dialog.getPendingVariableNames().add("radius");

        // Action
        String text = dialog.toString();

        // Assert
        assertThat(dialog.getName()).isEqualTo("Options");
        assertThat(dialog.getTitleKey()).isEqualTo("IDS_OPTIONS");
        assertThat(dialog.isModal()).isTrue();
        assertThat(dialog.isCollapsable()).isTrue();
        assertThat(dialog.getOrientation()).isEqualTo(WidgetDialog.ORIENTATION_HORIZONTAL);
        assertThat(text).isEqualTo(
            "    DIALOG: IDD_OPTIONS\n" +
            "    Commandname: IDC_ACCEPT\n" +
            "    DialogRefNames: IDD_COLORS\n" +
            "    VariableNames: radius\n");
    }
}
