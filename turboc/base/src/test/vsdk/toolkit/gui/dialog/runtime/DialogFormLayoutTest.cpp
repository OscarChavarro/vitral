#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/dialog/runtime/DialogFormLayout.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetDialogElement.h"

/**
C++ port of `java/base/src/test/vsdk/toolkit/gui/dialog/runtime/DialogFormLayoutTest.java`.
*/
static WidgetDialogElement element(const String& kind, const String& id,
    const ArrayList<WidgetDialogElement>& children =
        ArrayList<WidgetDialogElement>())
{
    return WidgetDialogElement(kind, id, id + "Label", id + "Binding",
        id + "Action", children);
}

static ArrayList<WidgetDialogElement> listOf(const WidgetDialogElement& a)
{
    ArrayList<WidgetDialogElement> list;
    list.add(a);
    return list;
}

static ArrayList<WidgetDialogElement> listOf(const WidgetDialogElement& a,
                                            const WidgetDialogElement& b)
{
    ArrayList<WidgetDialogElement> list = listOf(a);
    list.add(b);
    return list;
}

static ArrayList<WidgetDialogElement> listOf(const WidgetDialogElement& a,
                                            const WidgetDialogElement& b,
                                            const WidgetDialogElement& c)
{
    ArrayList<WidgetDialogElement> list = listOf(a, b);
    list.add(c);
    return list;
}

TEST(DialogFormLayoutTest, given_nestedRowsAndColumns_when_flattened_then_inputsAndButtonsInOrder)
{
    // 1. Arrange
    WidgetDialog dialog;
    dialog.addElement(element("column", "c", listOf(
        element("textInput", "name"),
        element("row", "r", listOf(element("button", "ok"),
            element("button", "cancel"))))));
    dialog.addElement(element("textInput", "path"));

    // Action
    ArrayList<const WidgetDialogElement*> leaves =
        DialogFormLayout::flattenFormElements(&dialog);

    // Assert
    const char* ids[] = { "name", "ok", "cancel", "path" };
    ASSERT_EQ(leaves.size(), 4);
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_STREQ(leaves.get(i)->getId().c_str(), ids[i]);
    }
}

TEST(DialogFormLayoutTest, given_unsupportedElement_when_flattened_then_throws)
{
    // 1. Arrange
    WidgetDialog dialog;
    dialog.addElement(element("row", "r", listOf(element("slider", "s"))));

    // Action / Assert
#ifndef VSDK_WITHOUT_EXCEPTIONS
    try {
        DialogFormLayout::flattenFormElements(&dialog);
        VT_CHECK(FALSE, "IllegalArgumentException expected");
    }
    catch ( const IllegalArgumentException& e ) {
        EXPECT_STREQ(e.getMessage().c_str(),
            "Unsupported form element: slider");
    }
#else
    GTEST_SKIP();
#endif
}

TEST(DialogFormLayoutTest, given_fileChoosers_when_filtersCollected_then_onlyTheirFileFilters)
{
    // 1. Arrange
    WidgetDialog dialog;
    dialog.addElement(element("fileChooser", "open", listOf(
        WidgetDialogElement("fileFilter", "f1", "Images", "png", "",
            ArrayList<WidgetDialogElement>()),
        element("label", "ignored"),
        WidgetDialogElement("fileFilter", "f2", "Scenes", "json", "",
            ArrayList<WidgetDialogElement>()))));
    dialog.addElement(element("fileFilter", "outside"));

    // Action
    ArrayList<DialogFileFilter> filters =
        DialogFormLayout::collectFileFilters(&dialog);

    // Assert
    ASSERT_EQ(filters.size(), 2);
    EXPECT_STREQ(filters.get(0).description().c_str(), "Images (*.png)");
    EXPECT_TRUE(filters.get(1).accepts("scene.json", FALSE));
    EXPECT_FALSE(filters.get(1).accepts("scene.png", FALSE));
}

VITRAL_TEST_MAIN()
