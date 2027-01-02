package vsdk.toolkit.gui.widget;

import java.io.ByteArrayInputStream;
import java.nio.charset.StandardCharsets;
import java.util.List;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.io.gui.GuiPersistence;

import static org.assertj.core.api.Assertions.assertThat;

class WidgetCatalogTest
{
    private static final String DEFINITION = """
        {
          "commands": [
            {"id": "build", "name": "Build", "iconOutline": "M0 0h24", "shortcut": "1"},
            {"id": "sound", "name": "Sound"},
            {"id": "light", "name": "Light", "disabledReason": "There are no lights"},
            {"id": "a", "name": "A"}, {"id": "b", "name": "B"}, {"id": "c", "name": "C"},
            {"id": "d", "name": "D"}, {"id": "e", "name": "E"}
          ],
          "buttonGroups": [{"name": "TOOLS", "commands": ["a"]}],
          "catalogs": [
            {
              "name": "PIECES",
              "pageSize": 2,
              "categories": [
                {"id": "first", "name": "First", "commands": ["a", "b", "c"]},
                {"id": "second", "commands": ["d", "missing", "e"]}
              ]
            }
          ],
          "modePanels": [
            {
              "name": "MODES",
              "modes": [
                {"command": "light"},
                {"command": "build", "buttonGroups": ["TOOLS"], "catalog": "PIECES"},
                {"command": "sound"},
                {"command": "missing"}
              ]
            }
          ]
        }
        """;

    private static Widget load() throws Exception
    {
        return GuiPersistence.importAquynzaGui(
            new ByteArrayInputStream(DEFINITION.getBytes(StandardCharsets.UTF_8)), "");
    }

    private static List<String> idsOf(WidgetCatalog catalog)
    {
        return catalog.getPageItems().stream().map(WidgetCommand::getId).toList();
    }

    @Test
    void given_aDefinition_when_imported_then_commandsHaveTheirState() throws Exception
    {
        Widget gui = load();

        WidgetCommand build = gui.getCommandByName("build");
        WidgetCommand light = gui.getCommandByName("light");
        assertThat(build.getIconOutline()).isEqualTo("M0 0h24");
        assertThat(build.getShortcut()).isEqualTo("1");
        assertThat(build.isEnabled()).isTrue();
        assertThat(light.getShortcut()).isNull();
        assertThat(light.isEnabled()).isFalse();
        assertThat(light.getDisabledReason()).isEqualTo("There are no lights");
    }

    @Test
    void given_aCatalog_when_pagesTurn_then_theyStayInsideTheCategory() throws Exception
    {
        WidgetCatalog catalog = load().getCatalog("PIECES");

        assertThat(catalog.getPageCount()).isEqualTo(2);
        assertThat(idsOf(catalog)).containsExactly("a", "b");
        catalog.turnPage(5);
        assertThat(catalog.getPage()).isEqualTo(1);
        assertThat(idsOf(catalog)).containsExactly("c");
        catalog.setPageSize(1);
        assertThat(catalog.getPage()).isEqualTo(2);
        assertThat(idsOf(catalog)).containsExactly("c");
        catalog.turnPage(-9);
        assertThat(catalog.getPage()).isZero();
        assertThat(catalog.setCurrentCategory("second")).isTrue();
        assertThat(idsOf(catalog)).containsExactly("d");
        assertThat(catalog.setCurrentCategory("third")).isFalse();
        assertThat(catalog.getCurrentCategory().getName()).isEqualTo("second");
    }

    @Test
    void given_aCatalog_when_anItemIsChosen_then_itIsTheOnlyActiveOneAndIsShown() throws Exception
    {
        Widget gui = load();
        WidgetCatalog catalog = gui.getCatalog("PIECES");
        catalog.chooseItem("a");

        assertThat(catalog.chooseItem("c")).isTrue();
        assertThat(catalog.getChosenItem().getId()).isEqualTo("c");
        assertThat(gui.getCommandByName("a").isActive()).isFalse();
        assertThat(catalog.getPage()).isEqualTo(1);
        gui.getCommandByName("d").setDisabledReason("Not now");
        assertThat(catalog.chooseItem("d")).isFalse();
        assertThat(catalog.chooseItem("missing")).isFalse();
        assertThat(catalog.getChosenItem().getId()).isEqualTo("c");
        catalog.chooseItem(null);
        assertThat(catalog.getChosenItem()).isNull();
    }

    @Test
    void given_aModePanel_when_theModeChanges_then_oneIsActiveAndNoneIsDisabled() throws Exception
    {
        Widget gui = load();
        WidgetModePanel panel = gui.getModePanel("MODES");

        assertThat(panel.getModes()).hasSize(3);
        assertThat(panel.getActiveMode().getCommand().getId()).isEqualTo("build");
        assertThat(panel.getActiveMode().getButtonGroupNames()).containsExactly("TOOLS");
        assertThat(panel.getActiveMode().getCatalogName()).isEqualTo("PIECES");
        assertThat(panel.setActiveMode("light")).isFalse();
        assertThat(panel.setActiveMode("sound")).isTrue();
        assertThat(panel.getActiveMode().getCommand().getId()).isEqualTo("sound");
        assertThat(gui.getCommandByName("build").isActive()).isFalse();
    }

    @Test
    void given_noDefinition_when_asked_then_thereAreNone()
    {
        Widget gui = new Widget();

        assertThat(gui.getCatalog("PIECES")).isNull();
        assertThat(gui.getModePanel("MODES")).isNull();
    }
}
