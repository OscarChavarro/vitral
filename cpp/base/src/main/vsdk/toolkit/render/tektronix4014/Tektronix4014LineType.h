#ifndef __TEKTRONIX_4014_LINE_TYPE__
#define __TEKTRONIX_4014_LINE_TYPE__

/**
The line types that a Tektronix 4014 terminal draws by itself.
*/
enum class Tektronix4014LineType {
    SOLID,
    DOTTED,
    DASH_DOT,
    SHORT_DASH,
    LONG_DASH
};

class Tektronix4014LineTypeUtil {
public:
    static constexpr int FIRST_CODE = '`';
    static constexpr int NUMBER_OF_TYPES = 5;

    /// @return the byte that follows ESC to select a line type
    static int getCode(Tektronix4014LineType type)
    {
        return FIRST_CODE + static_cast<int>(type);
    }

private:
    Tektronix4014LineTypeUtil() {}
};

#endif
