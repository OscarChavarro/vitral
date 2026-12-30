/* global Buffer, URLSearchParams, fetch */
import assert from "node:assert/strict";
import { mkdirSync, mkdtempSync, rmSync, symlinkSync, writeFileSync } from "node:fs";
import { request } from "node:http";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { after, before, test } from "node:test";
import { SoundFolderServer } from "./SoundFolderServer.mjs";

let base;
let server;
let port;

function ask(resource, path) {
    return fetch(`http://127.0.0.1:${port}/sounds/${resource}?` + new URLSearchParams({ path }));
}

before(async () => {
    base = mkdtempSync(join(tmpdir(), "vitralSounds"));
    const root = join(base, "sounds");
    for (const folder of ["effects/deep", "pictures", ".hidden"]) {
        mkdirSync(join(root, folder), { recursive: true });
    }
    writeFileSync(join(root, "effects/deep/shot 10.WAV"), "RIFF");
    writeFileSync(join(root, "effects/deep/shot 2.wav"), "RIFF2");
    writeFileSync(join(root, "effects/notes.txt"), "text");
    writeFileSync(join(root, "pictures/one.png"), "png");
    writeFileSync(join(root, ".hidden/secret.wav"), "secret");
    writeFileSync(Buffer.concat([Buffer.from(root + "/ca"), Buffer.from([0xf1]), Buffer.from("on.mp3")]), "ID3");
    writeFileSync(join(base, "outside.wav"), "outside");
    symlinkSync(join(base, "outside.wav"), join(root, "link.wav"));
    symlinkSync(join(root, "effects/deep"), join(root, "same"));
    symlinkSync(join(root, "missing"), join(root, "broken"));
    server = new SoundFolderServer(root);
    port = await server.start(0);
});

after(() => {
    server.stop();
    rmSync(base, { recursive: true });
});

test("given_aFolder_when_listed_then_hasOnlyTheFoldersWithSoundsAndTheSounds", async () => {
    const entries = await (await ask("folder", "")).json();
    assert.deepEqual(
        entries.map((entry) => [entry.name, entry.isFolder]),
        [
            ["effects", true],
            ["same", true],
            ["cañon.mp3", false],
        ],
    );
});

test("given_soundsWithNumbers_when_listed_then_areInTheOrderOfTheNumbers", async () => {
    const entries = await (await ask("folder", "effects/deep")).json();
    assert.deepEqual(
        entries.map((entry) => [entry.name, entry.path, entry.size]),
        [
            ["shot 2.wav", "effects/deep/shot 2.wav", 5],
            ["shot 10.WAV", "effects/deep/shot 10.WAV", 4],
        ],
    );
});

test("given_aNameThatIsNotUtf8_when_itsSoundIsAsked_then_hasItsBytes", async () => {
    const entries = await (await ask("folder", "")).json();
    const response = await ask("file", entries.at(-1).path);
    assert.equal(response.headers.get("content-type"), "audio/mpeg");
    assert.equal(await response.text(), "ID3");
});

test("given_pathsOutOfTheFolder_when_asked_then_areRefused", async () => {
    const paths = [
        "../outside.wav",
        "effects/../../outside.wav",
        "link.wav",
        ".hidden/secret.wav",
        join(base, "outside.wav"),
    ];
    for (const path of [...paths, "effects/notes.txt", "effects/deep/shot 2.wav\0", "none.wav", "effects"]) {
        assert.equal((await ask("file", path)).status, 404, path);
    }
    assert.equal((await ask("folder", "..")).status, 404);
    assert.equal((await ask("folder", ".hidden")).status, 404);
});

test("given_otherHostNameOrMethod_when_asked_then_isRefused", async () => {
    const statusOf = (options) =>
        new Promise((resolve, reject) => {
            request({ host: "127.0.0.1", port, path: "/sounds/folder", ...options }, (response) => {
                response.resume();
                resolve(response.statusCode);
            })
                .on("error", reject)
                .end();
        });
    assert.equal(await statusOf({ headers: { Host: "example.com" } }), 403);
    assert.equal(await statusOf({ method: "DELETE" }), 405);
});
