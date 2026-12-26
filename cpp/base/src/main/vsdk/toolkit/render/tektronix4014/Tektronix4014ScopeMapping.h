#ifndef __TEKTRONIX_4014_SCOPE_MAPPING__
#define __TEKTRONIX_4014_SCOPE_MAPPING__

/**
Places the scope square (x and y from -1 to 1, y up) on the page of a
Tektronix 4014. The square takes the full height of the page and is centered
in x, so both axes have the same scale and a margin remains at each side.
Addresses are always given in the 12 bit units of the terminal.
*/
class Tektronix4014ScopeMapping {
public:
    /// Visible page, in 12 bit addresses
    static constexpr int PAGE_WIDTH = 4096;
    static constexpr int PAGE_HEIGHT = 3120;
    /// Addresses on each side of the scope square
    static constexpr int SQUARE_SIZE = 3120;
    /// First column of the scope square
    static constexpr int SQUARE_LEFT = 488;

    /// @return column of a scope position; out of the square, its nearest side
    static int toAddressX(double x);
    /// @return row of a scope position; out of the square, its nearest side
    static int toAddressY(double y);
    /// @return scope position of a column: beyond -1 or 1 in the side margins
    static double toScopeX(int addressX);
    /// @return scope position of a row
    static double toScopeY(int addressY);
    /// @return true if an address is over the scope square, and not in a margin
    static bool isInsideSquare(int addressX, int addressY);

    /**
    Clips a segment against a rectangle (Liang-Barsky). The ends that are
    inside do not change.
    @param segmentRef x0, y0, x1, y1; replaced by the part inside. Undefined
    contents if the method returns false
    @return false if no part of the segment is inside, or if a coordinate is
    not a finite number
    */
    /// BORROW: `segmentRef`: valid during the call; never deleted here.
    static bool clipSegment(double segmentRef[4], double minimumX, double minimumY,
                            double maximumX, double maximumY);
    /// `clipSegment` against the scope square, in scope coordinates.
    /// BORROW: `segmentRef`: valid during the call; never deleted here.
    static bool clipToSquare(double segmentRef[4]);
    /// `clipSegment` against the page, in 12 bit addresses.
    /// BORROW: `segmentRef`: valid during the call; never deleted here.
    static bool clipToPage(double segmentRef[4]);

private:
    Tektronix4014ScopeMapping();
    static int toSquareOffset(double value);
};

#endif
