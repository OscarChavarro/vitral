package vsdk.toolkit.io.gui;

import java.io.ByteArrayInputStream;
import java.io.FileInputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;

import com.fasterxml.jackson.core.JsonProcessingException;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import vsdk.toolkit.gui.widget.ExceptionWidgetBadName;
import vsdk.toolkit.gui.widget.Widget;
import vsdk.toolkit.gui.widget.WidgetButtonGroup;
import vsdk.toolkit.gui.widget.WidgetCommand;
import vsdk.toolkit.gui.widget.WidgetDialog;
import vsdk.toolkit.gui.widget.WidgetMenu;
import vsdk.toolkit.gui.widget.WidgetMenuItem;
import vsdk.toolkit.gui.widget.variable.WidgetVariable;
import vsdk.toolkit.media.image.RGBAImageUncompressed;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
The GUI definitions in JSON: commands with their icons, variables, menus,
button groups, dialogs and messages. The icons are read relative to the
global data path; one that can not be read is left out.
*/
class GuiPersistenceTest
{
    private static InputStream text(String json)
    {
        return new ByteArrayInputStream(json.getBytes(StandardCharsets.UTF_8));
    }

    /**
    @return an uncompressed true color targa image of one row, with its
    first row at the top
    */
    private static byte[] targa(int depth, int[][] rgba)
    {
        int bytes = depth / 8;
        byte[] file = new byte[18 + rgba.length * bytes];
        file[2] = 2;
        file[12] = (byte)rgba.length;
        file[14] = 1;
        file[16] = (byte)depth;
        file[17] = 0x20;
        for ( int i = 0; i < rgba.length; i++ ) {
            int p = 18 + i * bytes;
            file[p] = (byte)rgba[i][2];
            file[p + 1] = (byte)rgba[i][1];
            file[p + 2] = (byte)rgba[i][0];
            if ( bytes == 4 ) {
                file[p + 3] = (byte)rgba[i][3];
            }
        }
        return file;
    }

    private static int alpha(RGBAImageUncompressed image, int x)
    {
        return image.getPixel(x, 0).getA() & 0xFF;
    }

    @Test
    void given_definitionWithEveryPart_when_importingIt_then_buildsTheWidgetModel(
        @TempDir Path data)
        throws Exception
    {
        // 1. Arrange
        Files.write(data.resolve("icon.tga"),
            targa(32, new int[][] {{255, 0, 0, 255}, {0, 255, 0, 255}}));
        Files.write(data.resolve("mask.tga"),
            targa(24, new int[][] {{30, 60, 90}, {0, 0, 0}}));
        String json = "{" +
            "\"commands\":[" +
            "{\"id\":\"IDC_OPEN\",\"name\":\"Open\",\"brief\":\"Opens\"," +
            "\"help\":[\"first \",\"second\"],\"icon\":\"icon.tga\"," +
            "\"iconTransparency\":\"mask.tga\",\"secondaryIcon\":\"icon.tga\"," +
            "\"secondaryIconTransparency\":\"missing.tga\"}," +
            "{\"id\":\"IDC_CLOSE\",\"help\":\"one line\",\"name\":null}]," +
            "\"variables\":[" +
            "{\"id\":\"radius\",\"type\":\"double\",\"range\":\"[0, 1]\",\"initialValue\":\"0.5\"}," +
            "{\"id\":\"center\",\"type\":\"Vector3Dd\"}," +
            "{\"id\":\"color\",\"type\":\"ColorRgb\"}," +
            "{\"id\":\"count\",\"type\":\"Integer\"}," +
            "{\"id\":\"visible\",\"type\":\"BOOLEAN\"}," +
            "{\"id\":\"label\",\"type\":\"String\"}," +
            "{\"id\":\"unknown\",\"type\":\"matrix\"}," +
            "{\"id\":\"untyped\"}]," +
            "\"menubar\":{\"name\":\"GLOBAL\",\"children\":[" +
            "{\"type\":\"menu\",\"name\":\"&File\",\"children\":[" +
            "{\"type\":\"item\",\"name\":\"&Open\\tCtrl+O\",\"modifiers\":[\"IDC_OPEN\",\"CHECKED\"]}," +
            "{\"type\":\"item\",\"modifiers\":[\"SEPARATOR\"]}," +
            "{\"type\":\"other\"}]}]}," +
            "\"popups\":[{\"name\":\"SCENE\",\"children\":[]}]," +
            "\"buttonGroups\":[" +
            "{\"name\":\"TOOLS\",\"showIcons\":true,\"showText\":\"on\",\"showTitle\":\"no\"," +
            "\"direction\":\"horizontal\",\"commands\":[\"IDC_OPEN\",\"IDC_MISSING\"]}," +
            "{\"name\":\"SIDE\"}]," +
            "\"dialogs\":[{\"id\":\"IDD_OPTIONS\",\"name\":\"Options\",\"collapsable\":true," +
            "\"orientation\":\"horizontal\",\"variables\":[\"radius\"],\"commands\":[\"IDC_OPEN\"]," +
            "\"dialogRefs\":[\"IDD_COLORS\"],\"dialogs\":[{\"id\":\"IDD_INNER\"," +
            "\"orientation\":\"vertical\"}]}]," +
            "\"messages\":{\"IDM_HELLO\":\"Hello\",\"IDM_COUNT\":3,\"IDM_RATIO\":0.5}" +
            "}";

        // Action
        Widget widget = GuiPersistence.importAquynzaGui(text(json), data.toString());

        // Assert
        WidgetCommand open = widget.getCommandByName("IDC_OPEN");
        assertThat(open.getName()).isEqualTo("Open");
        assertThat(open.getBriefDescription()).isEqualTo("Opens");
        assertThat(open.getHelp()).isEqualTo("first second");
        assertThat(alpha(open.getIcon(), 0)).isEqualTo(60);
        assertThat(alpha(open.getIcon(), 1)).isZero();
        assertThat(open.getIcon().getPixel(0, 0).getR() & 0xFF).isEqualTo(255);
        // Without its mask, the secondary icon keeps its alpha
        assertThat(alpha(open.getSecondaryIcon(), 1)).isEqualTo(255);
        assertThat(open.getSecondaryIconTransparency()).isNull();
        WidgetCommand close = widget.getCommandByName("IDC_CLOSE");
        assertThat(close.getHelp()).isEqualTo("one line");
        assertThat(close.getIcon()).isNull();

        String[] names = {"radius", "center", "color", "count", "visible", "label"};
        String[] types = {"Double", "Vector3Dd", "ColorRgb", "Integer", "Boolean", "String"};
        for ( int i = 0; i < names.length; i++ ) {
            WidgetVariable variable = widget.getVariableByName(names[i]);
            assertThat(variable.getType()).as(names[i]).isEqualTo(types[i]);
        }
        assertThat(widget.getVariableByName("radius").getValidRange()).isEqualTo("[0, 1]");
        assertThat(widget.getVariableByName("radius").getInitialvalue()).isEqualTo("0.5");
        assertThat(widget.getVariableByName("unknown")).isNull();
        assertThat(widget.getVariableByName("untyped")).isNull();

        WidgetMenu menubar = widget.getMenubar();
        assertThat(menubar.getName()).isEqualTo("GLOBAL");
        WidgetMenu file = (WidgetMenu)menubar.getChildren().get(0);
        // The menus inside the menubar are registered as popups too
        assertThat(widget.getPopup("File")).isSameAs(file);
        assertThat(widget.getPopup("SCENE")).isNotNull();
        assertThat(file.getChildren()).hasSize(2);
        WidgetMenuItem openItem = (WidgetMenuItem)file.getChildren().get(0);
        assertThat(openItem.getName()).isEqualTo("Open");
        assertThat(openItem.getAccelerator()).isEqualTo("Ctrl+O");
        assertThat(openItem.getCommandName()).isEqualTo("IDC_OPEN");
        assertThat(openItem.isChecked()).isTrue();
        assertThat(((WidgetMenuItem)file.getChildren().get(1)).isSeparator()).isTrue();

        WidgetButtonGroup tools = widget.getButtonGroup("TOOLS");
        assertThat(tools.isShowIconsSet()).isTrue();
        assertThat(tools.isShowTextSet()).isTrue();
        assertThat(tools.isShowTitleSet()).isFalse();
        assertThat(tools.getDirection()).isEqualTo(WidgetButtonGroup.HORIZONTAL);
        assertThat(tools.getCommands()).containsExactly(open);
        WidgetButtonGroup side = widget.getButtonGroup("SIDE");
        assertThat(side.getDirection()).isEqualTo(WidgetButtonGroup.VERTICAL);
        assertThat(side.isShowIconsSet()).isFalse();

        WidgetDialog options = widget.getDialogById("IDD_OPTIONS");
        assertThat(options.getName()).isEqualTo("Options");
        assertThat(options.isCollapsable()).isTrue();
        assertThat(options.getOrientation()).isEqualTo(WidgetDialog.ORIENTATION_HORIZONTAL);
        assertThat(options.getPendingVariableNames()).containsExactly("radius");
        assertThat(options.getPendingCommandNames()).containsExactly("IDC_OPEN");
        assertThat(options.getPendingDialogRefNames()).containsExactly("IDD_COLORS");
        assertThat(options.getChildren()).hasSize(1);
        WidgetDialog inner = (WidgetDialog)options.getChildren().get(0);
        assertThat(inner.getId()).isEqualTo("IDD_INNER");
        assertThat(inner.getOrientation()).isEqualTo(WidgetDialog.ORIENTATION_VERTICAL);
        assertThat(inner.isCollapsable()).isFalse();

        assertThat(widget.getMessage("IDM_HELLO")).isEqualTo("Hello");
        assertThat(widget.getMessage("IDM_COUNT")).isEqualTo("3");
        assertThat(widget.getMessage("IDM_RATIO")).isEqualTo("0.5");
        assertThat(widget.getMessage("IDM_MISSING")).isEqualTo("IDM_MISSING");
    }

    @Test
    void given_emptyDefinitions_when_importingThem_then_giveAnEmptyWidget()
        throws Exception
    {
        // 1. Arrange
        String[] sources = {"", "{}", "{\"commands\":{},\"variables\":3,\"menubar\":null," +
                            "\"popups\":{},\"buttonGroups\":\"x\",\"dialogs\":{},\"messages\":[]}"};

        for ( String source : sources ) {
            // Action
            Widget widget = GuiPersistence.importAquynzaGui(text(source), ".");

            // Assert
            assertThat(widget.getMenubar()).as(source).isNull();
            assertThat(widget.getDialogList()).as(source).isEmpty();
            assertThat(widget.getMessage("IDM_HELLO")).as(source).isEqualTo("IDM_HELLO");
        }
    }

    @Test
    void given_partsWithoutTheirRequiredNames_when_importingThem_then_rejectsThem()
    {
        // 1. Arrange
        String[] sources = {
            "{\"commands\":[{\"name\":\"Open\"}]}",
            "{\"variables\":[{\"id\":\"\",\"type\":\"double\"}]}",
            "{\"menubar\":{\"children\":[]}}",
            "{\"popups\":[{\"name\":null}]}",
            "{\"buttonGroups\":[{}]}",
            "{\"dialogs\":[{\"id\":\"a\",\"dialogs\":[{}]}]}"
        };

        for ( String source : sources ) {
            // Action / Assert
            assertThatThrownBy(() -> GuiPersistence.importAquynzaGui(text(source), "."))
                .as(source)
                .isInstanceOf(ExceptionWidgetBadName.class);
        }
    }

    @Test
    void given_malformedDefinitions_when_importingThem_then_rejectsThem()
    {
        // 1. Arrange
        String[] sources = {
            "{\"commands\":[",
            "[x]",
            "{'messages':{}}",
            "{\"commands\":[],}",
            "{\"messages\":{\"IDM_COUNT\":01}}"
        };

        for ( String source : sources ) {
            // Action / Assert
            assertThatThrownBy(() -> GuiPersistence.importAquynzaGui(text(source), "."))
                .as(source)
                .isInstanceOf(JsonProcessingException.class);
        }
    }

    @Test
    void given_sharedEnglishDefinition_when_importingIt_then_readsItsMenusCommandsAndMessages()
        throws Exception
    {
        // 1. Arrange
        Widget widget;
        try ( InputStream input = new FileInputStream(
                  vitralRepositoryRoot() + "/etc/gui/english.json") ) {
            // Action
            widget = GuiPersistence.importAquynzaGui(input, vitralRepositoryRoot());
        }

        // Assert
        assertThat(widget.getMenubar().getName()).isEqualTo("GLOBAL");
        assertThat(widget.getCommandByName("IDC_FILE_QUIT").getName()).isEqualTo("Exit");
        assertThat(widget.getPopup("ESCENA")).isNotNull();
        assertThat(widget.getPopup("File")).isNotNull();
        assertThat(widget.getButtonGroup("GLOBAL").getDirection())
            .isEqualTo(WidgetButtonGroup.HORIZONTAL);
        assertThat(widget.getMessage("IDM_VIEW_MENU")).isEqualTo("View");
    }
}
