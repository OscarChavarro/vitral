package vsdk.toolkit.gui.widget;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The names of the menus and their items are coded as in the resources of the
Windows SDK: an ampersand before the mnemonic, a tab before the accelerator,
and #XXXX for the Unicode character of hexadecimal code XXXX.
*/
class WidgetMenuTest
{
    @Test
    void given_codedNames_when_settingThem_then_separatesNameMnemonicAndAccelerator()
    {
        // 1. Arrange
        String[] codedNames = {"&Open\tCtrl+O", "Save &As", "#00e1rbol", "100##",
                               "End&", "Plain"};
        String[] names = {"Open", "Save As", "árbol", "100#", "End", "Plain"};
        char[] mnemonics = {'O', 'A', '\0', '\0', '\0', '\0'};
        String[] accelerators = {"Ctrl+O", null, null, null, null, null};

        for ( int i = 0; i < codedNames.length; i++ ) {
            WidgetMenuItem item = new WidgetMenuItem(null);
            WidgetMenu menu = new WidgetMenu(null);

            // Action
            item.setName(codedNames[i]);
            menu.setName(codedNames[i]);

            // Assert
            assertThat(item.getName()).as(codedNames[i]).isEqualTo(names[i]);
            assertThat(item.getMnemonic()).as(codedNames[i]).isEqualTo(mnemonics[i]);
            assertThat(item.getAccelerator()).as(codedNames[i]).isEqualTo(accelerators[i]);
            assertThat(menu.getName()).as(codedNames[i]).isEqualTo(names[i]);
            assertThat(menu.getMnemonic()).as(codedNames[i]).isEqualTo(mnemonics[i]);
            assertThat(menu.getAccelerator()).as(codedNames[i]).isEqualTo(accelerators[i]);
        }
    }

    @Test
    void given_newItem_when_readingIt_then_hasNoNameNorCommand()
    {
        // 1. Arrange
        WidgetMenuItem item = new WidgetMenuItem(null);

        // Action / Assert
        assertThat(item.getName()).isEqualTo("No Name");
        assertThat(item.getCommandName()).isEqualTo("IDC_NO_COMMAND");
        assertThat(item.isSeparator()).isFalse();
        assertThat(item.isCheckable()).isFalse();
        assertThat(item.isChecked()).isFalse();
        assertThat(item.isGrayed()).isFalse();
    }

    @Test
    void given_modifiers_when_addingThem_then_setTheStateAndTheCommandOfTheItem()
    {
        // 1. Arrange
        WidgetMenuItem unchecked = new WidgetMenuItem(null);
        WidgetMenuItem checked = new WidgetMenuItem(null);
        WidgetMenuItem grayed = new WidgetMenuItem(null);
        WidgetMenuItem separator = new WidgetMenuItem(null);

        // Action
        // The state modifiers do not replace the command
        unchecked.addModifier("IDC_WIREFRAME_RENDER");
        unchecked.addModifier("UNCHECKED");
        checked.addModifier("CHECKED");
        checked.addModifier("IDC_SURFACE_RENDER");
        grayed.addModifier("IDC_PHONG_RENDER");
        grayed.addModifier("GRAYED");
        separator.addModifier("SEPARATOR");

        // Assert
        assertThat(unchecked.getCommandName()).isEqualTo("IDC_WIREFRAME_RENDER");
        assertThat(unchecked.isCheckable()).isTrue();
        assertThat(unchecked.isChecked()).isFalse();
        assertThat(checked.getCommandName()).isEqualTo("IDC_SURFACE_RENDER");
        assertThat(checked.isCheckable()).isTrue();
        assertThat(checked.isChecked()).isTrue();
        assertThat(grayed.getCommandName()).isEqualTo("IDC_PHONG_RENDER");
        assertThat(grayed.isGrayed()).isTrue();
        assertThat(grayed.isCheckable()).isFalse();
        assertThat(separator.isSeparator()).isTrue();
        assertThat(separator.getCommandName()).isEqualTo("IDC_NO_COMMAND");
    }

    @Test
    void given_menuTree_when_printingIt_then_indentsEachLevel()
    {
        // 1. Arrange
        WidgetMenu file = new WidgetMenu(null);
        file.setName("&File");
        WidgetMenuItem open = new WidgetMenuItem(null);
        open.setName("&Open\tCtrl+O");
        WidgetMenuItem separator = new WidgetMenuItem(null);
        separator.addModifier("SEPARATOR");
        WidgetMenu recent = new WidgetMenu(null);
        recent.setName("Recent");
        WidgetMenuItem last = new WidgetMenuItem(null);
        last.setName("last.ray");
        recent.addChild(last);
        file.addChild(open);
        file.addChild(separator);
        file.addChild(recent);

        // Action
        String text = file.toString();

        // Assert
        assertThat(file.getChildren()).containsExactly(open, separator, recent);
        assertThat(text).isEqualTo(
            "Menu \"File\"\n" +
            "   - MenuItem \"Open\"\n" +
            "   - MenuItem --- SEPARATOR ---\n" +
            "  Menu \"Recent\"\n" +
            "     - MenuItem \"last.ray\"\n");
        assertThat(open.toString()).isEqualTo(" - MenuItem \"Open\"\n");
    }

    @Test
    void given_unicodeCodes_when_settingANameWithThem_then_eachOneIsItsCharacter()
    {
        // 1. Arrange
        String[] codedNames = {"#0041BC", "#20AC 5", "#20ac", "#00F1u"};
        String[] names = {"ABC", "\u20ac 5", "\u20ac", "\u00f1u"};

        for ( int i = 0; i < 4; i++ ) {
            WidgetMenuItem item = new WidgetMenuItem(null);

            // Action
            item.setName(codedNames[i]);

            // Assert
            assertThat(item.getName()).as(codedNames[i]).isEqualTo(names[i]);
        }
    }
}
