#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "java/util/TreeMap.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferButton.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferDialog.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferDialogForm.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferLabel.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferList.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTextField.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"

/**
The modal dialogs of the framebuffer GUI: each test runs one over a surface in memory with a script of events, whose
steps can look at the places of the controls while the dialog is open.
*/
namespace {
const uint32_t BACKGROUND = 0x123456;

class RecordingListener : public FramebufferDialogListener {
public:
    std::vector<std::pair<FramebufferControl *, FramebufferResponse>> responses;
    int redraws;
    // What to do with each response; it is not handled without it
    std::function<bool(FramebufferDialog &, FramebufferControl *, FramebufferResponse)> action;
    std::function<void()> behind;

    RecordingListener() : redraws(0) {}
    void redrawBehind() override {
        redraws++;
        if (behind) {
            behind();
        }
    }
    bool controlResponded(FramebufferDialog &dialog, FramebufferControl *control,
                          FramebufferResponse response) override {
        responses.push_back(std::make_pair(control, response));
        return action && action(dialog, control, response);
    }
};

// A dialog with a label, a field, a list and the buttons OK (the default one), Apply and Cancel
class FramebufferDialogTest : public ::testing::Test {
protected:
    MemoryFramebuffer surface;
    FramebufferTheme theme;
    ScriptedInput input;
    RecordingListener listener;
    FramebufferDialog dialog;
    FramebufferLabel *label;
    FramebufferTextField *field;
    FramebufferList *list;
    FramebufferButton *okButton;
    FramebufferButton *apply;
    FramebufferButton *cancel;

    FramebufferDialogTest() : surface(640, 480), theme(FramebufferTheme::decwindows(2)), dialog("Options") {
        label = static_cast<FramebufferLabel *>(dialog.add(new FramebufferLabel("Name:")));
        field = static_cast<FramebufferTextField *>(dialog.add(new FramebufferTextField("")));
        list = static_cast<FramebufferList *>(dialog.add(new FramebufferList(20, 5, false)));
        okButton = dialog.addButton(new FramebufferButton("OK", "ok"), true);
        apply = dialog.addButton(new FramebufferButton("Apply", "apply"));
        cancel = dialog.addButton(new FramebufferButton("Cancel", "cancel"), false, true);
        for (int i = 0; i < 20; i++) {
            list->add(java::String("row ") + java::String::valueOf(i), 0, i);
        }
    }
    void TearDown() override {
        EXPECT_EQ(0, surface.getNesting());
        EXPECT_EQ(0, input.pending());
    }

    FramebufferButton *run() { return dialog.run(surface, input, theme, &listener); }
    // Adds a mouse event over the center of a control, where it is when the event is asked for
    void at(FramebufferEvent::Type type, const FramebufferControl *control, int button = 1) {
        input.add([=]() {
            return mouse(type, control->getX() + control->getWidth() / 2, control->getY() + control->getHeight() / 2,
                         button);
        });
    }
    void click(const FramebufferControl *control) {
        at(FramebufferEvent::Type::MousePressed, control);
        at(FramebufferEvent::Type::MouseReleased, control);
    }
    // Checks something while the dialog is open
    void check(const std::function<void()> &assertion) {
        input.add([=]() {
            assertion();
            return FramebufferEvent();
        });
    }
};
}

//= Opening and closing ===================================================

TEST_F(FramebufferDialogTest, given_aDialog_when_running_then_isCenteredAndItsPixelsComeBack) {
    // 1. Arrange
    check([this]() {
        EXPECT_NE(nullptr, surface.find("Options"));
        // The controls go from the top to the bottom with the same width, and the buttons in a row
        EXPECT_LT(label->getY() + label->getHeight(), field->getY());
        EXPECT_LT(field->getY() + field->getHeight(), list->getY());
        EXPECT_LT(list->getY() + list->getHeight(), okButton->getY());
        EXPECT_EQ(label->getWidth(), list->getWidth());
        EXPECT_EQ(okButton->getY(), cancel->getY());
        EXPECT_EQ(okButton->getWidth(), cancel->getWidth());
        EXPECT_EQ(cancel->getX() - apply->getX(), apply->getX() - okButton->getX());
        EXPECT_EQ(320, label->getX() + label->getWidth() / 2);
    });
    input.add(keyPress(KeyEvent::KEY_ESC));

    // Action
    FramebufferButton *result = run();

    // Assert
    EXPECT_EQ(cancel, result);
    EXPECT_EQ(cancel, dialog.getCancelButton());
    EXPECT_EQ(640 * 480, surface.count(0, 0, 640, 480, BACKGROUND));
    EXPECT_TRUE(listener.responses.empty());
}

TEST_F(FramebufferDialogTest, given_theEndOfTheInput_when_running_then_closesWithoutAButton) {
    // Action / Assert
    EXPECT_EQ(nullptr, run());
    EXPECT_EQ(640 * 480, surface.count(0, 0, 640, 480, BACKGROUND));
}

TEST_F(FramebufferDialogTest, given_theButtons_when_clickingThem_then_theDialogClosesWithTheOneReleasedInside) {
    // 1. Arrange
    // Pressed and released out of the button, and with another button of the mouse
    at(FramebufferEvent::Type::MousePressed, apply);
    input.add(motion(1, 1));
    input.add(release(1, 1));
    at(FramebufferEvent::Type::MousePressed, okButton, 3);
    at(FramebufferEvent::Type::MouseReleased, okButton, 3);
    // Out of the dialog, nothing happens
    input.add(press(1, 1));
    input.add(release(1, 1));
    input.add(motion(2, 2));
    input.add(wheel(1, 1, 1));
    click(apply);

    // Action / Assert
    EXPECT_EQ(apply, run());
    ASSERT_EQ(1u, listener.responses.size());
    EXPECT_EQ(apply, listener.responses[0].first);
    EXPECT_EQ(FramebufferResponse::Activated, listener.responses[0].second);
}

TEST_F(FramebufferDialogTest, given_aMessage_when_showingIt_then_waitsForItsButton) {
    // 1. Arrange
    const java::String title("Error");
    ScriptedInput none;
    input.add(keyPress(KeyEvent::KEY_a, 'a'));
    input.add(keyPress(KeyEvent::KEY_ENTER));

    // Action
    const bool accepted = FramebufferDialog::message(surface, input, theme, nullptr, title, "No file\nTry again", "OK");
    const bool ended = FramebufferDialog::message(surface, none, theme, nullptr, title, "Text", "OK");

    // Assert
    EXPECT_TRUE(accepted);
    EXPECT_FALSE(ended);
    EXPECT_NE(nullptr, surface.find("Error"));
    EXPECT_NE(nullptr, surface.find("Try again"));
    EXPECT_NE(nullptr, surface.find("OK"));
    EXPECT_EQ(640 * 480, surface.count(0, 0, 640, 480, BACKGROUND));
}

//= Keyboard ==============================================================

TEST_F(FramebufferDialogTest, given_theKeyboard_when_usingTab_then_theKeysGoToTheFocusedControl) {
    // 1. Arrange
    const FramebufferEvent tab = keyPress(KeyEvent::KEY_TAB);
    const FramebufferEvent back = keyPress(KeyEvent::KEY_TAB, 0, KeyEvent::MASK_SHIFT | KeyEvent::MASK_LSHIFT);
    input.type("ab");
    input.add(tab);
    input.add(keyPress(KeyEvent::KEY_DOWN));
    input.add(back);
    input.type("c");
    // From the first one to the last one, Cancel, and to Apply
    input.add(back);
    input.add(back);
    input.add(keyPress(KeyEvent::KEY_SPACE, ' '));

    // Action / Assert
    EXPECT_EQ(apply, run());
    EXPECT_STREQ("abc", field->getText().c_str());
    EXPECT_EQ(0, list->getLead());
    // Three texts, a selection and the button
    ASSERT_EQ(5u, listener.responses.size());
    EXPECT_EQ(field, listener.responses[0].first);
    EXPECT_EQ(FramebufferResponse::Changed, listener.responses[0].second);
    EXPECT_EQ(list, listener.responses[2].first);
    EXPECT_EQ(FramebufferResponse::Changed, listener.responses[2].second);
    EXPECT_EQ(apply, listener.responses[4].first);
}

TEST_F(FramebufferDialogTest, given_enter_when_theControlDoesNotCloseTheDialog_then_theDefaultButtonDoes) {
    // 1. Arrange
    // Enter in the field activates it, and in the list without a selection is ignored by it
    input.add(keyPress(KeyEvent::KEY_ENTER));

    // Action / Assert
    EXPECT_EQ(okButton, run());
    ASSERT_EQ(1u, listener.responses.size());
    EXPECT_EQ(field, listener.responses[0].first);
    dialog.setFocus(list);
    input.add(keyPress(KeyEvent::KEY_NUMENTER));
    EXPECT_EQ(okButton, run());
    ASSERT_EQ(2u, listener.responses.size());
    EXPECT_EQ(okButton, listener.responses[1].first);
}

TEST_F(FramebufferDialogTest, given_anotherDefaultButton_when_addingIt_then_replacesTheFirstOne) {
    // 1. Arrange
    FramebufferButton *other = dialog.addButton(new FramebufferButton("Other", "other"), true);
    input.add(keyPress(KeyEvent::KEY_ENTER));

    // Action / Assert
    EXPECT_FALSE(okButton->isDefault());
    EXPECT_TRUE(other->isDefault());
    EXPECT_EQ(other, run());
    EXPECT_EQ(nullptr, dialog.add(nullptr));
    EXPECT_EQ(nullptr, dialog.addButton(nullptr));
}

//= The listener ==========================================================

TEST_F(FramebufferDialogTest, given_aListener_when_itHandlesTheResponses_then_decidesWhenTheDialogCloses) {
    // 1. Arrange
    listener.action = [this](FramebufferDialog &box, FramebufferControl *control, FramebufferResponse) {
        if (control == okButton) {
            label->setText("Applied");
            box.redraw(label);
            box.setFocus(list);
        }
        if (control == list) {
            box.close(cancel);
        }
        return true;
    };
    click(okButton);
    check([this]() { EXPECT_NE(nullptr, surface.find("Applied")); });
    input.add(keyPress(KeyEvent::KEY_DOWN));

    // Action / Assert
    // The change of the focus sent the key to the list, whose response closed the dialog
    EXPECT_EQ(cancel, run());
    EXPECT_EQ(0, list->getLead());
    // Without running, these calls draw nothing
    surface.getTexts().clear();
    dialog.redraw(label);
    dialog.refreshBehind();
    dialog.setFocus(field);
    EXPECT_TRUE(surface.getTexts().empty());
    EXPECT_EQ(0, listener.redraws);
}

TEST_F(FramebufferDialogTest, given_aResizedSurface_when_theDialogIsOpen_then_theApplicationIsRedrawnBehindIt) {
    // 1. Arrange
    const uint32_t other = 0x654321;
    FramebufferEvent resized;
    resized.setType(FramebufferEvent::Type::Resized);
    listener.behind = [&]() { surface.resize(800, 600, other); };
    input.add(resized);
    check([this]() {
        EXPECT_EQ(400, label->getX() + label->getWidth() / 2);
        EXPECT_LT(surface.count(0, 0, 800, 600, 0x654321), 800 * 600);
    });
    input.add(keyPress(KeyEvent::KEY_ESC));

    // Action
    run();

    // Assert
    EXPECT_EQ(1, listener.redraws);
    EXPECT_EQ(800 * 600, surface.count(0, 0, 800, 600, other));
}

TEST_F(FramebufferDialogTest, given_theWheelAndTheDrag_when_overTheList_then_scrollItWithoutTheFocus) {
    // 1. Arrange
    at(FramebufferEvent::Type::MouseMoved, list);
    input.add([this]() {
        surface.getTexts().clear();
        return wheel(list->getX() + 20, list->getY() + 20, 1);
    });
    check([this]() {
        EXPECT_EQ("row 3", surface.getTexts().at(0).text);
        surface.getTexts().clear();
    });
    // The slider goes to the end of its trough even when the pointer leaves the dialog
    input.add([this]() { return press(list->getX() + list->getWidth() - 8, list->getY() + 25); });
    input.add([]() { return motion(1, 479); });
    input.add([]() { return release(1, 479); });
    check([this]() { EXPECT_NE(nullptr, surface.find("row 19")); });
    // The key goes to the list, focused by the press
    input.add(keyPress(KeyEvent::KEY_HOME));
    input.add(keyPress(KeyEvent::KEY_ESC));

    // Action / Assert
    run();
    EXPECT_EQ(0, list->getLead());
    EXPECT_EQ("", std::string(field->getText().c_str()));
}

//= Layout ================================================================

TEST_F(FramebufferDialogTest, given_aMinimumSize_when_running_then_theListTakesTheExtraRoom) {
    // 1. Arrange
    dialog.setMinimumSize(60, 25);
    dialog.setTitle("Wide");
    check([this]() {
        EXPECT_EQ(60 * 8, label->getWidth());
        EXPECT_EQ(label->preferredHeight(surface), label->getHeight());
        EXPECT_GT(list->getHeight(), list->preferredHeight(surface));
        // From the first control to the last button there are 25 lines
        EXPECT_EQ(25 * 16, okButton->getY() + okButton->getHeight() - label->getY());
        EXPECT_NE(nullptr, surface.find("Wide"));
    });

    // Action / Assert
    EXPECT_EQ(nullptr, run());
}

TEST_F(FramebufferDialogTest, given_aSmallSurface_when_running_then_theListAndTheButtonsAreReduced) {
    // 1. Arrange
    surface.resize(260, 260, BACKGROUND);
    theme = FramebufferTheme::decwindows(1);
    check([this]() {
        EXPECT_LT(list->getHeight(), list->preferredHeight(surface));
        // At least three lines
        EXPECT_GE(list->getHeight(), 3 * 16);
        EXPECT_LT(okButton->getWidth(), 10 * 8);
        EXPECT_GE(okButton->getX(), 0);
        EXPECT_LE(okButton->getX() + okButton->getWidth(), apply->getX());
        EXPECT_LE(cancel->getX() + cancel->getWidth(), 260);
        EXPECT_LE(cancel->getY() + cancel->getHeight(), 260);
    });

    // Action / Assert
    EXPECT_EQ(nullptr, run());
    EXPECT_EQ(260 * 260, surface.count(0, 0, 260, 260, BACKGROUND));
}

TEST(FramebufferDialogContentTest, given_onlyALabel_when_pressingTheKeys_then_onlyEscapeCloses) {
    // 1. Arrange
    MemoryFramebuffer surface(640, 480);
    ScriptedInput input;
    FramebufferDialog dialog("Text");
    dialog.add(new FramebufferLabel("Alone"));
    input.add(keyPress(KeyEvent::KEY_TAB));
    input.add(keyPress(KeyEvent::KEY_ENTER));
    input.add(keyPress(KeyEvent::KEY_ESC));
    input.add(keyPress(KeyEvent::KEY_ESC));

    // Action
    FramebufferButton *result = dialog.run(surface, input, FramebufferTheme::monochrome(), nullptr);

    // Assert
    EXPECT_EQ(nullptr, result);
    EXPECT_EQ(1, input.pending());
    EXPECT_NE(nullptr, surface.find("Alone"));
    EXPECT_EQ(640 * 480, surface.count(0, 0, 640, 480, BACKGROUND));
}

TEST(FramebufferDialogContentTest, given_onlyButtonsWithoutADefaultOne_when_running_then_theFirstOneHasTheFocus) {
    // 1. Arrange
    MemoryFramebuffer surface(640, 480);
    ScriptedInput input;
    FramebufferDialog dialog("Question");
    FramebufferButton *yes = dialog.addButton(new FramebufferButton("Yes", "yes"));
    dialog.addButton(new FramebufferButton("No", "no"));
    input.add(keyPress(KeyEvent::KEY_ENTER));

    // Action / Assert
    EXPECT_EQ(yes, dialog.run(surface, input, FramebufferTheme::decwindows(2), nullptr));
}

//= FramebufferDialogForm =================================================

namespace {
WidgetDialogElement element(const char *kind, const char *labelKey, const char *binding, const char *action,
                            const java::ArrayList<WidgetDialogElement> &children =
                                java::ArrayList<WidgetDialogElement>()) {
    return WidgetDialogElement(kind, "", labelKey, binding, action, children);
}

// A column with a text input with a label and one without it, a tree, and a row with an action and two buttons
void define(WidgetDialog &definition, Widget &context) {
    java::ArrayList<WidgetDialogElement> column;
    java::ArrayList<WidgetDialogElement> row;
    column.add(element("textInput", "IDS_URL", "url", ""));
    column.add(element("textInput", "", "name", ""));
    column.add(element("tree", "", "scene", ""));
    row.add(element("button", "IDS_ACCEPT", "", "accept"));
    row.add(element("button", "IDS_CANCEL", "", "cancel"));
    row.add(element("action", "IDS_REFRESH", "", "refresh"));
    definition.setTitleKey("IDS_TITLE");
    definition.addElement(element("column", "", "", "", column));
    definition.addElement(element("row", "", "", "", row));
    context.addMessage("IDS_TITLE", "Connect");
    context.addMessage("IDS_URL", "Address:");
    context.addMessage("IDS_ACCEPT", "Accept");
    context.addMessage("IDS_CANCEL", "Cancel");
    context.addMessage("IDS_REFRESH", "Refresh");
}
}

TEST(FramebufferDialogFormTest, given_aDefinition_when_runningItsForm_then_givesTheActionOfTheButton) {
    // 1. Arrange
    Widget context;
    WidgetDialog definition;
    define(definition, context);
    MemoryFramebuffer surface(640, 480);
    FramebufferDialogForm form(context, definition);
    ScriptedInput accept;
    accept.type("ws");
    accept.add(keyPress(KeyEvent::KEY_ENTER));
    ScriptedInput cancel;
    cancel.add(keyPress(KeyEvent::KEY_ESC));
    ScriptedInput none;

    // Action
    const java::String accepted = form.run(surface, accept, FramebufferTheme::decwindows(2), nullptr);
    const java::String canceled = form.run(surface, cancel, FramebufferTheme::decwindows(2), nullptr);
    const java::String ended = form.run(surface, none, FramebufferTheme::decwindows(2), nullptr);

    // Assert
    EXPECT_TRUE(form.isComplete());
    // The first button, which does not cancel, is the default one
    EXPECT_STREQ("accept", accepted.c_str());
    EXPECT_STREQ("cancel", canceled.c_str());
    EXPECT_STREQ("", ended.c_str());
    ASSERT_NE(nullptr, form.field("url"));
    EXPECT_STREQ("ws", form.field("url")->getText().c_str());
    for (const char *text : {"Connect", "Address:", "Accept", "Cancel", "Refresh"}) {
        EXPECT_NE(nullptr, surface.find(text)) << text;
    }
}

TEST(FramebufferDialogFormTest, given_aForm_when_lookingUpItsControls_then_areFoundByBindingAndAction) {
    // 1. Arrange
    Widget context;
    WidgetDialog definition;
    define(definition, context);
    FramebufferDialogForm form(context, definition);

    // Action / Assert
    EXPECT_NE(nullptr, form.field("name"));
    EXPECT_NE(form.field("name"), form.field("url"));
    EXPECT_EQ(nullptr, form.field("scene"));
    EXPECT_NE(nullptr, form.tree("scene"));
    EXPECT_EQ(nullptr, form.tree("url"));
    ASSERT_NE(nullptr, form.button("refresh"));
    EXPECT_EQ(nullptr, form.button("close"));
    EXPECT_STREQ("refresh", form.actionOf(form.button("refresh")).c_str());
    EXPECT_STREQ("", form.actionOf(form.field("url")).c_str());
    EXPECT_EQ(form.button("cancel"), form.getDialog().getCancelButton());
    EXPECT_FALSE(form.button("cancel")->isDefault());
    EXPECT_TRUE(form.button("accept")->isDefault());
}

TEST(FramebufferDialogFormTest, given_aTree_when_settingIt_then_itsNodesAreRowsWithoutTheRoot) {
    // 1. Arrange
    Widget context;
    WidgetDialog definition;
    define(definition, context);
    FramebufferDialogForm form(context, definition);
    DialogTreeNode root("root", nullptr);
    DialogTreeNode bodies("bodies", nullptr);
    bodies.add(DialogTreeNode("sphere", nullptr));
    bodies.add(DialogTreeNode("cone", nullptr));
    root.add(bodies);
    root.add(DialogTreeNode("lights", nullptr));
    const DialogTreeNode *lights = &root.getChildren().get(1);

    // Action
    form.setTree("scene", root);
    form.setTree("missing", root);

    // Assert
    const char *labels[] = {"bodies", "sphere", "cone", "lights"};
    FramebufferList *rows = form.tree("scene");
    ASSERT_EQ(4, rows->count());
    for (int i = 0; i < 4; i++) {
        EXPECT_STREQ(labels[i], rows->textAt(i).c_str());
        ASSERT_NE(nullptr, form.node("scene", i));
        EXPECT_STREQ(labels[i], form.node("scene", i)->getLabel().c_str());
        EXPECT_EQ(i, form.rowOf("scene", form.node("scene", i)));
    }
    EXPECT_EQ(lights, form.node("scene", 3));
    EXPECT_EQ(nullptr, form.node("scene", 4));
    EXPECT_EQ(nullptr, form.node("scene", -1));
    EXPECT_EQ(nullptr, form.node("missing", 0));
    EXPECT_EQ(-1, form.rowOf("scene", &root));
    EXPECT_EQ(-1, form.rowOf("missing", lights));
    // Another tree replaces the rows
    form.setTree("scene", bodies);
    EXPECT_EQ(2, rows->count());
    EXPECT_EQ(nullptr, form.node("scene", 2));
}

TEST(FramebufferDialogFormTest, given_aFileChooser_when_buildingTheForm_then_isNotComplete) {
    // 1. Arrange
    Widget context;
    WidgetDialog definition;
    definition.addElement(element("fileChooser", "", "path", ""));
    definition.addElement(element("button", "Accept", "", "accept"));

    // Action
    FramebufferDialogForm form(context, definition);

    // Assert
    EXPECT_FALSE(form.isComplete());
    EXPECT_NE(nullptr, form.button("accept"));
}
