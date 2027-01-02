import { describe, expect, it } from "vitest";
import { VITRAL_REPOSITORY_ROOT } from "../../../ReaderTestPaths.js";
import { WrlFileResourceProvider } from "../../../../../../main/vsdk/toolkit/io/geometry/vrml/WrlFileResourceProvider.js";

const ETC = VITRAL_REPOSITORY_ROOT + "/etc";

describe("WrlFileResourceProviderTest", () => {
    it("OnlyFileUrlsHaveAPath", () => {
        const cases: [string, string][] = [
            ["file:///home/scene.wrl", "/home/scene.wrl"],
            ["file:scene.wrl", "scene.wrl"],
            ["parts/scene.wrl", "parts/scene.wrl"],
            ["C:/scene.wrl", "C:/scene.wrl"],
            ["a b:c.wrl", "a b:c.wrl"],
            ["http://host/scene.wrl", ""],
            ["urn:inet:scene", ""],
            ["x-3d+v1.0:scene", ""],
        ];
        for (const [url, path] of cases) {
            expect(WrlFileResourceProvider.pathOf(url), url).toBe(path);
        }
    });

    it("OpensPlainAndCompressedFiles", () => {
        const provider = new WrlFileResourceProvider();
        for (const name of ["earth.wrl", "earth.wrl.gz"]) {
            const source = provider.open("file://" + ETC + "/geometry/vrml/" + name);
            expect(source, name).not.toBeNull();
            const first = new Uint8Array(15);
            source!.readBytes(first, 0, first.length);
            source!.close();
            expect(new TextDecoder().decode(first), name).toBe("#VRML V2.0 utf8");
        }
    });

    it("GivesNothingForMissingFilesAndOtherSchemes", () => {
        const provider = new WrlFileResourceProvider();
        expect(provider.open("http://localhost/scene.wrl")).toBeNull();
        expect(provider.open("/nonexistent/scene.wrl")).toBeNull();
        expect(provider.readImage("http://localhost/image.png")).toBeNull();
        expect(provider.readImage("/nonexistent/image.png")).toBeNull();
    });
});
