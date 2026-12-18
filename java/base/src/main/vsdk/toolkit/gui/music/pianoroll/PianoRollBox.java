package vsdk.toolkit.gui.music.pianoroll;

/**
Where a part of a `PianoRoll` is: a rectangle in pixels, from its upper left
corner
*/
public final class PianoRollBox
{
    private final double x;
    private final double y;
    private final double width;
    private final double height;

    public PianoRollBox(double inX, double inY, double inWidth, double inHeight)
    {
        x = inX;
        y = inY;
        width = inWidth;
        height = inHeight;
    }

    public double getX()
    {
        return x;
    }

    public double getY()
    {
        return y;
    }

    public double getWidth()
    {
        return width;
    }

    public double getHeight()
    {
        return height;
    }

    public double getRight()
    {
        return x + width;
    }

    public double getBottom()
    {
        return y + height;
    }

    public boolean contains(double inX, double inY)
    {
        return inX >= x && inX < x + width && inY >= y && inY < y + height;
    }

    /**
    The part of this rectangle inside another one; without width or height when
    there is none
    */
    public PianoRollBox clipTo(PianoRollBox other)
    {
        final double left = Math.max(x, other.x);
        final double top = Math.max(y, other.y);
        return new PianoRollBox(left, top, Math.max(0.0, Math.min(getRight(), other.getRight()) - left),
            Math.max(0.0, Math.min(getBottom(), other.getBottom()) - top));
    }
}
