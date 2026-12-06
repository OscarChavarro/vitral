#include <gtest/gtest.h>
#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <X11/Shell.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/XFontSelection.h"
#ifdef VITRAL_TEST_XAW
#include "vsdk/toolkit/gui/XawWidgetSet.h"
using TestedWidgetSet = XawWidgetSet;
static const char* const ACTIVATE_CALLBACK = XtNcallback;
#else
#include "vsdk/toolkit/gui/XmWidgetSet.h"
#include <Xm/Xm.h>
using TestedWidgetSet = XmWidgetSet;
static const char* const ACTIVATE_CALLBACK = XmNactivateCallback;
#endif

namespace {
class WidgetSetTest : public ::testing::Test {
protected:
    TestedWidgetSet widgets;
    XtAppContext context = nullptr;
    Display* display = nullptr;
    XtWidget shell = nullptr;
    XFontSet font = nullptr;
    void SetUp() override
    {
        XtToolkitInitialize();
        context = XtCreateApplicationContext();
        int argc = 1;
        char name[] = "vitral-widget-test";
        char* argv[] = {name, nullptr};
        display = XtOpenDisplay(context, nullptr, name, "VitralTest", nullptr, 0, &argc, argv);
        if (!display) GTEST_SKIP() << "An X display is required (use xvfb-run)";
        shell = XtAppCreateShell(name, "VitralTest", applicationShellWidgetClass, display, nullptr, 0);
        font = XFontSelection::createFontSet(display, nullptr);
        ASSERT_NE(nullptr, font);
    }
    void TearDown() override
    {
        if (shell) XtDestroyWidget(shell);
        if (font) XFreeFontSet(display, font);
        if (display) XtCloseDisplay(display);
        if (context) XtDestroyApplicationContext(context);
    }
};
}

TEST_F(WidgetSetTest, LabelsKeepTheirGeometryWhenTextChanges)
{
    auto* panel = widgets.getPanelWidgets();
    XtWidget container = panel->createPanel(shell, "panel", 0, 0, 320, 200, true);
    XtWidget hidden = panel->createPanel(container, "hidden", 0, 0, 50, 50, false);
    EXPECT_FALSE(XtIsManaged(hidden));
    for (auto justify : {XtPanelWidgets::LEFT, XtPanelWidgets::CENTER, XtPanelWidgets::RIGHT}) {
        XtWidget label = panel->createLabel(container, "old", font, justify, 3, 4, 80, 20);
        panel->setLabel(label, "A much longer replacement label");
        Dimension width = 0, height = 0;
        XtVaGetValues(label, XtNwidth, &width, XtNheight, &height, nullptr);
        EXPECT_EQ(80, width); EXPECT_EQ(20, height);
    }
    EXPECT_NE(nullptr, widgets.getGuiRenderer());
}

TEST_F(WidgetSetTest, TextRoundTripAndValidationStateReset)
{
    auto* panel = widgets.getPanelWidgets();
    XtWidget container = panel->createPanel(shell, "panel", 0, 0, 320, 200, true);
    XtWidget field = panel->createTextField(container, "initial", font, 0, 0, 120, 25, nullptr, nullptr);
    EXPECT_STREQ("initial", panel->getText(field).c_str());
    panel->setInvalid(field, false);
    Pixel normal = 0, invalid = 0, restored = 0;
    XtVaGetValues(field, XtNbackground, &normal, nullptr);
    panel->setInvalid(field, true);
    XtVaGetValues(field, XtNbackground, &invalid, nullptr);
    EXPECT_NE(normal, invalid);
    panel->setText(field, "123.5");
    EXPECT_STREQ("123.5", panel->getText(field).c_str());
    XtVaGetValues(field, XtNbackground, &restored, nullptr);
    EXPECT_EQ(normal, restored);
    panel->setText(field, "");
    EXPECT_TRUE(panel->getText(field).isEmpty());
    panel->setForeground(field, "#123456");
}

TEST_F(WidgetSetTest, PushButtonInvokesCallbackAndMenusOwnTheirBindings)
{
    auto* panel = widgets.getPanelWidgets();
    XtWidget container = panel->createPanel(shell, "panel", 0, 0, 320, 200, true);
    int calls = 0;
    XtWidget button = panel->createPushButton(container, "Run", font, 0, 0, 80, 25,
        [](XtWidget, void* data) { ++*static_cast<int*>(data); }, &calls);
    XtCallCallbacks(button, ACTIVATE_CALLBACK, nullptr);
    EXPECT_EQ(1, calls);
    java::ArrayList<java::String> options;
    options.add("First"); options.add("Second");
    EXPECT_NE(nullptr, panel->createOptionButton(container, "Choose", options, font,
        0, 30, 80, 25, nullptr, nullptr));
    XtWidget area = widgets.createDrawingArea(container, "drawing", 100, 0, 100, 100);
    EXPECT_TRUE(XtIsManaged(area));
    java::ArrayList<XtWidgetSet::MenuChoice> choices;
    choices.add({"First", true, false});
    choices.add({"", false, true});
    choices.add({"Second", false, false});
    XtWidget menu = widgets.createChoiceMenu(area, choices, font, nullptr, nullptr);
    ASSERT_NE(nullptr, menu);
    XtDestroyWidget(menu);
}
