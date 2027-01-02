#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"
#include "vsdk/toolkit/render/BinaryTreeLayout.h"
#include "vsdk/toolkit/render/BinaryTreePainter.h"
#include "vsdk/toolkit/render/doom/DoomBspTreeSource.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `BinaryTreePainterTest`: a root (node 0) with two
leaves, seen at the scale 1 in a view of 200 x 100 pixels centered on the
root.
*/
static const double EPS = 1.0e-9;

static DoomBspTree tree()
{
    ArrayList<DoomBspNode> nodes;
    nodes.add(DoomBspNode(Vector2Di(0, 0), Vector2Di(0, 64), Bounds2Di(), Bounds2Di(), 5 | DoomBspNode::LEAF_FLAG,
                          6 | DoomBspNode::LEAF_FLAG));
    return DoomBspTree(nodes);
}

static ArrayList<Gizmo2DDrawList::Primitive> paint(const ColorRgb *const *selections, long selectionCount,
                                                   const ColorRgb *const *leafSelections, long leafSelectionCount,
                                                   double scale)
{
    Gizmo2DDrawList out;
    const DoomBspTree root = tree();
    const DoomBspTreeSource source(root);
    const BinaryTreeLayout layout(source);
    BinaryTreePainter::paintTree(&out, layout, selections, selectionCount, leafSelections, leafSelectionCount, 0.0,
                                 0.0, scale, 200.0, 100.0);
    return out.getPrimitivesInDrawingOrder();
}

static ArrayList<Gizmo2DDrawList::Primitive> paint(const ColorRgb *const *selections, long selectionCount,
                                                   double scale)
{
    return paint(selections, selectionCount, NULL, 0, scale);
}

TEST(BinaryTreePainterTest, ArcsThenBoxesWithTheirIndexes)
{
    // Action
    const ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(NULL, 0, 1.0);

    // Assert: two arcs, then a frame, a fill and a text for each of the three boxes
    ASSERT_EQ(primitives.size(), 2 + 3 * 3);
    EXPECT_TRUE(primitives.get(0).getKind() == Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(primitives.get(4).getX(0), 100.0, EPS);
    EXPECT_STREQ(primitives.get(4).getText().c_str(), "0");
    EXPECT_STREQ(primitives.get(7).getText().c_str(), "s6");
    EXPECT_STREQ(primitives.get(10).getText().c_str(), "s5");
    // The arc to the left leaf starts under the root and ends over the leaf
    EXPECT_NEAR(primitives.get(0).getY(0), 50.0 + BinaryTreeLayout::NODE_HEIGHT / 2.0, EPS);
}

TEST(BinaryTreePainterTest, ASelectedNodeHasAThickFrameOfItsColor)
{
    // Arrange
    const ColorRgb blue(0.0, 0.0, 1.0);
    const ColorRgb *selections[1];
    selections[0] = &blue;

    // Action
    const ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(selections, 1, 1.0);

    // Assert
    const Gizmo2DDrawList::Primitive &frame = primitives.get(2);
    EXPECT_NEAR(frame.getColor().getB(), 1.0, EPS);
    EXPECT_NEAR(frame.getX(0), 100.0 - BinaryTreeLayout::NODE_WIDTH / 2.0 - BinaryTreePainter::SELECTION_WIDTH,
                EPS);
}

TEST(BinaryTreePainterTest, ASelectedLeafHasAThickFrameOfItsColor)
{
    // Arrange: the leaf 6, the left child, is the second box
    const ColorRgb red(1.0, 0.0, 0.0);
    const ColorRgb *leafSelections[7];
    long i;
    for (i = 0; i < 7; i++)
    {
        leafSelections[i] = NULL;
    }
    leafSelections[6] = &red;

    // Action
    const ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(NULL, 0, leafSelections, 7, 1.0);

    // Assert: the frame of the root is not selected, the one of the leaf 6 is red and wider
    EXPECT_TRUE(primitives.get(2).getColor().getR() < 0.5);
    const Gizmo2DDrawList::Primitive &frame = primitives.get(5);
    EXPECT_NEAR(frame.getColor().getR(), 1.0, EPS);
    EXPECT_NEAR(frame.getX(1) - frame.getX(0), BinaryTreeLayout::LEAF_WIDTH + 2.0 * BinaryTreePainter::SELECTION_WIDTH,
                EPS);
}

TEST(BinaryTreePainterTest, SmallTextsAreLeftOutAndPixelsGoBackToTheDrawing)
{
    // Action
    const ArrayList<Gizmo2DDrawList::Primitive> primitives = paint(NULL, 0, 0.25);
    double point[2];
    BinaryTreePainter::toDrawing(150.0, 50.0, 0.0, 0.0, 0.25, 200.0, 100.0, point);

    // Assert
    EXPECT_EQ(primitives.size(), 2 + 3 * 2);
    EXPECT_NEAR(point[0], 200.0, EPS);
    EXPECT_NEAR(point[1], 0.0, EPS);
}

VITRAL_TEST_MAIN()
