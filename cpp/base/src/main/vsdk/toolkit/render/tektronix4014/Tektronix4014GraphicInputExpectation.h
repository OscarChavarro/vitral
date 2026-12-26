#ifndef __TEKTRONIX_4014_GRAPHIC_INPUT_EXPECTATION__
#define __TEKTRONIX_4014_GRAPHIC_INPUT_EXPECTATION__

/**
What a `Tektronix4014GraphicInputDecoder` waits for.
*/
enum class Tektronix4014GraphicInputExpectation {
    /// No request is pending: every byte is ignored
    NOTHING,
    /// After ESC SUB: the code of a key or button and the position
    GRAPHIC_INPUT,
    /// After ESC ENQ with the graphic input mode active: only the position
    CROSSHAIR_POSITION,
    /// After ESC ENQ out of that mode: a status byte and the position of the beam
    STATUS_AND_POSITION
};

#endif
