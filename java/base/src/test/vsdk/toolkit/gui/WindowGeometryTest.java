package vsdk.toolkit.gui;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The X11 geometry syntax of `-geometry`, with the cases of XParseGeometry
*/
class WindowGeometryTest
{
    private static WindowGeometry parsed(String text)
    {
        WindowGeometry[] geometry = {new WindowGeometry()};
        expectTrue(WindowGeometry.parse(text, geometry), text);
        return geometry[0];
    }

    @Test
    void fullGeometry()
    {
        // Act
        final WindowGeometry geometry = parsed("400x300+50+60");

        // Assert
        expectTrue(geometry.isWidthGiven());
        expectTrue(geometry.isHeightGiven());
        expectTrue(geometry.isXGiven());
        expectTrue(geometry.isYGiven());
        expectFalse(geometry.isXNegative());
        expectEq(400, geometry.getWidth());
        expectEq(300, geometry.getHeight());
        expectEq(50, geometry.getX());
        expectEq(60, geometry.getY());
        expectEq("400x300+50+60", geometry.toString());
    }

    @Test
    void partsMayBeMissing()
    {
        // XParseGeometry cases: size only, place only, width only, height only
        final WindowGeometry size = parsed("=800X600");
        final WindowGeometry place = parsed("+0+0");
        final WindowGeometry width = parsed("640");
        final WindowGeometry height = parsed("x480");
        final WindowGeometry xOnly = parsed("-10");

        expectTrue(size.isWidthGiven() && size.isHeightGiven());
        expectFalse(size.isPositionGiven());
        expectEq("800x600", size.toString());
        expectFalse(place.isWidthGiven());
        expectTrue(place.isXGiven() && place.isYGiven());
        expectTrue(width.isWidthGiven());
        expectFalse(width.isHeightGiven());
        expectFalse(height.isWidthGiven());
        expectEq(480, height.getHeight());
        expectTrue(xOnly.isXGiven());
        expectFalse(xOnly.isYGiven());
        expectTrue(xOnly.isXNegative());
    }

    @Test
    void negativeOffsetsCountFromTheOtherEdge()
    {
        // Arrange
        final WindowGeometry geometry = parsed("200x100-0-20");

        // Act and assert: a 1000x800 screen
        expectTrue(geometry.isXNegative());
        expectTrue(geometry.isYNegative());
        expectEq(800, geometry.resolveX(1000, 200, 7));
        expectEq(680, geometry.resolveY(800, 100, 7));
        expectEq("200x100-0-20", geometry.toString());
    }

    @Test
    void defaultsForTheMissingParts()
    {
        // Arrange
        final WindowGeometry geometry = parsed("x480");

        // Assert
        expectEq(640, geometry.resolveWidth(640));
        expectEq(480, geometry.resolveHeight(600));
        expectEq(12, geometry.resolveX(1000, 640, 12));
    }

    @Test
    void malformedTextsAreRejected()
    {
        WindowGeometry[] geometry = {new WindowGeometry(1, 2)};
        final String[] wrong = {"", "=", "abc", "400x", "400y300", "400x300+", "400x300+10+", "+10+20+30",
            "400x300 ", "x", "-"};
        for ( String text : wrong ) {
            expectFalse(WindowGeometry.parse(text, geometry), text);
        }
        // The geometry is left as it was
        expectEq("1x2", geometry[0].toString());
    }

    @Test
    void equalGeometriesCompareEqual()
    {
        expectEq(parsed("400x300-0+5"), parsed("=400X300-0+5"));
        expectFalse(parsed("400x300+0+5").equals(parsed("400x300-0+5")));
    }
}
