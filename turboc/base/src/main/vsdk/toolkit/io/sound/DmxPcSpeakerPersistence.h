#ifndef __VSDK_DMX_PC_SPEAKER_PERSIST__
#define __VSDK_DMX_PC_SPEAKER_PERSIST__

#include "java/lang/String.h"

class PersistenceElement;
class PcSpeakerSound;

/**
Reads the sounds of the PC speaker of the DMX sound library of the Doom engine (the DP* lumps of Doom and Strife,
the PC speaker lumps of Heretic and Hexen): the format (0, 16 bits), the number of tones (16 bits) and a tone in
each byte
*/
class DmxPcSpeakerPersistence
{
  public:
    enum { PC_SPEAKER = 0 };
    enum { HEADER_SIZE = 4 };

    /**
    The sound of a lump, owned by the caller, or null when DMX does not play it: another format, or more tones than
    the lump has. Throws java::IOException when the lump can not be read.

    C++ port note: without exceptions (Turbo C++ 3.0), NULL with the message
    of the IOException of the cpp port in `outProblemRef` when the lump can not
    be read; NULL with `outProblemRef` unchanged when DMX does not play it, as
    the cpp port
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static PcSpeakerSound *importSound(PersistenceElement &in, long length, String *outProblemRef);
};

#endif
