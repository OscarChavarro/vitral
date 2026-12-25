/**
Port of `vsdk.toolkit.media.music.MidiOutputPort`.

A port of the platform to a synthesizer out of the program: another program, the
one of the operating system, a keyboard or a module connected by a cable. Each
adapter gives its own: Web MIDI in the browsers, `javax.sound.midi` in Java, the
sequencer of ALSA in Linux...
*/
export interface MidiOutputPort {
    /**
    The name that the platform gives to the port, for the user
    */
    getName(): string;

    /**
    Whether it is still connected
    */
    isConnected(): boolean;

    /**
    The clock of the port, in seconds from any moment
    */
    getTime(): number;

    /**
    Sends a message at a time of the clock, or at once when the time passed
    @param messageRef its status and its numbers, a byte each
    */
    /// BORROW: `messageRef`: valid during the call
    send(messageRef: Uint8Array, time: number): void;
}
