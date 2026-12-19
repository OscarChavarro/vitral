#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/media/doom/DoomTextureLumpTestTextures.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomTextureLumpPainterTest`, with a measurer of 10
pixels per character.
*/
class TenPixelsTextMeasurer : public InputGizmo2DPainter::TextMeasurer {
  public:
    int getTextWidth(const String& text, int /*fontSize*/) const
    {
        return 10 * text.length();
    }

    int getTextHeight(int fontSize) const
    {
        return fontSize;
    }
};

static BOOLEAN hasLabel(const Gizmo2DDrawList& list, const char* text)
{
    const ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    long i;

    for ( i = 0; i < primitives.size(); i++ ) {
        if ( primitives.get(i).getText().equals(text) ) {
            return TRUE;
        }
    }
    return FALSE;
}

TEST(DoomTextureLumpPainterTest, TheLabelsTellTheNameTheKindTheSizesAndTheFrame)
{
    // Action
    const ArrayList<String> flat = DoomTextureLumpPainter::getLabels(DoomTextureLumpTestTextures::animatedFlat());
    const ArrayList<String> patch = DoomTextureLumpPainter::getLabels(DoomTextureLumpTestTextures::animatedWallPatch());
    const ArrayList<String> animation =
        DoomTextureLumpPainter::getAnimationLabels(DoomTextureLumpTestTextures::animatedWallPatch(), 2);

    // Assert
    EXPECT_EQ(4, flat.size());
    EXPECT_STREQ("NUKAGE2", flat.get(0).c_str());
    EXPECT_STREQ("Type: FLAT", flat.get(1).c_str());
    EXPECT_STREQ("4 x 4 pixels, 4096 bytes", flat.get(2).c_str());
    EXPECT_STREQ("Frame 2 of 3 of the animation NUKAGE", flat.get(3).c_str());
    EXPECT_EQ(5, patch.size());
    EXPECT_STREQ("Type: WALL PATCH", patch.get(1).c_str());
    EXPECT_STREQ("Patch of the wall texture SLADRIP2", patch.get(4).c_str());
    EXPECT_STREQ("Animation SLADRIP: 3 frames of 8 tics", animation.get(0).c_str());
    EXPECT_STREQ("Frame 3: WALL57_4 of SLADRIP3", animation.get(1).c_str());
}

TEST(DoomTextureLumpPainterTest, TheTextureIsAtItsOwnSizeInTheUpperRightCornerAndEnlargedAtItsLeft)
{
    // Arrange: the widest label, "64 x 64 pixels, 4360 bytes", is 260 pixels wide
    const DoomTextureLump texture = DoomTextureLumpTestTextures::stillWallPatch(64, 64);
    const TenPixelsTextMeasurer measurer;
    long mini[4];
    long big[4];

    // Action
    DoomTextureLumpPainter::calculateRectangle(texture, DoomTextureLumpPainter::MINI, 0, 1000, 700, &measurer, mini);
    DoomTextureLumpPainter::calculateRectangle(texture, DoomTextureLumpPainter::BIG, 0, 1000, 700, &measurer, big);
    const long scale = DoomTextureLumpPainter::getScale(texture, 1000, 700, &measurer);

    // Assert: under its three lines, at the right margin; the room at the left of the column is 668 x 626
    // pixels, from (24, 24), where 9 times fits
    EXPECT_EQ(1000 - 24 - 64, mini[0]);
    EXPECT_EQ(24 + 3 * 26, mini[1]);
    EXPECT_EQ(1000 - 24, mini[2]);
    EXPECT_EQ(24 + 3 * 26 + 64, mini[3]);
    EXPECT_EQ(9, scale);
    EXPECT_EQ(70, big[0]);
    EXPECT_EQ(49, big[1]);
    EXPECT_EQ(70 + 576, big[2]);
    EXPECT_EQ(49 + 576, big[3]);
    EXPECT_STREQ("Scale 9:1", DoomTextureLumpPainter::getScaleLabel(scale).c_str());
}

TEST(DoomTextureLumpPainterTest, TheAnimationPlaysUnderTheTextureAtItsOwnSize)
{
    // Arrange
    const DoomTextureLump texture = DoomTextureLumpTestTextures::animatedFlat();
    const TenPixelsTextMeasurer measurer;
    Gizmo2DDrawList list;
    long animation[4];

    // Action: at the tic 8 it shows NUKAGE3
    DoomTextureLumpPainter::calculateRectangle(texture, DoomTextureLumpPainter::ANIMATION, 8, 1000, 700, &measurer,
                                               animation);
    DoomTextureLumpPainter::paint(&list, texture, 8, 1000, 700, &measurer);

    // Assert: under the four lines and the picture of the texture, the gap and its two lines, at the right margin
    EXPECT_EQ(1000 - 24 - 4, animation[0]);
    EXPECT_EQ(24 + 4 * 26 + 4 + 24 + 2 * 26, animation[1]);
    EXPECT_EQ(1000 - 24, animation[2]);
    EXPECT_EQ(24 + 4 * 26 + 4 + 24 + 2 * 26 + 4, animation[3]);
    EXPECT_TRUE(hasLabel(list, "Frame 3: NUKAGE3"));
}

TEST(DoomTextureLumpPainterTest, TheLabelsOfASpriteTellItsFrameItsAngleAndItsOffsets)
{
    // Arrange: the frame A of TROO, seen from the angle 2 and, mirrored, from the angle 8
    ArrayList<String> names;
    names.add(String("TROOA2A8"));
    ArrayList<DoomPicture> frames;
    frames.add(DoomTextureLumpTestTextures::pictureOf(40, 55, 17, 50));
    ArrayList<BOOLEAN> mirrored;
    mirrored.add(FALSE);
    const DoomTextureLump still(String("TROOA2A8"), DoomTextureLump::SPRITE, 1564, String("TROO"), names,
                                ArrayList<String>(), frames, 0, 2, mirrored);

    // Action
    const ArrayList<String> sprite =
        DoomTextureLumpPainter::getLabels(DoomTextureLumpTestTextures::animatedSprite());
    const ArrayList<String> animation =
        DoomTextureLumpPainter::getAnimationLabels(DoomTextureLumpTestTextures::animatedSprite(), 0);
    const ArrayList<String> stillLabels = DoomTextureLumpPainter::getLabels(still);

    // Assert
    ASSERT_EQ(6, sprite.size());
    EXPECT_STREQ("SARGE8", sprite.get(0).c_str());
    EXPECT_STREQ("Type: SPRITE", sprite.get(1).c_str());
    EXPECT_STREQ("2 x 3 pixels, 500 bytes", sprite.get(2).c_str());
    EXPECT_STREQ("Sprite SARG, frame E, angle 8", sprite.get(3).c_str());
    EXPECT_STREQ("Offsets: left 1, top 3", sprite.get(4).c_str());
    EXPECT_STREQ("Frame 2 of 2 of SARG from the angle 8", sprite.get(5).c_str());
    EXPECT_STREQ("Sprite SARG from the angle 8: 2 frames of 8 tics", animation.get(0).c_str());
    EXPECT_STREQ("Frame A: SARGA2A8 mirrored", animation.get(1).c_str());
    ASSERT_EQ(5, stillLabels.size());
    EXPECT_STREQ("Sprite TROO, frame A, angle 2 and angle 8 mirrored", stillLabels.get(3).c_str());
    EXPECT_STREQ("Offsets: left 17, top 50", stillLabels.get(4).c_str());
}

TEST(DoomTextureLumpPainterTest, TheLabelsOfAPictureOfTheHudTellItsOffsets)
{
    // Arrange
    ArrayList<String> names;
    names.add(String("STFST01"));
    ArrayList<DoomPicture> frames;
    frames.add(DoomTextureLumpTestTextures::pictureOf(24, 29, -5, -2));
    const DoomTextureLump face(String("STFST01"), DoomTextureLump::HUD, 808, String(""), names,
                               ArrayList<String>(), frames, 0);

    // Action
    const ArrayList<String> labels = DoomTextureLumpPainter::getLabels(face);

    // Assert
    ASSERT_EQ(4, labels.size());
    EXPECT_STREQ("Type: HUD", labels.get(1).c_str());
    EXPECT_STREQ("Offsets: left -5, top -2", labels.get(3).c_str());
}

TEST(DoomTextureLumpPainterTest, TheFramesOfASpriteStandOnTheirOriginWhichHasACyanCross)
{
    // Arrange: the box of both frames goes from 1 to the left of the origin to 3 to its right, and from 5 above
    // it to 1 under it; the lines of ANIMATION start under the six lines and the picture of the sprite, and the
    // gap
    const DoomTextureLump sprite = DoomTextureLumpTestTextures::animatedSprite();
    const TenPixelsTextMeasurer measurer;
    Gizmo2DDrawList list;
    const long originX = 1000 - 24 - 4 + 1;
    const long originY = 24 + 6 * 26 + 3 + 24 + 2 * 26 + 5;

    // Action: SARGE8 at the tic 0, SARGA2A8 mirrored at the tic 8
    long own[4];
    long other[4];
    DoomTextureLumpPainter::calculateRectangle(sprite, DoomTextureLumpPainter::ANIMATION, 0, 1000, 700, &measurer,
                                               own);
    DoomTextureLumpPainter::calculateRectangle(sprite, DoomTextureLumpPainter::ANIMATION, 8, 1000, 700, &measurer,
                                               other);
    DoomTextureLumpPainter::paint(&list, sprite, 0, 1000, 700, &measurer);

    // Assert: each frame at its offsets from the origin; two lines of a cross in BIG and two in ANIMATION
    EXPECT_EQ(originX - 1, own[0]);
    EXPECT_EQ(originY - 3, own[1]);
    EXPECT_EQ(originX + 1, own[2]);
    EXPECT_EQ(originY, own[3]);
    EXPECT_EQ(originX - 1, other[0]);
    EXPECT_EQ(originY - 5, other[1]);
    EXPECT_EQ(originX + 3, other[2]);
    EXPECT_EQ(originY + 1, other[3]);
    int cyanLines = 0;
    const ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    long i;
    for ( i = 0; i < primitives.size(); i++ ) {
        const ColorRgb& color = primitives.get(i).getColor();
        if ( color.r() == 0.0 && color.g() == 1.0 && color.b() == 1.0 ) {
            cyanLines++;
        }
    }
    EXPECT_EQ(4, cyanLines);
}

VITRAL_TEST_MAIN()
