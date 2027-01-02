/// <reference lib="webworker" />
import { RadiosityMesh } from "./RadiosityMesh";
import type { RadiosityMessage } from "./RadiosityView";

// A solution has many MB of text: here it does not stop the page

addEventListener("message", (event: MessageEvent<Uint8Array>) => {
    void (async (): Promise<void> => {
        let message: RadiosityMessage;
        try {
            message = { arrays: await RadiosityMesh.read(event.data), failure: null };
        } catch (error) {
            message = { arrays: null, failure: error instanceof Error ? error.message : String(error) };
        }
        const { arrays } = message;
        const transfer = arrays === null ? [] : [arrays.positions.buffer, arrays.colors.buffer, arrays.indexes.buffer];
        postMessage(message, { transfer });
    })();
});
