package vsdk.toolkit.io.image.exr;

/**
Makes the numbers of a block of an OpenEXR picture with the compression PIZ from its averages and differences (Haar),
from the largest squares to the smallest ones.
*/
final class _ExrWaveletDecoder
{
    /// With less than this, the sums do not go out of 16 bits
    private static final int SMALL_LIMIT = 1 << 14;
    private static final int HALF_RANGE = 0x8000;
    private static final int MASK = 0xffff;

    /// BORROW: values of the block; valid while this object lives.
    private final char[] valuesRef;
    /// Of the first of the values
    private final int start;
    private final int width;
    private final int height;
    private final boolean small;

    /// BORROW: `valuesRef`: kept.
    private _ExrWaveletDecoder(char[] valuesRef, int start, int width, int height, boolean small)
    {
        this.valuesRef = valuesRef;
        this.start = start;
        this.width = width;
        this.height = height;
        this.small = small;
    }

    /// From an average and a difference to the two numbers, in their places among the values
    private void decodePair(int firstPlace, int secondPlace)
    {
        if ( small ) {
            final int average = (short)valuesRef[firstPlace];
            final int difference = (short)valuesRef[secondPlace];
            final int first = average + (difference & 1) + (difference >> 1);
            valuesRef[firstPlace] = (char)first;
            valuesRef[secondPlace] = (char)(first - difference);
            return;
        }
        final int average = valuesRef[firstPlace];
        final int difference = valuesRef[secondPlace];
        final int second = (average - (difference >> 1)) & MASK;
        valuesRef[firstPlace] = (char)((difference + second - HALF_RANGE) & MASK);
        valuesRef[secondPlace] = (char)second;
    }

    private void decodeSquares(int side)
    {
        final int step = 2 * side;
        int y = 0;
        for ( ; y + step <= height; y += step ) {
            final int row = start + y * width;
            final int nextRow = row + side * width;
            int x = 0;
            for ( ; x + step <= width; x += step ) {
                decodePair(row + x, nextRow + x);
                decodePair(row + x + side, nextRow + x + side);
                decodePair(row + x, row + x + side);
                decodePair(nextRow + x, nextRow + x + side);
            }
            if ( (width & side) != 0 ) {
                decodePair(row + x, nextRow + x);
            }
        }
        if ( (height & side) != 0 ) {
            final int row = start + y * width;
            for ( int x = 0; x + step <= width; x += step ) {
                decodePair(row + x, row + x + side);
            }
        }
    }

    /**
    @param valuesRef rows of `width` numbers, which change
    @param start place of the first of them
    @param largest of all of them
    */
    /// BORROW: `valuesRef`: valid during the call.
    static void decode(char[] valuesRef, int start, int width, int height, int largest)
    {
        final _ExrWaveletDecoder decoder =
            new _ExrWaveletDecoder(valuesRef, start, width, height, largest < SMALL_LIMIT);
        final int smallest = width < height ? width : height;
        int side = 1;
        while ( 2 * side <= smallest ) {
            side *= 2;
        }
        for ( side /= 2; side >= 1; side /= 2 ) {
            decoder.decodeSquares(side);
        }
    }
}
