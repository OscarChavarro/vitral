#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/gui/widget/WidgetCommand.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

/**
Turbo C++ port of `java/base/src/test/vsdk/toolkit/gui/widget/WidgetCommandTest.java`.
A command owns its images.
*/
/// An opaque icon of the size given, of a dark red
static RGBAImageUncompressed* icon(int xSize, int ySize)
{
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    image->init(xSize, ySize);
    int x;
    int y;
    for ( y = 0; y < ySize; y++ ) {
        for ( x = 0; x < xSize; x++ ) {
            image->putPixel(x, y, (char)100, (char)0, (char)0, (char)255);
        }
    }
    return image;
}

/// A mask whose pixel (x, y) is (30 x, 60 y, 90)
static RGBImageUncompressed* mask(int xSize, int ySize)
{
    RGBImageUncompressed* image = new RGBImageUncompressed();
    image->init(xSize, ySize);
    int x;
    int y;
    for ( y = 0; y < ySize; y++ ) {
        for ( x = 0; x < xSize; x++ ) {
            image->putPixel(x, y, (char)(30 * x), (char)(60 * y), (char)90);
        }
    }
    return image;
}

static int alpha(const RGBAImageUncompressed* image, int x, int y)
{
    RGBAPixel* pixel = image->getPixel(x, y);
    int value = pixel->getA() & 0xFF;
    delete pixel;
    return value;
}

static int red(const RGBAImageUncompressed* image, int x, int y)
{
    RGBAPixel* pixel = image->getPixel(x, y);
    int value = pixel->getR() & 0xFF;
    delete pixel;
    return value;
}


TEST(WidgetCommandTest, given_iconsAndMasks_when_applyingTheTransparencies_then_alphaIsTheGrayOfTheMask)
{
    // 1. Arrange
    // The masks are smaller than the icons: the rest of the icon is kept
    WidgetCommand command;
    command.setIcon(icon(3, 2));
    command.setIconTransparency(mask(2, 2));
    command.setSecondaryIcon(icon(2, 3));
    command.setSecondaryIconTransparency(mask(2, 1));

    // Action
    command.applyTransparency();
    command.applySecondTransparency();

    // Assert
    const RGBAImageUncompressed* first = command.getIcon();
    EXPECT_EQ(alpha(first, 0, 0), 30);
    EXPECT_EQ(alpha(first, 1, 0), 40);
    EXPECT_EQ(alpha(first, 0, 1), 50);
    EXPECT_EQ(alpha(first, 1, 1), 60);
    EXPECT_EQ(alpha(first, 2, 1), 255);
    EXPECT_EQ(red(first, 1, 1), 100);
    const RGBAImageUncompressed* second = command.getSecondaryIcon();
    EXPECT_EQ(alpha(second, 1, 0), 40);
    EXPECT_EQ(alpha(second, 1, 1), 255);
}

TEST(WidgetCommandTest, given_commandWithoutIconsOrMasks_when_applyingTheTransparencies_then_doesNothing)
{
    // 1. Arrange
    WidgetCommand withoutMasks;
    withoutMasks.setIcon(icon(1, 1));
    withoutMasks.setSecondaryIcon(icon(1, 1));
    WidgetCommand withoutIcons;
    withoutIcons.setIconTransparency(mask(1, 1));
    withoutIcons.setSecondaryIconTransparency(mask(1, 1));

    // Action
    withoutMasks.applyTransparency();
    withoutMasks.applySecondTransparency();
    withoutIcons.applyTransparency();
    withoutIcons.applySecondTransparency();

    // Assert
    EXPECT_EQ(alpha(withoutMasks.getIcon(), 0, 0), 255);
    EXPECT_EQ(alpha(withoutMasks.getSecondaryIcon(), 0, 0), 255);
    EXPECT_EQ(withoutIcons.getIcon(), 0);
    EXPECT_EQ(withoutIcons.getSecondaryIcon(), 0);
}

TEST(WidgetCommandTest, given_texts_when_settingThem_then_areKeptAndTheHelpGrows)
{
    // 1. Arrange
    WidgetCommand command;

    // Action
    command.setId("IDC_OPEN");
    command.setName("Open");
    command.setBrief("Opens a scene");
    command.appendToHelp("<b>Open</b>");
    command.appendToHelp(" a file");

    // Assert
    EXPECT_STREQ(command.getId().c_str(), "IDC_OPEN");
    EXPECT_STREQ(command.getName().c_str(), "Open");
    EXPECT_STREQ(command.getBriefDescription().c_str(), "Opens a scene");
    EXPECT_STREQ(command.getHelp().c_str(), "<b>Open</b> a file");

    // Action
    command.setHelp("Replaced");

    // Assert
    EXPECT_STREQ(command.getHelp().c_str(), "Replaced");
}

TEST(WidgetCommandTest, given_commandsWithAndWithoutIcon_when_printingThem_then_describeTheIcon)
{
    // 1. Arrange
    WidgetCommand command;
    command.setId("IDC_OPEN");
    command.setName("Open");
    command.setBrief("Opens a scene");

    // Action
    String withoutIcon = command.toString();
    command.setIcon(icon(16, 8));
    String withIcon = command.toString();

    // Assert
    EXPECT_STREQ(withoutIcon.c_str(),
        "  - Command [IDC_OPEN]:\n"
        "    . Name: Open\n"
        "    . Brief description: Opens a scene\n"
        "    . No icon image\n");
    EXPECT_TRUE(withIcon.endsWith("    . Icon image of size (16, 8)\n"));
}

VITRAL_TEST_MAIN()
