#include <cstring>
#include <memory>
#include <string>
#include <gtest/gtest.h>
#include "java/io/ByteArrayInputStream.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/widget/Widget.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalog.h"
#include "vsdk/toolkit/gui/widget/WidgetCatalogCategory.h"
#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/gui/widget/WidgetMode.h"
#include "vsdk/toolkit/gui/widget/WidgetModePanel.h"
#include "vsdk/toolkit/io/gui/GuiPersistence.h"

static const char *const DEFINITION = R"({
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
})";

static std::unique_ptr<Widget> load() {
    java::ByteArrayInputStream source(reinterpret_cast<const unsigned char *>(DEFINITION),
        static_cast<int>(std::strlen(DEFINITION)));
    return std::unique_ptr<Widget>(GuiPersistence::importAquynzaGui(&source, ""));
}

static std::string idsOf(WidgetCatalog *catalog) {
    const java::ArrayList<WidgetCommand *> items = catalog->getPageItems();
    std::string ids;
    for ( long i = 0; i < items.size(); i++ ) {
        ids += std::string(i > 0 ? " " : "") + items.get(i)->getId().c_str();
    }
    return ids;
}

TEST(WidgetCatalogTest, given_aDefinition_when_imported_then_commandsHaveTheirState) {
    const std::unique_ptr<Widget> gui = load();

    const WidgetCommand *build = gui->getCommandByName("build");
    const WidgetCommand *light = gui->getCommandByName("light");
    EXPECT_STREQ(build->getIconOutline().c_str(), "M0 0h24");
    EXPECT_STREQ(build->getShortcut().c_str(), "1");
    EXPECT_TRUE(build->isEnabled());
    EXPECT_TRUE(light->getShortcut().isEmpty());
    EXPECT_FALSE(light->isEnabled());
    EXPECT_STREQ(light->getDisabledReason().c_str(), "There are no lights");
}

TEST(WidgetCatalogTest, given_aCatalog_when_pagesTurn_then_theyStayInsideTheCategory) {
    const std::unique_ptr<Widget> gui = load();
    WidgetCatalog *catalog = gui->getCatalog("PIECES");

    EXPECT_EQ(catalog->getPageCount(), 2);
    EXPECT_EQ(idsOf(catalog), "a b");
    catalog->turnPage(5);
    EXPECT_EQ(catalog->getPage(), 1);
    EXPECT_EQ(idsOf(catalog), "c");
    catalog->setPageSize(1);
    EXPECT_EQ(catalog->getPage(), 2);
    EXPECT_EQ(idsOf(catalog), "c");
    catalog->turnPage(-9);
    EXPECT_EQ(catalog->getPage(), 0);
    EXPECT_TRUE(catalog->setCurrentCategory("second"));
    EXPECT_EQ(idsOf(catalog), "d");
    EXPECT_FALSE(catalog->setCurrentCategory("third"));
    EXPECT_STREQ(catalog->getCurrentCategory()->getName().c_str(), "second");
}

TEST(WidgetCatalogTest, given_aCatalog_when_anItemIsChosen_then_itIsTheOnlyActiveOneAndIsShown) {
    const std::unique_ptr<Widget> gui = load();
    WidgetCatalog *catalog = gui->getCatalog("PIECES");
    catalog->chooseItem("a");

    EXPECT_TRUE(catalog->chooseItem("c"));
    EXPECT_STREQ(catalog->getChosenItem()->getId().c_str(), "c");
    EXPECT_FALSE(gui->getCommandByName("a")->isActive());
    EXPECT_EQ(catalog->getPage(), 1);
    gui->getCommandByName("d")->setDisabledReason("Not now");
    EXPECT_FALSE(catalog->chooseItem("d"));
    EXPECT_FALSE(catalog->chooseItem("missing"));
    EXPECT_STREQ(catalog->getChosenItem()->getId().c_str(), "c");
    catalog->chooseItem("");
    EXPECT_EQ(catalog->getChosenItem(), nullptr);
}

TEST(WidgetCatalogTest, given_aModePanel_when_theModeChanges_then_oneIsActiveAndNoneIsDisabled) {
    const std::unique_ptr<Widget> gui = load();
    WidgetModePanel *panel = gui->getModePanel("MODES");

    EXPECT_EQ(panel->getModes().size(), 3);
    EXPECT_STREQ(panel->getActiveMode()->getCommand()->getId().c_str(), "build");
    ASSERT_EQ(panel->getActiveMode()->getButtonGroupNames().size(), 1);
    EXPECT_STREQ(panel->getActiveMode()->getButtonGroupNames().get(0).c_str(), "TOOLS");
    EXPECT_STREQ(panel->getActiveMode()->getCatalogName().c_str(), "PIECES");
    EXPECT_FALSE(panel->setActiveMode("light"));
    EXPECT_TRUE(panel->setActiveMode("sound"));
    EXPECT_STREQ(panel->getActiveMode()->getCommand()->getId().c_str(), "sound");
    EXPECT_FALSE(gui->getCommandByName("build")->isActive());
}

TEST(WidgetCatalogTest, given_noDefinition_when_asked_then_thereAreNone) {
    const Widget gui;

    EXPECT_EQ(gui.getCatalog("PIECES"), nullptr);
    EXPECT_EQ(gui.getModePanel("MODES"), nullptr);
}
