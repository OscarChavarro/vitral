package vsdk.toolkit.environment.scene.doom;

/**
A rectangle of a wall seen from the front (DoomLineSideElevation): its place along the wall and in height, in map units,
and the texels of its image at its corners. The column goes from firstColumn to lastColumn with the length of the wall,
and the row from bottomRow to topRow with the height; they repeat with the size of the image, and those of a scrolling
part are one column further at each tic.
*/
public class DoomLineSideElevationPart
{
    private final String image;
    private final double start;
    private final double end;
    private final double bottom;
    private final double top;
    private final double firstColumn;
    private final double lastColumn;
    private final double bottomRow;
    private final double topRow;
    private final boolean scrolling;
    private final int sidePart;

    public DoomLineSideElevationPart(String inImage, double inStart, double inEnd, double inBottom, double inTop,
                                     double inFirstColumn, double inLastColumn, double inBottomRow, double inTopRow,
                                     boolean inScrolling, int inSidePart)
    {
        image = inImage;
        start = inStart;
        end = inEnd;
        bottom = inBottom;
        top = inTop;
        firstColumn = inFirstColumn;
        lastColumn = inLastColumn;
        bottomRow = inBottomRow;
        topRow = inTopRow;
        scrolling = inScrolling;
        sidePart = inSidePart;
    }

    /**
    The name of its wall texture, or empty when the side has none there
    */
    public String getImage()
    {
        return image;
    }

    /**
    The distances of its ends from the start of the side
    */
    public double getStart()
    {
        return start;
    }

    public double getEnd()
    {
        return end;
    }

    public double getBottom()
    {
        return bottom;
    }

    public double getTop()
    {
        return top;
    }

    public double getFirstColumn()
    {
        return firstColumn;
    }

    public double getLastColumn()
    {
        return lastColumn;
    }

    public double getBottomRow()
    {
        return bottomRow;
    }

    public double getTopRow()
    {
        return topRow;
    }

    public boolean isScrolling()
    {
        return scrolling;
    }

    /**
    The part of the side that it belongs to: DoomMapDynamicState.UPPER, MIDDLE or LOWER
    */
    public int getSidePart()
    {
        return sidePart;
    }
}
