package vsdk.toolkit.gui.dialog.runtime;

import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.dialog.components.DialogFileFilter;
import vsdk.toolkit.gui.widget.WidgetDialog;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
Exercises the form logic shared by the dialog hosts.
*/
class DialogFormLayoutTest
{
    private static WidgetDialog.Element element(String kind, String id,
                                                WidgetDialog.Element... children)
    {
        return new WidgetDialog.Element(kind, id, id + "Label", id + "Binding",
            id + "Action", List.of(children));
    }

    @Test
    void given_nestedRowsAndColumns_when_flattened_then_inputsAndButtonsInOrder()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();
        dialog.addElement(element("column", "c",
            element("textInput", "name"),
            element("row", "r", element("button", "ok"),
                element("button", "cancel"))));
        dialog.addElement(element("textInput", "path"));

        // Action
        List<WidgetDialog.Element> leaves =
            DialogFormLayout.flattenFormElements(dialog);

        // Assert
        assertThat(leaves).extracting(WidgetDialog.Element::getId)
            .containsExactly("name", "ok", "cancel", "path");
    }

    @Test
    void given_unsupportedElement_when_flattened_then_throws()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();
        dialog.addElement(element("row", "r", element("slider", "s")));

        // Action / Assert
        assertThatThrownBy(() -> DialogFormLayout.flattenFormElements(dialog))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessage("Unsupported form element: slider");
    }

    @Test
    void given_fileChoosers_when_filtersCollected_then_onlyTheirFileFilters()
    {
        // 1. Arrange
        WidgetDialog dialog = new WidgetDialog();
        dialog.addElement(element("fileChooser", "open",
            new WidgetDialog.Element("fileFilter", "f1", "Images", "png", null,
                List.of()),
            element("label", "ignored"),
            new WidgetDialog.Element("fileFilter", "f2", "Scenes", "json", null,
                List.of())));
        dialog.addElement(element("fileFilter", "outside"));

        // Action
        List<DialogFileFilter> filters = DialogFormLayout.collectFileFilters(dialog);

        // Assert
        assertThat(filters).hasSize(2);
        assertThat(filters.get(0).description()).isEqualTo("Images (*.png)");
        assertThat(filters.get(1).accepts("scene.json", false)).isTrue();
        assertThat(filters.get(1).accepts("scene.png", false)).isFalse();
    }
}
