package vsdk.toolkit.io.gui;

import java.io.ByteArrayInputStream;
import java.io.FileInputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.widget.Widget;
import vsdk.toolkit.gui.widget.WidgetDialog;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
The dialog definitions shared by every port (`etc/gui/dialogs.json`), and the
errors of invalid ones, which name the path of the wrong node.
*/
class DialogPersistenceTest
{
    private static InputStream text(String json)
    {
        return new ByteArrayInputStream(json.getBytes(StandardCharsets.UTF_8));
    }

    private static String importError(String json)
    {
        Widget widget = new Widget();
        try {
            DialogPersistence.importDialogs(text(json), widget);
        }
        catch ( IllegalArgumentException e ) {
            return e.getMessage();
        }
        catch ( Exception e ) {
            return e.getClass().getSimpleName();
        }
        return "";
    }

    private static String dialogWith(String content)
    {
        return "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[" +
            content + "]}]}";
    }

    @Test
    void given_sharedDialogDefinitions_when_importingThem_then_addsTheDialogsToTheWidget()
        throws Exception
    {
        // 1. Arrange
        Widget widget = new Widget();
        try ( InputStream input = new FileInputStream(
                  vitralRepositoryRoot() + "/etc/gui/dialogs.json") ) {
            // Action
            DialogPersistence.importDialogs(input, widget);
        }

        // Assert
        WidgetDialog tangible = widget.getDialogById("tangible.connect");
        WidgetDialog selector = widget.getDialogById("scene.selector");
        WidgetDialog importDialog = widget.getDialogById("scene.import");
        assertThat(tangible).isNotNull();
        assertThat(tangible.getTitleKey()).isEqualTo("IDM_TANGIBLE_INTERFACE_TITLE");
        assertThat(tangible.isModal()).isTrue();
        assertThat(tangible.getElements()).hasSize(2);
        WidgetDialog.Element field = tangible.getElements().get(0);
        assertThat(field.getKind()).isEqualTo("textInput");
        assertThat(field.getBinding()).isEqualTo("serviceUrl");
        assertThat(field.getLabelKey()).isEqualTo("IDM_TANGIBLE_INTERFACE_SERVER_PROMPT");
        assertThat(tangible.getElementByAction("cancel").getId()).isEqualTo("cancel");
        assertThat(tangible.getElementByAction("missing")).isNull();
        assertThat(selector).isNotNull();
        assertThat(selector.isModal()).isFalse();
        assertThat(importDialog).isNotNull();
        assertThat(importDialog.getElements().get(0).getChildren()).hasSize(8);
        assertThat(widget.getDialogById("missing")).isNull();
    }

    @Test
    void given_everyKindOfElement_when_importingThem_then_keepsTheirFields()
        throws Exception
    {
        // 1. Arrange
        Widget widget = new Widget();
        String json = dialogWith(
            "{\"kind\":\"column\",\"children\":[" +
            "{\"kind\":\"slider\",\"binding\":\"s\"}," +
            "{\"kind\":\"label\",\"binding\":\"l\",\"labelKey\":\" \"}," +
            "{\"kind\":\"checkbox\",\"binding\":\"c\",\"id\":\"check\"}," +
            "{\"kind\":\"fileChooser\"}]}");

        // Action
        DialogPersistence.importDialogs(text(json), widget);

        // Assert
        WidgetDialog dialog = widget.getDialogById("a");
        assertThat(dialog.isModal()).isFalse();
        WidgetDialog.Element column = dialog.getElements().get(0);
        assertThat(column.getChildren()).extracting(WidgetDialog.Element::getKind)
            .containsExactly("slider", "label", "checkbox", "fileChooser");
        // A blank field is missing
        assertThat(column.getChildren().get(1).getLabelKey()).isNull();
        assertThat(column.getChildren().get(2).getId()).isEqualTo("check");
        assertThat(column.getChildren().get(3).getBinding()).isNull();
    }

    @Test
    void given_invalidDefinitions_when_importingThem_then_rejectsThemNamingTheWrongNode()
    {
        // 1. Arrange
        String[] sources = {
            "{\"schemaVersion\":2,\"dialogs\":[]}",
            "{\"schemaVersion\":1,\"dialogs\":{}}",
            "{\"schemaVersion\":1,\"dialogs\":[" +
                "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]}," +
                "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]}]}",
            "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"a\",\"content\":[]}]}",
            "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"a\",\"titleKey\":\"T\"}]}",
            dialogWith("{\"kind\":\"spinner\"}"),
            dialogWith("{\"kind\":\"row\",\"children\":[{\"kind\":\"button\"}]}"),
            dialogWith("{\"kind\":\"slider\"}"),
            dialogWith("{\"kind\":\"textInput\",\"id\":\"x\",\"binding\":\"b\"}," +
                       "{\"kind\":\"button\",\"id\":\"x\",\"action\":\"c\"}")
        };
        String[] expected = {
            "dialogs.json: unsupported schemaVersion",
            "dialogs.json: dialogs must be an array",
            "dialogs[1]: duplicate dialog id a",
            "dialogs[0]: missing titleKey",
            "dialogs[0].content: expected array",
            "dialogs[0].content[0]: unsupported kind spinner",
            "dialogs[0].content[0].children[0]: missing action",
            "dialogs[0].content[0]: missing binding",
            "dialogs[0].content[1]: duplicate element id x"
        };

        for ( int i = 0; i < sources.length; i++ ) {
            // Action
            String message = importError(sources[i]);

            // Assert
            assertThat(message).as(sources[i]).isEqualTo(expected[i]);
        }
    }

    @Test
    void given_dialogAlreadyInTheWidgetOrAnEmptySource_when_importing_then_rejectsIt()
        throws Exception
    {
        // 1. Arrange
        Widget widget = new Widget();
        String json = "{\"schemaVersion\":1,\"dialogs\":[" +
            "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]}]}";
        DialogPersistence.importDialogs(text(json), widget);

        // Action / Assert
        assertThatThrownBy(() -> DialogPersistence.importDialogs(text(json), widget))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessage("dialogs[0]: duplicate dialog id a");
        assertThatThrownBy(() -> DialogPersistence.importDialogs(text(""), new Widget()))
            .isInstanceOf(IllegalArgumentException.class)
            .hasMessage("dialogs.json: unsupported schemaVersion");
        assertThat(importError("{\"schemaVersion\":1,")).isNotEmpty();
    }

    @Test
    void given_jsonEscapes_when_importing_then_decodesThem()
        throws Exception
    {
        // 1. Arrange
        Widget widget = new Widget();

        // Action
        DialogPersistence.importDialogs(text(
            "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"d\\u00e9\"," +
            "\"titleKey\":\"a\\\"b\",\"modal\":true,\"content\":[]}]}"), widget);

        // Assert
        WidgetDialog dialog = widget.getDialogById("dé");
        assertThat(dialog).isNotNull();
        assertThat(dialog.getTitleKey()).isEqualTo("a\"b");
        assertThat(dialog.isModal()).isTrue();
    }
}
