// Puts the processor of the audio worklet and all it imports in one script, as the text of dist/.../MidiWorkletCode.js
import { writeFileSync } from "node:fs";
import { fileURLToPath, URL } from "node:url";
import { build } from "esbuild";

const folder = fileURLToPath(new URL("../dist/vsdk/toolkit/media/music/", import.meta.url));
const result = await build({
    entryPoints: [folder + "MidiWorkletProcessor.js"],
    bundle: true,
    format: "iife",
    minify: true,
    target: "es2022",
    write: false,
    // The thread of the sound has no clock of the page: its own one goes with the samples
    banner: { js: "globalThis.performance ??= { now: () => currentTime * 1000 };" },
});
const code = result.outputFiles[0].text;
writeFileSync(folder + "MidiWorkletCode.js", `export const MIDI_WORKLET_CODE = ${JSON.stringify(code)};\n`);
