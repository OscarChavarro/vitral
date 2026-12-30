#ifndef __SOUND_FOLDER__
#define __SOUND_FOLDER__

#include "java/lang/String.h"
#include "AudioDecoderTable.h"

class PcmSound;

/**
The folder of this computer whose sounds the agent can read. A client names its
files from that folder and can not leave it.
*/
class SoundFolder
{
  private:
    java::String root;
    AudioDecoderTable decoders;

    static bool isInside(const java::String &name);

  public:
    explicit SoundFolder(const java::String &inRoot);

    /**
    Some seconds of a file (WAV, or what the decoders of the agent take).
    Throws java::IOException when it can not be read or it is outside the
    folder.
    @param duration 0 for the rest of the file
    */
    /// OWN (return): new object; the caller deletes it.
    PcmSound *read(const java::String &name, double start, double duration) const;
};

#endif
