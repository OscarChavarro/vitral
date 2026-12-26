#ifndef __TEKTRONIX_4014_CHARACTER_SIZE__
#define __TEKTRONIX_4014_CHARACTER_SIZE__

/**
The character sizes of the alpha mode of a Tektronix 4014 terminal.
*/
enum class Tektronix4014CharacterSize {
    LARGE,
    MEDIUM,
    SMALL,
    TINY
};

class Tektronix4014CharacterSizeUtil {
public:
    static constexpr int FIRST_CODE = '8';
    static constexpr int NUMBER_OF_SIZES = 4;

    /// @return the byte that follows ESC to select a size
    static int getCode(Tektronix4014CharacterSize size)
    {
        return FIRST_CODE + static_cast<int>(size);
    }

    /// @return the advance of one character, in 12 bit units
    static int getWidth(Tektronix4014CharacterSize size)
    {
        switch ( size ) {
          case Tektronix4014CharacterSize::MEDIUM: return 51;
          case Tektronix4014CharacterSize::SMALL: return 34;
          case Tektronix4014CharacterSize::TINY: return 31;
          case Tektronix4014CharacterSize::LARGE: default: return 56;
        }
    }

    /// @return the distance between two lines of text, in 12 bit units
    static int getHeight(Tektronix4014CharacterSize size)
    {
        switch ( size ) {
          case Tektronix4014CharacterSize::MEDIUM: return 82;
          case Tektronix4014CharacterSize::SMALL: return 53;
          case Tektronix4014CharacterSize::TINY: return 48;
          case Tektronix4014CharacterSize::LARGE: default: return 88;
        }
    }

private:
    Tektronix4014CharacterSizeUtil() {}
};

#endif
