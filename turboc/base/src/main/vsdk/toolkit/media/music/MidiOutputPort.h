#ifndef __VSDK_MIDI_OUTPUT_PORT__
#define __VSDK_MIDI_OUTPUT_PORT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
A port of the platform to a synthesizer out of the program: another program, the
one of the operating system, a keyboard or a module connected by a cable. Each
adapter gives its own: Web MIDI in the browsers, `javax.sound.midi` in Java, the
sequencer of ALSA in Linux...

C++ port of Java's `vsdk.toolkit.media.music.MidiOutputPort`.
*/
class MidiOutputPort
{
  public:
    virtual ~MidiOutputPort()
    {
    }

    /**
    The name that the platform gives to the port, for the user
    */
    virtual String getName() const = 0;

    /**
    Whether it is still connected
    */
    virtual BOOLEAN isConnected() const = 0;

    /**
    The clock of the port, in seconds from any moment
    */
    virtual double getTime() const = 0;

    /**
    Sends a message at a time of the clock, or at once when the time passed
    @param messageRef its status and its numbers, a byte each
    @param length the bytes of the message
    */
    /// BORROW: `messageRef`: valid during the call; never deleted here.
    virtual void send(const unsigned char *messageRef, long length, double time) = 0;
};

#endif
