/* global URL */
import { createReadStream } from "node:fs";
import { createServer } from "node:http";
import { SoundFolder } from "./SoundFolder.mjs";

/**
Gives a `SoundFolder` by HTTP, to be read only:

- `GET /sounds/folder?path=P`: the entries of a folder, as JSON.
- `GET /sounds/file?path=P`: the bytes of a sound.

It listens only in this computer, and the page reaches it through the development server of Angular
(`proxy.conf.mjs`). It answers only when it is called by the name of this computer, so that a page of other site can
not reach it with a name of its own.
*/
export class SoundFolderServer {
    static ADDRESS = "127.0.0.1";
    static HOST_NAMES = new Set(["127.0.0.1", "localhost"]);

    /** @param {string} root the folder of the sounds */
    constructor(root) {
        this.folder = new SoundFolder(root);
        this.server = createServer((request, response) => {
            this.#answer(request, response).catch((error) => {
                if (response.headersSent) {
                    response.destroy();
                } else {
                    SoundFolderServer.#send(response, 404, { message: String(error.message ?? error) });
                }
            });
        });
    }

    /**
    @param {number} port the port, or 0 for a free one
    @returns {Promise<number>} the port
    */
    start(port) {
        return new Promise((resolve, reject) => {
            this.server.once("error", reject);
            this.server.listen(port, SoundFolderServer.ADDRESS, () => resolve(this.server.address().port));
        });
    }

    stop() {
        this.server.close();
        this.server.closeAllConnections();
    }

    async #answer(request, response) {
        const hostName = (request.headers.host ?? "").replace(/:\d+$/, "");
        if (!SoundFolderServer.HOST_NAMES.has(hostName)) {
            SoundFolderServer.#send(response, 403, { message: "Unknown host" });
            return;
        }
        if (request.method !== "GET") {
            SoundFolderServer.#send(response, 405, { message: "Only GET" });
            return;
        }
        const url = new URL(request.url, "http://localhost");
        const path = url.searchParams.get("path") ?? "";
        if (url.pathname === "/sounds/folder") {
            SoundFolderServer.#send(response, 200, await this.folder.list(path));
        } else if (url.pathname === "/sounds/file") {
            const { file, size, mediaType } = await this.folder.find(path);
            const stream = createReadStream(file);
            stream.once("open", () => {
                response.writeHead(200, {
                    "Content-Type": mediaType,
                    "Content-Length": size,
                    "Cache-Control": "no-store",
                    "X-Content-Type-Options": "nosniff",
                });
                stream.pipe(response);
            });
            stream.once("error", (error) => {
                if (response.headersSent) {
                    response.destroy();
                } else {
                    SoundFolderServer.#send(response, 404, { message: error.message });
                }
            });
            response.once("close", () => stream.destroy());
        } else {
            SoundFolderServer.#send(response, 404, { message: "Unknown address" });
        }
    }

    static #send(response, status, value) {
        response.writeHead(status, {
            "Content-Type": "application/json; charset=utf-8",
            "Cache-Control": "no-store",
            "X-Content-Type-Options": "nosniff",
        });
        response.end(JSON.stringify(value));
    }
}
