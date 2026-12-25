#include <gtest/gtest.h>

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/framebuffer/Framebuffer.h"
#include "vsdk/toolkit/render/framebuffer/FramebufferGizmo2DDrawListRenderer.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
Draws lists of primitives on a surface in memory and checks its pixels. The
framebuffer GUI is only in the C++ ports.
*/
namespace {

const uint32_t R = 0xFF0000;
const uint32_t B = 0x0000FF;
const ColorRgb RED(1, 0, 0);
const ColorRgb BLUE(0, 0, 1);

class MemorySurface : public Framebuffer {
private:
    static const int WIDTH = 8;
    static const int HEIGHT = 6;
    uint32_t pixels[WIDTH * HEIGHT];
    bool readable;

public:
    std::vector<std::string> texts;
    int openDrawings;
    int drawings;

    explicit MemorySurface(bool inReadable) : readable(inReadable), openDrawings(0), drawings(0)
    {
        for ( int i = 0; i < WIDTH * HEIGHT; i++ ) {
            pixels[i] = 0;
        }
    }

    int width() const override { return WIDTH; }
    int height() const override { return HEIGHT; }
    int bitsPerPixel() const override { return 24; }
    int fontWidth() const override { return 6; }
    int fontHeight() const override { return 10; }
    int textWidth(const char* text, int n) const override
    {
        return 6 * (n < 0 ? (int)strlen(text) : n);
    }
    void setClip(int, int, int, int) override {}
    void resetClip() override {}

    void pixel(int x, int y, uint32_t color) override
    {
        EXPECT_EQ(1, openDrawings);
        if ( x >= 0 && y >= 0 && x < WIDTH && y < HEIGHT ) {
            pixels[y * WIDTH + x] = color;
        }
    }

    uint32_t nativePixel(int x, int y) const override { return pixels[y * WIDTH + x]; }
    void putNativePixel(int x, int y, uint32_t value) override { pixel(x, y, value); }

    void line(int x0, int y0, int x1, int y1, uint32_t color) override
    {
        const int n = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        for ( int i = 0; i <= n; i++ ) {
            pixel(n == 0 ? x0 : x0 + (x1 - x0) * i / n, n == 0 ? y0 : y0 + (y1 - y0) * i / n, color);
        }
    }

    void fillRectangle(int x, int y, int w, int h, uint32_t color) override
    {
        for ( int j = y; j < y + h; j++ ) {
            for ( int i = x; i < x + w; i++ ) {
                pixel(i, j, color);
            }
        }
    }

    void rectangle(int, int, int, int, uint32_t) override {}

    void text(int x, int y, const char* text, uint32_t color) override
    {
        texts.push_back(std::string(text) + "@" + std::to_string(x) + "," + std::to_string(y) +
            "#" + std::to_string(color));
    }

    bool readImage(int x, int y, int w, int h, uint32_t* rgb) const override
    {
        for ( int j = 0; readable && j < h; j++ ) {
            for ( int i = 0; i < w; i++ ) {
                rgb[j * w + i] = nativePixel(x + i, y + j);
            }
        }
        return readable;
    }

    void beginDrawing() override { openDrawings++; drawings++; }
    void endDrawing() override { openDrawings--; }

    /** A row after another: '.' black, 'R' red, 'B' blue, '?' other colors. */
    std::string toText() const
    {
        std::string out;
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                const uint32_t p = nativePixel(x, y);
                out += p == 0 ? '.' : p == R ? 'R' : p == B ? 'B' : '?';
            }
            out += '\n';
        }
        return out;
    }
};

void addRectangle(Gizmo2DDrawList& list, double x0, double y0, double x1, double y1, double depth,
                  const ColorRgb& color, double opacity)
{
    java::ArrayList<double> x;
    java::ArrayList<double> y;
    x.add(x0); x.add(x1); x.add(x1); x.add(x0);
    y.add(y0); y.add(y0); y.add(y1); y.add(y1);
    list.addPolygon(x, y, depth, color, opacity);
}

const char* EMPTY = "........\n........\n........\n........\n........\n........\n";

}

TEST(FramebufferGizmo2DDrawListRendererTest, given_opaquePolygons_when_drawn_then_theNearestIsOverTheOtherWithItsEdges)
{
    // 1. Arrange: the near one is added first
    MemorySurface surface(true);
    Gizmo2DDrawList list;
    addRectangle(list, 2, 1, 4, 3, 0.1, RED, 1.0);
    addRectangle(list, 0, 0, 3, 2, 0.9, BLUE, 1.0);

    // Action: with the viewport at the pixel (1, 1) of the surface
    FramebufferGizmo2DDrawListRenderer::draw(surface, list, 1, 1);

    // Assert
    EXPECT_EQ("........\n.BBBB...\n.BBRRR..\n.BBRRR..\n...RRR..\n........\n", surface.toText());
    EXPECT_EQ(1, surface.drawings);
    EXPECT_EQ(0, surface.openDrawings);
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_emptyList_when_drawn_then_theSurfaceIsNotUsed)
{
    // 1. Arrange
    MemorySurface surface(true);

    // Action
    FramebufferGizmo2DDrawListRenderer::draw(surface, Gizmo2DDrawList(), 0, 0);

    // Assert
    EXPECT_EQ(EMPTY, surface.toText());
    EXPECT_EQ(0, surface.drawings);
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_translucentPolygon_when_surfaceIsReadable_then_itIsBlendedOncePerPixel)
{
    // 1. Arrange: half red over blue, and over black in its last columns
    MemorySurface surface(true);
    Gizmo2DDrawList list;
    addRectangle(list, 0, 0, 3, 5, 0.9, BLUE, 1.0);
    addRectangle(list, 2, 1, 20, 3, 0.1, RED, 0.5);
    addRectangle(list, 0, 0, 7, 5, 0.0, RED, 0.0);

    // Action
    FramebufferGizmo2DDrawListRenderer::draw(surface, list, 0, 0);

    // Assert
    EXPECT_EQ("BBBB....\nBB??????\nBB??????\nBBBB....\nBBBB....\nBBBB....\n", surface.toText());
    for ( int y = 1; y < 3; y++ ) {
        for ( int x = 2; x < 8; x++ ) {
            EXPECT_EQ(x < 4 ? 0x800080U : 0x800000U, surface.nativePixel(x, y)) << x << ", " << y;
        }
    }
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_translucentPolygon_when_surfaceIsNotReadable_then_itIsDithered)
{
    // 1. Arrange
    MemorySurface half(false);
    MemorySurface little(false);
    Gizmo2DDrawList halfList;
    Gizmo2DDrawList littleList;
    addRectangle(halfList, 0, 0, 7, 4, 0, RED, 0.5);
    addRectangle(littleList, 0, 0, 7, 6, 0, RED, 1.0 / 16);

    // Action
    FramebufferGizmo2DDrawListRenderer::draw(half, halfList, 0, 0);
    FramebufferGizmo2DDrawListRenderer::draw(little, littleList, 0, 0);

    // Assert: 1 of each 2 pixels, and 1 of each 16
    EXPECT_EQ("R.R.R.R.\n.R.R.R.R\nR.R.R.R.\n.R.R.R.R\n........\n........\n", half.toText());
    EXPECT_EQ("R...R...\n........\n........\n........\nR...R...\n........\n", little.toText());
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_translucentPolygonOfTwoVertices_when_drawn_then_nothingIsDrawn)
{
    // 1. Arrange
    MemorySurface surface(true);
    Gizmo2DDrawList list;
    java::ArrayList<double> xy;
    xy.add(1);
    xy.add(4);
    list.addPolygon(xy, xy, 0, RED, 0.5);

    // Action
    FramebufferGizmo2DDrawListRenderer::draw(surface, list, 0, 0);

    // Assert
    EXPECT_EQ(EMPTY, surface.toText());
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_lines_when_drawn_then_theWideOnesAreQuadsAroundThem)
{
    // 1. Arrange
    MemorySurface thin(true);
    MemorySurface wide(true);
    Gizmo2DDrawList thinList;
    Gizmo2DDrawList wideList;
    thinList.addLine(1, 1, 5, 1, 0, RED, 0.2);
    thinList.addOverlayLine(6, 0, 6, 5, BLUE, 1);
    // A point has no direction for its width
    thinList.addOverlayLine(3, 4, 3, 4, BLUE, 4);
    wideList.addLine(1, 3, 5, 3, 0, RED, 2);

    // Action
    FramebufferGizmo2DDrawListRenderer::draw(thin, thinList, 0, 0);
    FramebufferGizmo2DDrawListRenderer::draw(wide, wideList, 0, 0);

    // Assert
    EXPECT_EQ("......B.\n.RRRRRB.\n......B.\n......B.\n...B..B.\n......B.\n", thin.toText());
    EXPECT_EQ("........\n........\n.RRRRR..\n.RRRRR..\n.RRRRR..\n........\n", wide.toText());
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_labels_when_drawn_then_theyArePlacedByTheirAlignment)
{
    // 1. Arrange: the font has characters of 6 x 10 pixels
    MemorySurface surface(true);
    Gizmo2DDrawList list;
    list.addOverlayLabel(20, 40, java::String("abc"), RED, 99, Gizmo2DDrawList::Alignment::LOWER_LEFT);
    list.addOverlayLabel(20, 40, java::String("abcd"), BLUE, 99, Gizmo2DDrawList::Alignment::CENTER);

    // Action
    FramebufferGizmo2DDrawListRenderer::draw(surface, list, 100, 200);

    // Assert
    ASSERT_EQ(2U, surface.texts.size());
    EXPECT_EQ("abc@120,230#" + std::to_string(R), surface.texts[0]);
    EXPECT_EQ("abcd@108,235#" + std::to_string(B), surface.texts[1]);
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_texts_when_measured_then_theFontOfTheSurfaceIsUsed)
{
    // 1. Arrange
    MemorySurface surface(true);
    const FramebufferGizmo2DDrawListRenderer::TextMeasurer measurer(surface);

    // Action / Assert
    EXPECT_EQ(24, measurer.getTextWidth(java::String("text"), 14));
    EXPECT_EQ(24, measurer.getTextWidth(java::String("text"), 50));
    EXPECT_EQ(10, measurer.getTextHeight(50));
}

TEST(FramebufferGizmo2DDrawListRendererTest, given_colors_when_packed_then_channelsAreRoundedAndClamped)
{
    // Action / Assert
    EXPECT_EQ(0xFF0080U, FramebufferGizmo2DDrawListRenderer::packed(ColorRgb(1, 0, 0.5)));
    EXPECT_EQ(0xFF0001U, FramebufferGizmo2DDrawListRenderer::packed(ColorRgb(7, -2, 1.0 / 255)));
}
