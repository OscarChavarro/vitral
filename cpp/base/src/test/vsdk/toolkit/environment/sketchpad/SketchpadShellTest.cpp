#include <cstdlib>

#include <gtest/gtest.h>
#include <unistd.h>

#include "java/io/FileOutputStream.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "jackson/databind/ObjectMapper.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadPanel.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

typedef SketchpadAction A;
typedef SketchpadButton B;

class SketchpadShellTest : public testing::Test {
  protected:
    java::String folder;
    SketchpadWorkspace *workspace;
    SketchpadShell *shell;

    void SetUp() override
    {
        char name[] = "/tmp/sketchpadShellXXXXXX";
        folder = mkdtemp(name);
        workspace = new SketchpadWorkspace(SketchpadSceneLibrary(folder, ""));
        shell = new SketchpadShell(*workspace, folder);
    }
    void TearDown() override
    {
        delete shell;
        delete workspace;
        EXPECT_EQ(0, system((java::String("rm -r ") + folder).c_str()));
    }
    const SketchpadModel &getModel() { return workspace->getUserSession().getDocument().getModel(); }
    int count(SketchpadEntityKind::Value kind)
    {
        int result = 0;
        const java::ArrayList<int> &ids =
            getModel().getPicture(workspace->getUserSession().getDocument().getCurrentPictureId())->getEntities();
        for ( long i = 0; i < ids.size(); i++ ) {
            result += getModel().isKind(ids.get(i), kind) ? 1 : 0;
        }
        return result;
    }
    void click(double x, double y)
    {
        shell->movePointer(x, y);
        shell->pressPointer(x, y);
        shell->releasePointer(x, y);
    }
    void type(const char *keys)
    {
        for ( const char *keyRef = keys; *keyRef != '\0'; keyRef++ ) {
            shell->pressKey(*keyRef);
        }
    }
    java::String getFirstLine() { return shell->getStatus().get(0L); }
};

TEST_F(SketchpadShellTest, given_everyAction_when_keysAreSearched_then_eachOneHasItsOwn)
{
    for ( int i = 0; i < A::KNOB_X; i++ ) {
        EXPECT_NE(0, A::getKey(i)) << A::getLabel(i);
        EXPECT_EQ(i, A::findKey(A::getKey(i))) << A::getLabel(i);
    }
    EXPECT_EQ(-1, A::findKey(0));
    EXPECT_EQ(-1, A::findKey('~'));
}

TEST_F(SketchpadShellTest, given_drawInThePanel_when_scopeIsClickedAndDragged_then_linesAreMadeAndMoved)
{
    // 1. Arrange
    shell->choose(B::DRAW);
    EXPECT_TRUE(shell->isLit(B::DRAW));

    // Action: two lines with a common corner
    click(-0.5, 0.0);
    click(0.5, 0.0);
    click(0.5, 0.0);
    click(0.5, 0.6);

    // Assert
    EXPECT_EQ(2, count(SketchpadEntityKind::LINE));
    EXPECT_EQ(3, count(SketchpadEntityKind::POINT));

    // Action: backspace leaves the button, and a drag moves the corner
    shell->pressKey(127);
    EXPECT_EQ(-1, shell->getArmedAction());
    shell->movePointer(0.5, 0.0);
    shell->pressPointer(0.5, 0.0);
    shell->movePointer(0.55, 0.02);
    shell->movePointer(0.7, 0.2);
    shell->releasePointer(0.7, 0.2);

    // Assert
    EXPECT_FALSE(workspace->getUserSession().getPen().isMoving());
    EXPECT_NEAR(0.7 * 3.5, getModel().get(2)->getX(), 1e-9);
    EXPECT_NEAR(0.2 * 3.5, getModel().get(2)->getY(), 1e-9);
}

TEST_F(SketchpadShellTest, given_drawing_when_savedAndLoadedWithTheKeys_then_lossesAreConfirmed)
{
    // 1. Arrange
    shell->movePointer(-0.5, 0.0);
    shell->pressKey('d');
    shell->movePointer(0.5, 0.0);
    shell->pressKey('s');

    // Action and assert
    type("Wone!\x7f\r");
    EXPECT_TRUE(workspace->getLibrary().exists(SketchpadSceneLibrary::SCENE, "one"));
    type("Wone\r");
    EXPECT_STREQ("IT EXISTS. REPLACE IT? Y / N", getFirstLine().c_str());
    type("y");
    EXPECT_STREQ("", getFirstLine().c_str());
    shell->movePointer(0.0, 0.0);
    shell->pressKey('x');
    EXPECT_EQ(0, count(SketchpadEntityKind::LINE));
    type("Rone\r");
    EXPECT_STREQ("LOSE THE CHANGES OF THIS DRAWING? Y / N", getFirstLine().c_str());
    type("n");
    EXPECT_EQ(0, count(SketchpadEntityKind::LINE));
    type("Rone\ry");
    EXPECT_EQ(1, count(SketchpadEntityKind::LINE));
    type("Vplot\r");
    EXPECT_EQ(0, access((folder + "/plot.svg").c_str(), R_OK));
}

TEST_F(SketchpadShellTest, given_dangerousActions_when_pressedOnce_then_nothingIsLost)
{
    shell->movePointer(-0.5, 0.0);
    shell->pressKey('d');
    shell->movePointer(0.5, 0.0);
    shell->pressKey('s');

    shell->pressKey('Q');
    EXPECT_FALSE(shell->isQuitting());
    shell->pressKey('a');
    shell->pressKey('Q');
    EXPECT_FALSE(shell->isQuitting());
    shell->pressKey('Q');
    EXPECT_TRUE(shell->isQuitting());
}

TEST_F(SketchpadShellTest, given_demo_when_userTouchesSomething_then_itPausesAndBackspaceEndsIt)
{
    // 1. Arrange
    type("Wa\r");
    type("Wb\r");
    SketchpadDemoPlayer &player = workspace->getPlayer();
    jackson::databind::JsonNode data;
    SketchpadCommandInterpreter interpreter(nullptr, workspace);
    jackson::databind::ObjectMapper mapper;
    EXPECT_TRUE(interpreter.execute("demo_save",
        mapper.readTree("{\"name\":\"historical\",\"scenes\":[{\"scene\":\"a\"},{\"scene\":\"b\"}]}"), data).isOk());

    // Action and assert
    type("D\r");
    EXPECT_EQ(SketchpadDemoPlayer::PLAYING, player.getState());
    EXPECT_TRUE(shell->isBusy());
    shell->pressKey('d');
    EXPECT_EQ(SketchpadDemoPlayer::PAUSED, player.getState());
    shell->pressKey(' ');
    EXPECT_EQ(SketchpadDemoPlayer::PLAYING, player.getState());
    click(0.1, 0.1);
    EXPECT_EQ(SketchpadDemoPlayer::PAUSED, player.getState());
    shell->pressKey('}');
    EXPECT_EQ(1, player.getSceneIndex());
    shell->pressKey(8);
    EXPECT_FALSE(player.isActive());
    EXPECT_FALSE(shell->isQuitting());
    EXPECT_EQ(0, count(SketchpadEntityKind::POINT));

    // Action and assert: escape ends the program, also from a demo
    type("D\r");
    EXPECT_TRUE(player.isActive());
    shell->pressKey(27);
    EXPECT_TRUE(shell->isQuitting());
}

TEST_F(SketchpadShellTest, given_escape_when_pressed_then_programEndsButNotFromATextNorWithChanges)
{
    // Action and assert: it leaves the text
    type("Wone");
    shell->pressKey(27);
    EXPECT_FALSE(shell->isQuitting());

    // Action and assert: with changes, the second time
    shell->movePointer(-0.5, 0.0);
    shell->pressKey('d');
    shell->pressKey(27);
    EXPECT_FALSE(shell->isQuitting());
    EXPECT_STREQ("again to confirm: QUIT", getFirstLine().c_str());
    shell->pressKey(27);
    EXPECT_TRUE(shell->isQuitting());
}

TEST_F(SketchpadShellTest, given_window_when_panelIsPlaced_then_allFitsAndIsFound)
{
    const int sizes[][2] = {{1600, 1024}, {1280, 720}, {1920, 1080}, {1300, 1000}};
    for ( const int(&size)[2] : sizes ) {
        SketchpadPanel panel;
        panel.setWindowSize(size[0], size[1]);
        bool found[A::COUNT] = {false};
        for ( int y = 0; y < size[1]; y += 3 ) {
            for ( int x = 0; x < size[0]; x += 5 ) {
                const int action = panel.find(x, y);
                if ( action >= 0 ) {
                    found[action] = true;
                    EXPECT_GT(java::Math::abs(x - 0.5 * size[0]), 0.5 * size[1]);
                }
            }
        }
        for ( int i = 0; i < SketchpadButton::COUNT; i++ ) {
            EXPECT_TRUE(found[i]) << A::getLabel(i);
        }
        EXPECT_TRUE(found[A::KNOB_TURN]);
        EXPECT_TRUE(found[A::QUIT]);
        if ( getenv("SKETCHPAD_PANEL") != nullptr && size[0] == 1600 ) {
            shell->choose(B::DRAW);
            RGBImageUncompressed image;
            image.init(size[0], size[1]);
            panel.draw(image, *shell);
            java::FileOutputStream file(getenv("SKETCHPAD_PANEL"));
            EXPECT_TRUE(ImagePersistence::exportPNG(file, &image));
        }
    }
    SketchpadPanel square;
    square.setWindowSize(700, 700);
    EXPECT_EQ(-1, square.find(5, 5));
}
