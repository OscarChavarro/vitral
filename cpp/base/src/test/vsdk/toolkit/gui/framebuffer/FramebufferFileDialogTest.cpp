#include <gtest/gtest.h>

#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>

#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferDialog.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferFileDialog.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTheme.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTestSupport.h"

/**
The file dialog of the framebuffer GUI over a folder of its own:

    b.obj  c.txt  .hidden  inner/  inner/deep.obj  other/
*/
namespace {
class CountingListener : public FramebufferDialogListener {
public:
    int redraws;
    CountingListener() : redraws(0) {}
    void redrawBehind() override { redraws++; }
};

class FramebufferFileDialogTest : public ::testing::Test {
protected:
    std::string folder;
    MemoryFramebuffer surface;
    ScriptedInput input;
    java::String path;

    FramebufferFileDialogTest() : surface(640, 480) {}

    void SetUp() override {
        const char *temporary = std::getenv("TMPDIR");
        std::string name = std::string(temporary ? temporary : "/tmp") + "/framebufferFileDialogXXXXXX";
        ASSERT_NE(nullptr, mkdtemp(&name[0]));
        folder = FramebufferFileDialog::normalize(name.c_str()).c_str();
        ASSERT_EQ(0, mkdir((folder + "/inner").c_str(), 0700));
        ASSERT_EQ(0, mkdir((folder + "/other").c_str(), 0700));
        for (const char *file : {"/c.txt", "/b.obj", "/.hidden", "/inner/deep.obj"}) {
            FILE *created = std::fopen((folder + file).c_str(), "w");
            ASSERT_NE(nullptr, created);
            std::fclose(created);
        }
    }
    void TearDown() override {
        for (const char *file : {"/c.txt", "/b.obj", "/.hidden", "/inner/deep.obj"}) {
            std::remove((folder + file).c_str());
        }
        rmdir((folder + "/inner").c_str());
        rmdir((folder + "/other").c_str());
        rmdir(folder.c_str());
        EXPECT_EQ(0, surface.getNesting());
        EXPECT_EQ(0, input.pending());
    }

    void keys(const std::vector<int> &codes) {
        for (int code : codes) {
            input.add(keyPress(code));
        }
    }
    bool run(FramebufferFileDialog &dialog, FramebufferDialogListener *owner = nullptr) {
        dialog.setFolder(folder.c_str());
        return dialog.run(surface, input, FramebufferTheme::decwindows(2), owner, path);
    }
    // Forgets the texts drawn, before the next event
    void forget() {
        input.add([this]() {
            surface.getTexts().clear();
            return FramebufferEvent();
        });
    }
    void check(const std::function<void()> &assertion) {
        input.add([=]() {
            assertion();
            return FramebufferEvent();
        });
    }
    // Presses the button with the text, or a row. The texts drawn before the release may be forgotten
    void click(const char *text, int clicks = 1, bool forgetting = false) {
        input.add([=]() {
            const MemoryFramebuffer::DrawnText *drawn = surface.find(text);
            EXPECT_NE(nullptr, drawn) << text;
            return drawn ? press(drawn->x + 2, drawn->y + 5, 1, clicks) : FramebufferEvent();
        });
        input.add([=]() {
            const MemoryFramebuffer::DrawnText *drawn = surface.find(text);
            const FramebufferEvent event = drawn ? release(drawn->x + 2, drawn->y + 5) : FramebufferEvent();
            if (forgetting) {
                surface.getTexts().clear();
            }
            return event;
        });
    }
};

const int DOWN = KeyEvent::KEY_DOWN;
const int ENTER = KeyEvent::KEY_ENTER;
}

TEST(FramebufferFileDialogPathTest, given_paths_when_normalizingThem_then_haveNoDotsNorEmptyParts) {
    // 1. Arrange
    const char *paths[][2] = {{"/a/b/c", "/a/b/c"}, {"/a//b/./c/", "/a/b/c"}, {"/a/b/../c", "/a/c"},
                              {"/a/..", "/"},       {"/../../a", "/a"},       {"/", "/"}, {"", "/"}};
    for (const auto &c : paths) {
        // Action / Assert
        EXPECT_STREQ(c[1], FramebufferFileDialog::normalize(c[0]).c_str()) << c[0];
    }
}

TEST_F(FramebufferFileDialogTest, given_aFolder_when_openingTheDialog_then_listsItsFoldersAndThenItsFiles) {
    // 1. Arrange
    FramebufferFileDialog dialog("Open scene", false);
    check([this]() {
        const char *rows[] = {"../", "inner/", "other/", "b.obj", "c.txt"};
        for (int i = 0; i < 5; i++) {
            ASSERT_NE(nullptr, surface.find(rows[i])) << rows[i];
            EXPECT_EQ(surface.find(rows[0])->y + 18 * i, surface.find(rows[i])->y) << rows[i];
        }
        EXPECT_EQ(nullptr, surface.find(".hidden"));
        for (const char *text : {"Open scene", "Folder:", "Filter: *", "File name:", "Open", "Cancel"}) {
            EXPECT_NE(nullptr, surface.find(text)) << text;
        }
    });
    // Enter without a selection activates the default button, which has no name to open
    keys({ENTER, KeyEvent::KEY_ESC});

    // Action / Assert
    EXPECT_FALSE(run(dialog));
    EXPECT_TRUE(path.isEmpty());
    EXPECT_STREQ(folder.c_str(), dialog.getFolder().c_str());
}

TEST_F(FramebufferFileDialogTest, given_theKeyboard_when_choosingAFile_then_itsPathIsGiven) {
    // 1. Arrange
    FramebufferFileDialog dialog("Open", false);
    // From the parent folder to the first file
    keys({DOWN, DOWN, DOWN, DOWN});
    // Its name goes to the field, drawn after the list, whose last row is another one
    check([this]() { EXPECT_EQ("b.obj", surface.getTexts().back().text); });
    keys({ENTER});

    // Action / Assert
    EXPECT_TRUE(run(dialog));
    EXPECT_EQ(folder + "/b.obj", path.c_str());
}

TEST_F(FramebufferFileDialogTest, given_subfolders_when_activatingThem_then_entersAndGoesBack) {
    // 1. Arrange
    FramebufferFileDialog dialog("Open", false);
    keys({DOWN, DOWN, ENTER});
    check([this]() {
        EXPECT_NE(nullptr, surface.find("deep.obj"));
        surface.getTexts().clear();
    });
    // To the parent, and again inside with a double click
    keys({DOWN, ENTER});
    check([this]() { EXPECT_NE(nullptr, surface.find("c.txt")); });
    click("inner/", 1);
    click("inner/", 2);
    click("deep.obj");
    keys({ENTER});

    // Action / Assert
    EXPECT_TRUE(run(dialog));
    EXPECT_EQ(folder + "/inner/deep.obj", path.c_str());
    EXPECT_EQ(folder + "/inner", dialog.getFolder().c_str());
}

TEST_F(FramebufferFileDialogTest, given_filters_when_pressingTheirButton_then_cyclesThroughThem) {
    // 1. Arrange
    FramebufferFileDialog dialog("Open", false);
    dialog.addFilter(DialogFileFilter("obj", "Mesh"));
    dialog.addFilter(DialogFileFilter("txt", "Text"));
    click("Filter: *", 1, true);
    // The last redraw of the list has only what the filter accepts
    check([this]() {
        EXPECT_NE(nullptr, surface.find("Filter: Mesh (*.obj)"));
        EXPECT_NE(nullptr, surface.find("b.obj"));
        EXPECT_NE(nullptr, surface.find("inner/"));
        EXPECT_EQ(nullptr, surface.find("c.txt"));
    });
    forget();
    // The button has the focus
    keys({KeyEvent::KEY_SPACE});
    check([this]() {
        EXPECT_NE(nullptr, surface.find("Filter: Text (*.txt)"));
        EXPECT_NE(nullptr, surface.find("c.txt"));
        EXPECT_EQ(nullptr, surface.find("b.obj"));
    });
    forget();
    keys({KeyEvent::KEY_SPACE});
    check([this]() {
        EXPECT_NE(nullptr, surface.find("Filter: *"));
        EXPECT_NE(nullptr, surface.find("b.obj"));
        EXPECT_NE(nullptr, surface.find("c.txt"));
    });
    keys({KeyEvent::KEY_ESC});

    // Action / Assert
    EXPECT_FALSE(run(dialog));
}

TEST_F(FramebufferFileDialogTest, given_aNameTyped_when_saving_then_newFilesAreAcceptedAndFoldersEntered) {
    // 1. Arrange
    FramebufferFileDialog dialog("Save", true);
    // Save dialogs start in the name
    input.type(" inner ");
    keys({ENTER});
    check([this]() { EXPECT_NE(nullptr, surface.find("deep.obj")); });
    input.type("../new.obj");
    keys({ENTER});

    // Action / Assert
    EXPECT_TRUE(run(dialog));
    EXPECT_EQ(folder + "/new.obj", path.c_str());
    EXPECT_EQ(folder + "/inner", dialog.getFolder().c_str());
}

TEST_F(FramebufferFileDialogTest, given_anAbsoluteName_when_opening_then_onlyFilesThatExistAreAccepted) {
    // 1. Arrange
    FramebufferFileDialog dialog("Open", false);
    // The name is after the list
    keys({KeyEvent::KEY_TAB});
    input.type(folder + "/missing.obj");
    keys({ENTER});
    for (size_t i = 0; i < std::string("missing.obj").size(); i++) {
        keys({KeyEvent::KEY_BACKSPACE});
    }
    input.type("inner/deep.obj");
    keys({ENTER});

    // Action / Assert
    EXPECT_TRUE(run(dialog));
    EXPECT_EQ(folder + "/inner/deep.obj", path.c_str());
    EXPECT_EQ(folder, dialog.getFolder().c_str());
}

TEST_F(FramebufferFileDialogTest, given_theRootFolder_when_openingTheDialog_then_hasNoParent) {
    // 1. Arrange
    FramebufferFileDialog dialog("Open", false);
    dialog.setLabels("Abrir", "Cancelar", "Carpeta:", "Nombre:", "Filtro:");
    dialog.setFolder("/");
    CountingListener owner;
    FramebufferEvent resized;
    resized.setType(FramebufferEvent::Type::Resized);
    input.add(resized);
    check([this]() {
        EXPECT_EQ(nullptr, surface.find("../"));
        for (const char *text : {"/", "Abrir", "Cancelar", "Carpeta:", "Nombre:", "Filtro: *"}) {
            EXPECT_NE(nullptr, surface.find(text)) << text;
        }
    });
    keys({KeyEvent::KEY_ESC});

    // Action / Assert
    EXPECT_FALSE(dialog.run(surface, input, FramebufferTheme::decwindows(2), &owner, path));
    // The owner redraws the application behind the dialog
    EXPECT_EQ(1, owner.redraws);
    EXPECT_STREQ("/", dialog.getFolder().c_str());
}
