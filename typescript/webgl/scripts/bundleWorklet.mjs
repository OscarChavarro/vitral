// Puts the processors of the audio worklet, and the workers of the OPL synthesizer and of FluidSynth, each one with all
// it imports, in one script, as the text of dist/.../MidiWorkletCode.js, OplWorkerCode.js and WaveTableWorkerCode.js
import { writeFileSync } from "node:fs";
import { fileURLToPath, URL } from "node:url";
import { build } from "esbuild";

const folder = fileURLToPath(new URL("../dist/vsdk/toolkit/media/music/", import.meta.url));

async function bundle(entry, target, constant, banner) {
    const result = await build({
        entryPoints: [folder + entry],
        bundle: true,
        format: "iife",
        minify: true,
        target: "es2022",
        write: false,
        banner: { js: banner },
    });
    const code = result.outputFiles[0].text;
    writeFileSync(folder + target, `export const ${constant} = ${JSON.stringify(code)};\n`);
}

// The thread of the sound has no clock of the page: its own one goes with the samples
const clock = "globalThis.performance ??= { now: () => currentTime * 1000 };";
await bundle("MidiWorkletProcessor.js", "MidiWorkletCode.js", "MIDI_WORKLET_CODE", clock);
await bundle("OplWorker.js", "OplWorkerCode.js", "OPL_WORKER_CODE", "");
await bundle("WaveTableWorker.js", "WaveTableWorkerCode.js", "WAVE_TABLE_WORKER_CODE", "");
