import { OplSynthesizer } from "@vitral/base/vsdk/toolkit/media/music/synthesis/OplSynthesizer";
import { MidiWorkerPlayer } from "./MidiWorkerPlayer.js";
import { MidiWorkletBanks, type MidiWorkletOrder } from "./MidiWorkletMessages.js";
import type { OplWorkerMusic } from "./OplWorkerEngine.js";

/*
Plays a MIDI sequence with the `OplSynthesizer` in a worker, a thread of its own that only makes samples, and sends them
to the thread of the sound. `OplWorkerEngine` is its side in the page, which ends it.

This file is not imported by the page: `scripts/bundleWorklet.mjs` puts it, with all it needs, in `OplWorkerCode`.

The first message is the music, and the next ones the orders.
*/
self.onmessage = (first: MessageEvent) => {
    const music = first.data as OplWorkerMusic;
    const player = new MidiWorkerPlayer(
        music.sequence,
        new OplSynthesizer(MidiWorkletBanks.ofMessage(music.bank)),
        music,
    );
    self.onmessage = (event: MessageEvent) => player.take(event.data as MidiWorkletOrder);
};
