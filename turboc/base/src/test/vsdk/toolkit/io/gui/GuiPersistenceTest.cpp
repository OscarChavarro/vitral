#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "java/io/ByteArrayInputStream.h"
#include "java/io/FileInputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetButtonGroup.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"
#include "vsdk/toolkit/gui/widget/variable/WidgetVariable.h"
#include "vsdk/toolkit/io/gui/GuiPersistence.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"

/**
Turbo C++ port of `java/base/src/test/vsdk/toolkit/io/gui/GuiPersistenceTest.java`.
The widgets are owned by the context, which the test releases. The icons
are written in the folder of the temporary files (the current one), and
the elements of the menus and dialogs are cast as in Java (there is no
RTTI). An import that Java rejects with an exception gives null.
*/

static Widget*
importGui(const char* json, const char* globalDataPath)
{
    ByteArrayInputStream source((const unsigned char*)json, (int)strlen(json));
    Widget* widget = GuiPersistence::importAquynzaGui(&source, globalDataPath);
    return widget;
}

/**
Writes an uncompressed true color targa image of one row, with its first
row at the top.
*/
static void
writeTarga(const String& path, int depth, const int rgba[][4], int count)
{
    unsigned char file[18 + 8];
    int bytes = depth / 8;
    int i;
    memset(file, 0, sizeof(file));
    file[2] = 2;
    file[12] = (unsigned char)count;
    file[14] = 1;
    file[16] = (unsigned char)depth;
    file[17] = 0x20;
    for ( i = 0; i < count; i++ ) {
        int p = 18 + i * bytes;
        file[p] = (unsigned char)rgba[i][2];
        file[p + 1] = (unsigned char)rgba[i][1];
        file[p + 2] = (unsigned char)rgba[i][0];
        if ( bytes == 4 ) {
            file[p + 3] = (unsigned char)rgba[i][3];
        }
    }
    FILE* out = fopen(path.c_str(), "wb");
    if ( out != NULL ) {
        fwrite(file, 1, 18 + count * bytes, out);
        fclose(out);
    }
}

static RGBAPixel
pixel(const RGBAImageUncompressed* image, int x)
{
    RGBAPixel p;
    image->getPixelRgba(x, 0, &p);
    return p;
}

static int
alpha(const RGBAImageUncompressed* image, int x)
{
    return pixel(image, x).getA() & 0xFF;
}

TEST(GuiPersistenceTest, given_definitionWithEveryPart_when_importingIt_then_buildsTheWidgetModel)
{
    // 1. Arrange
    static const int icon[][4] = {{255, 0, 0, 255}, {0, 255, 0, 255}};
    static const int mask[][4] = {{30, 60, 90, 0}, {0, 0, 0, 0}};
    const String iconPath = vitralTestTempDir() + "icon.tga";
    const String maskPath = vitralTestTempDir() + "mask.tga";
    writeTarga(iconPath, 32, icon, 2);
    writeTarga(maskPath, 24, mask, 2);
    static const char json[] = "{"
        "\"commands\":["
        "{\"id\":\"IDC_OPEN\",\"name\":\"Open\",\"brief\":\"Opens\","
        "\"help\":[\"first \",\"second\"],\"icon\":\"icon.tga\","
        "\"iconTransparency\":\"mask.tga\",\"secondaryIcon\":\"icon.tga\","
        "\"secondaryIconTransparency\":\"missing.tga\"},"
        "{\"id\":\"IDC_CLOSE\",\"help\":\"one line\",\"name\":null}],"
        "\"variables\":["
        "{\"id\":\"radius\",\"type\":\"double\",\"range\":\"[0, 1]\",\"initialValue\":\"0.5\"},"
        "{\"id\":\"center\",\"type\":\"Vector3Dd\"},"
        "{\"id\":\"color\",\"type\":\"ColorRgb\"},"
        "{\"id\":\"count\",\"type\":\"Integer\"},"
        "{\"id\":\"visible\",\"type\":\"BOOLEAN\"},"
        "{\"id\":\"label\",\"type\":\"String\"},"
        "{\"id\":\"unknown\",\"type\":\"matrix\"},"
        "{\"id\":\"untyped\"}],"
        "\"menubar\":{\"name\":\"GLOBAL\",\"children\":["
        "{\"type\":\"menu\",\"name\":\"&File\",\"children\":["
        "{\"type\":\"item\",\"name\":\"&Open\\tCtrl+O\",\"modifiers\":[\"IDC_OPEN\",\"CHECKED\"]},"
        "{\"type\":\"item\",\"modifiers\":[\"SEPARATOR\"]},"
        "{\"type\":\"other\"}]}]},"
        "\"popups\":[{\"name\":\"SCENE\",\"children\":[]}],"
        "\"buttonGroups\":["
        "{\"name\":\"TOOLS\",\"showIcons\":true,\"showText\":\"on\",\"showTitle\":\"no\","
        "\"direction\":\"horizontal\",\"commands\":[\"IDC_OPEN\",\"IDC_MISSING\"]},"
        "{\"name\":\"SIDE\"}],"
        "\"dialogs\":[{\"id\":\"IDD_OPTIONS\",\"name\":\"Options\",\"collapsable\":true,"
        "\"orientation\":\"horizontal\",\"variables\":[\"radius\"],\"commands\":[\"IDC_OPEN\"],"
        "\"dialogRefs\":[\"IDD_COLORS\"],\"dialogs\":[{\"id\":\"IDD_INNER\","
        "\"orientation\":\"vertical\"}]}],"
        "\"messages\":{\"IDM_HELLO\":\"Hello\",\"IDM_COUNT\":3,\"IDM_RATIO\":0.5}"
        "}";
    static const char* const names[] = {"radius", "center", "color", "count", "visible", "label"};
    static const char* const types[] = {"Double", "Vector3Dd", "ColorRgb", "Integer", "Boolean", "String"};
    int i;

    // Action
    Widget* widget = importGui(json, ".");
    remove(iconPath.c_str());
    remove(maskPath.c_str());

    // Assert
    WidgetCommand* open = widget->getCommandByName("IDC_OPEN");
    ASSERT_TRUE(open != NULL);
    ASSERT_TRUE(open->getIcon() != NULL);
    ASSERT_TRUE(open->getSecondaryIcon() != NULL);
    EXPECT_STREQ(open->getName().c_str(), "Open");
    EXPECT_STREQ(open->getBriefDescription().c_str(), "Opens");
    EXPECT_STREQ(open->getHelp().c_str(), "first second");
    EXPECT_EQ(alpha(open->getIcon(), 0), 60);
    EXPECT_EQ(alpha(open->getIcon(), 1), 0);
    EXPECT_EQ(pixel(open->getIcon(), 0).getR() & 0xFF, 255);
    // Without its mask, the secondary icon keeps its alpha
    EXPECT_EQ(alpha(open->getSecondaryIcon(), 1), 255);
    EXPECT_TRUE(open->getSecondaryIconTransparency() == NULL);
    WidgetCommand* close = widget->getCommandByName("IDC_CLOSE");
    EXPECT_STREQ(close->getHelp().c_str(), "one line");
    EXPECT_TRUE(close->getIcon() == NULL);

    for ( i = 0; i < 6; i++ ) {
        WidgetVariable* variable = widget->getVariableByName(names[i]);
        ASSERT_TRUE(variable != NULL);
        EXPECT_STREQ(variable->getType().c_str(), types[i]);
    }
    EXPECT_STREQ(widget->getVariableByName("radius")->getValidRange().c_str(), "[0, 1]");
    EXPECT_STREQ(widget->getVariableByName("radius")->getInitialvalue().c_str(), "0.5");
    EXPECT_TRUE(widget->getVariableByName("unknown") == NULL);
    EXPECT_TRUE(widget->getVariableByName("untyped") == NULL);

    WidgetMenu* menubar = widget->getMenubar();
    EXPECT_STREQ(menubar->getName().c_str(), "GLOBAL");
    WidgetMenu* file = (WidgetMenu*)menubar->getChildren().get(0);
    // The menus inside the menubar are registered as popups too
    EXPECT_TRUE(widget->getPopup("File") == file);
    EXPECT_TRUE(widget->getPopup("SCENE") != NULL);
    ASSERT_EQ(file->getChildren().size(), 2);
    WidgetMenuItem* openItem = (WidgetMenuItem*)file->getChildren().get(0);
    EXPECT_STREQ(openItem->getName().c_str(), "Open");
    EXPECT_STREQ(openItem->getAccelerator().c_str(), "Ctrl+O");
    EXPECT_STREQ(openItem->getCommandName().c_str(), "IDC_OPEN");
    EXPECT_TRUE(openItem->isChecked());
    EXPECT_TRUE(((WidgetMenuItem*)file->getChildren().get(1))->isSeparator());

    WidgetButtonGroup* tools = widget->getButtonGroup("TOOLS");
    EXPECT_TRUE(tools->isShowIconsSet());
    EXPECT_TRUE(tools->isShowTextSet());
    EXPECT_FALSE(tools->isShowTitleSet());
    EXPECT_EQ(tools->getDirection(), (int)WidgetButtonGroup::HORIZONTAL);
    ASSERT_EQ(tools->getCommands().size(), 1);
    EXPECT_TRUE(tools->getCommands().get(0) == open);
    WidgetButtonGroup* side = widget->getButtonGroup("SIDE");
    EXPECT_EQ(side->getDirection(), (int)WidgetButtonGroup::VERTICAL);
    EXPECT_FALSE(side->isShowIconsSet());

    WidgetDialog* options = widget->getDialogById("IDD_OPTIONS");
    EXPECT_STREQ(options->getName().c_str(), "Options");
    EXPECT_TRUE(options->isCollapsable());
    EXPECT_TRUE(options->getOrientation() == (double)WidgetDialog::ORIENTATION_HORIZONTAL);
    ASSERT_EQ(options->getPendingVariableNames().size(), 1);
    EXPECT_STREQ(options->getPendingVariableNames().get(0).c_str(), "radius");
    ASSERT_EQ(options->getPendingCommandNames().size(), 1);
    EXPECT_STREQ(options->getPendingCommandNames().get(0).c_str(), "IDC_OPEN");
    ASSERT_EQ(options->getPendingDialogRefNames().size(), 1);
    EXPECT_STREQ(options->getPendingDialogRefNames().get(0).c_str(), "IDD_COLORS");
    ASSERT_EQ(options->getChildren().size(), 1);
    WidgetDialog* inner = (WidgetDialog*)options->getChildren().get(0);
    EXPECT_STREQ(inner->getId().c_str(), "IDD_INNER");
    EXPECT_TRUE(inner->getOrientation() == (double)WidgetDialog::ORIENTATION_VERTICAL);
    EXPECT_FALSE(inner->isCollapsable());

    EXPECT_STREQ(widget->getMessage("IDM_HELLO").c_str(), "Hello");
    EXPECT_STREQ(widget->getMessage("IDM_COUNT").c_str(), "3");
    EXPECT_STREQ(widget->getMessage("IDM_RATIO").c_str(), "0.5");
    EXPECT_STREQ(widget->getMessage("IDM_MISSING").c_str(), "IDM_MISSING");
    delete widget;
}

TEST(GuiPersistenceTest, given_emptyDefinitions_when_importingThem_then_giveAnEmptyWidget)
{
    // 1. Arrange
    static const char* const sources[] = {"", "{}", "{\"commands\":{},\"variables\":3,\"menubar\":null,"
        "\"popups\":{},\"buttonGroups\":\"x\",\"dialogs\":{},\"messages\":[]}"};
    int i;

    for ( i = 0; i < 3; i++ ) {
        // Action
        Widget* widget = importGui(sources[i], ".");

        // Assert
        EXPECT_TRUE(widget->getMenubar() == NULL);
        EXPECT_EQ(widget->getDialogList().size(), 0);
        EXPECT_STREQ(widget->getMessage("IDM_HELLO").c_str(), "IDM_HELLO");
        delete widget;
    }
}

TEST(GuiPersistenceTest, given_partsWithoutTheirRequiredNames_when_importingThem_then_rejectsThem)
{
    // 1. Arrange
    static const char* const sources[] = {
        "{\"commands\":[{\"name\":\"Open\"}]}",
        "{\"variables\":[{\"id\":\"\",\"type\":\"double\"}]}",
        "{\"menubar\":{\"children\":[]}}",
        "{\"popups\":[{\"name\":null}]}",
        "{\"buttonGroups\":[{}]}",
        "{\"dialogs\":[{\"id\":\"a\",\"dialogs\":[{}]}]}"
    };
    int i;

    for ( i = 0; i < 6; i++ ) {
        // Action
        Widget* widget = importGui(sources[i], ".");

        // Assert
        // turboc port note: Java throws ExceptionWidgetBadName
        EXPECT_TRUE(widget == NULL);
    }
}

TEST(GuiPersistenceTest, given_malformedDefinitions_when_importingThem_then_rejectsThem)
{
    // 1. Arrange
    static const char* const sources[] = {
        "{\"commands\":[",
        "[x]",
        "{'messages':{}}",
        "{\"commands\":[],}",
        "{\"messages\":{\"IDM_COUNT\":01}}"
    };
    int i;

    for ( i = 0; i < 5; i++ ) {
        // Action
        Widget* widget = importGui(sources[i], ".");

        // Assert
        // turboc port note: Java throws JsonProcessingException
        EXPECT_TRUE(widget == NULL);
    }
}

TEST(GuiPersistenceTest, given_sharedEnglishDefinition_when_importingIt_then_readsItsMenusCommandsAndMessages)
{
    // 1. Arrange
    FileInputStream input(VITRAL_REPOSITORY_ROOT "/etc/gui/english.json");

    // Action
    Widget* widget = GuiPersistence::importAquynzaGui(&input, VITRAL_REPOSITORY_ROOT);
    input.close();

    // Assert
    EXPECT_STREQ(widget->getMenubar()->getName().c_str(), "GLOBAL");
    EXPECT_STREQ(widget->getCommandByName("IDC_FILE_QUIT")->getName().c_str(), "Exit");
    EXPECT_TRUE(widget->getPopup("ESCENA") != NULL);
    EXPECT_TRUE(widget->getPopup("File") != NULL);
    EXPECT_EQ(widget->getButtonGroup("GLOBAL")->getDirection(), (int)WidgetButtonGroup::HORIZONTAL);
    EXPECT_STREQ(widget->getMessage("IDM_VIEW_MENU").c_str(), "View");
    delete widget;
}

VITRAL_TEST_MAIN()
