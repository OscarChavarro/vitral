package vsdk.toolkit.gui.widget;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.widget.variable.WidgetDoubleVariable;
import vsdk.toolkit.gui.widget.variable.WidgetVariable;

import static org.assertj.core.api.Assertions.assertThat;

/**
A widget keeps the commands, variables, menus, button groups, dialogs and
messages of an interface, found by their names.
*/
class WidgetTest
{
    private static WidgetCommand command(String id)
    {
        WidgetCommand command = new WidgetCommand();
        command.setId(id);
        return command;
    }

    @Test
    void given_registeredElements_when_lookingThemUp_then_findsThemByName()
    {
        // 1. Arrange
        Widget widget = new Widget();
        WidgetCommand open = command("IDC_OPEN");
        WidgetCommand save = command("IDC_SAVE");
        widget.addCommand(open);
        widget.addCommand(save);
        WidgetMenu popup = new WidgetMenu(widget);
        popup.setName("&Edit");
        widget.addPopupMenu(popup);
        WidgetButtonGroup group = new WidgetButtonGroup(widget);
        group.setName("files");
        widget.addButtonGroup(group);
        WidgetDialog dialog = new WidgetDialog();
        dialog.setId("IDD_OPTIONS");
        widget.addDialog(dialog);
        WidgetVariable radius = new WidgetDoubleVariable();
        radius.setName("sphere.radius");
        widget.addVariable(radius);
        widget.addMessage("IDS_HELLO", "Hello");

        // Action / Assert
        assertThat(widget.getCommandByName("IDC_SAVE")).isSameAs(save);
        assertThat(widget.getCommandByName("IDC_CLOSE")).isNull();
        assertThat(widget.getPopup("Edit")).isSameAs(popup);
        assertThat(widget.getPopup("View")).isNull();
        assertThat(widget.getButtonGroup("files")).isSameAs(group);
        assertThat(widget.getButtonGroup("tools")).isNull();
        assertThat(widget.getButtonGroup(null)).isNull();
        assertThat(widget.getDialogById("IDD_OPTIONS")).isSameAs(dialog);
        assertThat(widget.getDialogById("IDD_ABOUT")).isNull();
        assertThat(widget.getDialogList()).containsExactly(dialog);
        assertThat(widget.getVariableByName("sphere.radius")).isSameAs(radius);
        assertThat(widget.getVariableByName("radius")).isNull();
        // A message without text is its own identifier
        assertThat(widget.getMessage("IDS_HELLO")).isEqualTo("Hello");
        assertThat(widget.getMessage("IDS_BYE")).isEqualTo("IDS_BYE");
    }

    @Test
    void given_buttonGroup_when_addingCommandsByName_then_keepsTheKnownOnesInOrder()
    {
        // 1. Arrange
        Widget widget = new Widget();
        WidgetCommand open = command("IDC_OPEN");
        WidgetCommand save = command("IDC_SAVE");
        widget.addCommand(open);
        widget.addCommand(save);
        WidgetButtonGroup group = new WidgetButtonGroup(widget);

        // Action
        group.addCommandByName("IDC_SAVE");
        group.addCommandByName("IDC_UNKNOWN");
        group.addCommandByName("IDC_OPEN");
        group.setDirection(WidgetButtonGroup.VERTICAL);
        group.setShowText(true);
        group.setShowIcons(false);
        group.setTitle(true);

        // Assert
        assertThat(group.getCommands()).containsExactly(save, open);
        assertThat(group.getDirection()).isEqualTo(WidgetButtonGroup.VERTICAL);
        assertThat(group.isShowTextSet()).isTrue();
        assertThat(group.isShowIconsSet()).isFalse();
        assertThat(group.isShowTitleSet()).isTrue();
    }

    @Test
    void given_widget_when_printingIt_then_reportsItsCommandsMenubarDialogsAndVariables()
    {
        // 1. Arrange
        Widget widget = new Widget();
        widget.addCommand(command("IDC_OPEN"));
        String withoutMenubar = widget.toString();
        WidgetMenu menubar = new WidgetMenu(widget);
        menubar.setName("Main");
        widget.setMenubar(menubar);
        WidgetDialog dialog = new WidgetDialog();
        dialog.setId("IDD_OPTIONS");
        widget.addDialog(dialog);
        WidgetVariable radius = new WidgetDoubleVariable();
        radius.setName("radius");
        widget.addVariable(radius);

        // Action
        String withMenubar = widget.toString();

        // Assert
        assertThat(widget.getMenubar()).isSameAs(menubar);
        assertThat(withoutMenubar)
            .contains("contains 0 popup submenu structures registered\n")
            .contains("contains 1 commands registered\n")
            .contains("  - Command [IDC_OPEN]:\n")
            .contains("There is NO menubar!");
        assertThat(withMenubar)
            .contains("There is a menubar active, called \"Main\"\n")
            .contains("Menu \"Main\"\n")
            .contains("    DIALOG: IDD_OPTIONS\n")
            .contains("     NAME: radius\n");
    }

    @Test
    void given_commandExecutor_when_cachingIds_then_givesTheirCommands()
    {
        // 1. Arrange
        ArrayList<String> executed = new ArrayList<>();
        WidgetCommandExecutor executor = new WidgetCommandExecutor() {
            @Override
            public boolean executeMenuCommand(String inIdCommand)
            {
                executed.add(inIdCommand);
                return true;
            }
        };

        // Action
        executor.addIdToCommandCache(7, "IDC_OPEN");
        executor.addIdToCommandCache(8, "IDC_SAVE");
        executor.addIdToCommandCache(7, "IDC_CLOSE");
        boolean done = executor.executeMenuCommand(executor.getCommandFromId(8));

        // Assert
        assertThat(executor.getCommandFromId(7)).isEqualTo("IDC_CLOSE");
        assertThat(executor.getCommandFromId(9)).isNull();
        assertThat(done).isTrue();
        assertThat(executed).containsExactly("IDC_SAVE");
    }

    @Test
    void given_widgetExceptions_when_printingThem_then_describeTheProblem()
    {
        // 1. Arrange / Action / Assert
        assertThat(new ExceptionWidgetBadName().toString()).isEqualTo("Bad name");
        assertThat(new ExceptionWidgetParseError().toString())
            .isEqualTo("Parse error reading GUI data");
    }
}
