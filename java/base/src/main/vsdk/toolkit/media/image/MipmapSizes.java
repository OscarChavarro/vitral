package vsdk.toolkit.media.image;

/**
The sizes that a picture for a graphics card can have, and the ones of its smaller versions.
*/
public final class MipmapSizes
{
    private MipmapSizes()
    {
    }

    public static boolean isPowerOfTwo(int number)
    {
        return number > 0 && (number & (number - 1)) == 0;
    }

    /// @param level 0 for the whole picture
    /// @return a side of one of the smaller versions, at least 1
    public static int computeSide(int side, int level)
    {
        final int result = side >> level;
        return result < 1 ? 1 : result;
    }

    /// @return how many versions there are, from the whole picture to the one of only a pixel
    public static int computeLevelCount(int width, int height)
    {
        int count = 1;
        for ( int side = width > height ? width : height; side > 1; side /= 2 ) {
            count++;
        }
        return count;
    }
}
