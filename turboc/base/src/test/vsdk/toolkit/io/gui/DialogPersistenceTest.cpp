#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/FileInputStream.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/io/gui/DialogPersistence.h"

/**
Turbo C++ port of `java/base/src/test/vsdk/toolkit/io/gui/DialogPersistenceTest.java`.
A missing field is the empty string (null in Java). Every error is an `IllegalArgumentException`, also
the one of a source that is not JSON. Without exceptions, the tests of the
errors are skipped.
*/

/**
C++ port note: Java's `text(json)` gives a stream over the text; here the
stream lives in the helper that imports it.
*/
static void importText(const String& json, Widget* widget)
{
    ByteArrayInputStream source((const unsigned char*)json.c_str(),
                                (int)strlen(json.c_str()));
    DialogPersistence::importDialogs(&source, widget);
}

static String dialogWith(const char* content)
{
    return String("{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[") +
        content + "]}]}";
}

#ifndef VSDK_WITHOUT_EXCEPTIONS
static String importError(const String& json)
{
    Widget widget;
    try {
        importText(json, &widget);
    }
    catch ( const IllegalArgumentException& e ) {
        return e.getMessage();
    }
    return "";
}
#endif

TEST(DialogPersistenceTest, given_sharedDialogDefinitions_when_importingThem_then_addsTheDialogsToTheWidget)
{
    // 1. Arrange
    Widget widget;
    FileInputStream input(VITRAL_REPOSITORY_ROOT "/etc/gui/dialogs.json");

    // Action
    DialogPersistence::importDialogs(&input, &widget);
    input.close();

    // Assert
    WidgetDialog* tangible = widget.getDialogById("tangible.connect");
    WidgetDialog* selector = widget.getDialogById("scene.selector");
    WidgetDialog* importDialog = widget.getDialogById("scene.import");
    ASSERT_TRUE(tangible != 0);
    EXPECT_STREQ(tangible->getTitleKey().c_str(), "IDM_TANGIBLE_INTERFACE_TITLE");
    EXPECT_TRUE(tangible->isModal());
    ASSERT_EQ(tangible->getElements().size(), 2);
    const WidgetDialogElement& field = tangible->getElements().get(0);
    EXPECT_STREQ(field.getKind().c_str(), "textInput");
    EXPECT_STREQ(field.getBinding().c_str(), "serviceUrl");
    EXPECT_STREQ(field.getLabelKey().c_str(), "IDM_TANGIBLE_INTERFACE_SERVER_PROMPT");
    const WidgetDialogElement* cancel = tangible->getElementByAction("cancel");
    ASSERT_TRUE(cancel != 0);
    EXPECT_STREQ(cancel->getId().c_str(), "cancel");
    EXPECT_TRUE(tangible->getElementByAction("missing") == 0);
    ASSERT_TRUE(selector != 0);
    EXPECT_FALSE(selector->isModal());
    ASSERT_TRUE(importDialog != 0);
    EXPECT_EQ(importDialog->getElements().get(0).getChildren().size(), 6);
    EXPECT_TRUE(widget.getDialogById("missing") == 0);
}

TEST(DialogPersistenceTest, given_everyKindOfElement_when_importingThem_then_keepsTheirFields)
{
    // 1. Arrange
    Widget widget;
    const String json = dialogWith(
        "{\"kind\":\"column\",\"children\":["
        "{\"kind\":\"slider\",\"binding\":\"s\"},"
        "{\"kind\":\"label\",\"binding\":\"l\",\"labelKey\":\" \"},"
        "{\"kind\":\"checkbox\",\"binding\":\"c\",\"id\":\"check\"},"
        "{\"kind\":\"fileChooser\"}]}");

    // Action
    importText(json, &widget);

    // Assert
    WidgetDialog* dialog = widget.getDialogById("a");
    ASSERT_TRUE(dialog != 0);
    EXPECT_FALSE(dialog->isModal());
    const WidgetDialogElement& column = dialog->getElements().get(0);
    const char* kinds[] = {"slider", "label", "checkbox", "fileChooser"};
    ASSERT_EQ(column.getChildren().size(), 4);
    int i;
    for ( i = 0; i < 4; i++ ) {
        EXPECT_STREQ(column.getChildren().get(i).getKind().c_str(), kinds[i]);
    }
    // A blank field is missing
    EXPECT_STREQ(column.getChildren().get(1).getLabelKey().c_str(), "");
    EXPECT_STREQ(column.getChildren().get(2).getId().c_str(), "check");
    EXPECT_STREQ(column.getChildren().get(3).getBinding().c_str(), "");
}

TEST(DialogPersistenceTest, given_invalidDefinitions_when_importingThem_then_rejectsThemNamingTheWrongNode)
{
#ifndef VSDK_WITHOUT_EXCEPTIONS
    // 1. Arrange
    String sources[9];
    sources[0] = "{\"schemaVersion\":2,\"dialogs\":[]}";
    sources[1] = "{\"schemaVersion\":1,\"dialogs\":{}}";
    sources[2] = "{\"schemaVersion\":1,\"dialogs\":["
        "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]},"
        "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]}]}";
    sources[3] = "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"a\",\"content\":[]}]}";
    sources[4] = "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"a\",\"titleKey\":\"T\"}]}";
    sources[5] = dialogWith("{\"kind\":\"spinner\"}");
    sources[6] = dialogWith("{\"kind\":\"row\",\"children\":[{\"kind\":\"button\"}]}");
    sources[7] = dialogWith("{\"kind\":\"slider\"}");
    sources[8] = dialogWith("{\"kind\":\"textInput\",\"id\":\"x\",\"binding\":\"b\"},"
                            "{\"kind\":\"button\",\"id\":\"x\",\"action\":\"c\"}");
    const char* expected[] = {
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

    int i;
    for ( i = 0; i < 9; i++ ) {
        // Action
        const String message = importError(sources[i]);

        // Assert
        EXPECT_STREQ(message.c_str(), expected[i]);
    }
#else
    GTEST_SKIP();
#endif
}

TEST(DialogPersistenceTest, given_dialogAlreadyInTheWidgetOrAnEmptySource_when_importing_then_rejectsIt)
{
#ifndef VSDK_WITHOUT_EXCEPTIONS
    // 1. Arrange
    Widget widget;
    const String json = "{\"schemaVersion\":1,\"dialogs\":["
        "{\"id\":\"a\",\"titleKey\":\"T\",\"content\":[]}]}";
    importText(json, &widget);
    String duplicate;

    // Action
    try {
        importText(json, &widget);
    }
    catch ( const IllegalArgumentException& e ) {
        duplicate = e.getMessage();
    }
    const String empty = importError("");
    const String truncated = importError("{\"schemaVersion\":1,");

    // Assert
    EXPECT_STREQ(duplicate.c_str(), "dialogs[0]: duplicate dialog id a");
    EXPECT_STREQ(empty.c_str(), "dialogs.json: unsupported schemaVersion");
    EXPECT_FALSE(truncated.isEmpty());
#else
    GTEST_SKIP();
#endif
}

TEST(DialogPersistenceTest, given_jsonEscapes_when_importing_then_decodesThem)
{
    // 1. Arrange
    Widget widget;

    // Action
    importText(
        "{\"schemaVersion\":1,\"dialogs\":[{\"id\":\"d\\u00e9\","
        "\"titleKey\":\"a\\\"b\",\"modal\":true,\"content\":[]}]}", &widget);

    // Assert
    WidgetDialog* dialog = widget.getDialogById("d\xc3\xa9");
    ASSERT_TRUE(dialog != 0);
    EXPECT_STREQ(dialog->getTitleKey().c_str(), "a\"b");
    EXPECT_TRUE(dialog->isModal());
}

VITRAL_TEST_MAIN()
