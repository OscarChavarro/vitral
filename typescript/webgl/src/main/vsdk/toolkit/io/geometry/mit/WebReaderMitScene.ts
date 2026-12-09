import {
    ByteArrayInputStream,
    IOException,
    ReaderAltimetry,
    ReaderMitScene,
    ReaderObj,
    RGBAImageUncompressed,
    RGBImageUncompressed,
    VSDKFatalException,
    type HeightFieldSolid,
    type MitSceneResourceProvider,
    type ObjResourceProvider,
    type SimpleScene,
} from "@vitral/base";
import { WebImagePersistence } from "../../image/WebImagePersistence.js";
import { WebEnvironmentPersistence } from "../WebEnvironmentPersistence.js";

/** Upper bound of parse passes, far above what any resource chain needs. */
const MAX_PASSES = 64;

/**
The URL-bound edition of `vsdk.toolkit.io.geometry.ReaderMitScene`, the
counterpart of the local file one in `@vitral/fs`.

The parser in `@vitral/base` is synchronous, as in Java, and reaches the
resources a scene names (textures, bump maps, OBJ files, height fields and
cubemap faces) through a {@link MitSceneResourceProvider}. A browser reaches a
URL with `fetch`, which is asynchronous, and which resources a scene needs is
only known by parsing it. So the scene is parsed in passes: a pass asks the
provider for resources, the provider answers from what is already fetched and
records what is not, and when a pass recorded something, those resources are
fetched and the scene is parsed again. The pass that records nothing new sees
every resource as Java's file system would, and its result (or its failure)
is the result of the import. Each pass starts by clearing the scene, as the
reader does.

Resource names are URLs, relative ones to the page. A resource that can not
be fetched is treated as a file that can not be opened. Of the geometry files
an `obj` line names, only `.obj` files are read (see
`WebEnvironmentPersistence`); others leave no bodies.
*/
export class WebReaderMitScene {
    private constructor() {}

    /**
    Reads the scene at a URL; relative resources are resolved from its folder.
    @param sceneUrl URL of the `.ray` scene
    @param outScene scene that receives the contents
    */
    public static async importEnvironment(sceneUrl: string, outScene: SimpleScene): Promise<void> {
        const resources = new _FetchedMitSceneResources();
        // Fetched first, so that the first pass does not report it as missing
        await resources.prefetchBytes(sceneUrl);
        await WebReaderMitScene.importInPasses(resources, (reader) => reader.importEnvironment(sceneUrl, outScene));
    }

    /**
    Reads a scene whose contents are already at hand (a file of the user's
    computer, given by the browser's file chooser). As Java's stream overload,
    relative resources are resolved from the working folder: the page.
    @param contents bytes of the `.ray` scene
    @param outScene scene that receives the contents
    */
    public static async importEnvironmentFromBytes(contents: Uint8Array, outScene: SimpleScene): Promise<void> {
        await WebReaderMitScene.importInPasses(new _FetchedMitSceneResources(), (reader) =>
            reader.importEnvironment(new ByteArrayInputStream(contents), outScene),
        );
    }

    private static async importInPasses(
        resources: _FetchedMitSceneResources,
        parse: (reader: ReaderMitScene) => void,
    ): Promise<void> {
        for (let pass = 0; pass < MAX_PASSES; pass++) {
            let failure: unknown = null;
            let failed = false;
            try {
                parse(new ReaderMitScene(resources));
            } catch (e) {
                failure = e;
                failed = true;
            }
            if (!resources.hasRequests()) {
                if (failed) throw failure;
                return;
            }
            await resources.fetchRequested();
        }
        throw new IOException("WebReaderMitScene: the scene names too many chained resources");
    }
}

type _ResourceKind = "bytes" | "rgb" | "rgba" | "obj";

/**
The browser half of {@link MitSceneResourceProvider}: it answers from fetched
resources and records the ones it does not hold yet.
*/
class _FetchedMitSceneResources implements MitSceneResourceProvider {
    private readonly bytes = new Map<string, Uint8Array | null>();
    private readonly rgbImages = new Map<string, RGBImageUncompressed | null>();
    private readonly rgbaImages = new Map<string, RGBAImageUncompressed | null>();
    private readonly objResources = new Map<string, ObjResourceProvider | null>();
    private readonly requested = new Map<string, _ResourceKind>();

    public hasRequests(): boolean {
        return this.requested.size > 0;
    }

    public async fetchRequested(): Promise<void> {
        const pending = [...this.requested.entries()];
        this.requested.clear();
        await Promise.all(pending.map(([key, kind]) => this.fetchOne(key.substring(kind.length + 1), kind)));
    }

    public async prefetchBytes(path: string): Promise<void> {
        await this.fetchOne(path, "bytes");
    }

    private request(kind: _ResourceKind, path: string): void {
        this.requested.set(kind + "|" + path, kind);
    }

    private async fetchOne(path: string, kind: _ResourceKind): Promise<void> {
        switch (kind) {
            case "bytes":
                this.bytes.set(path, await _FetchedMitSceneResources.fetchBytes(path));
                break;
            case "rgb":
                try {
                    const image = await WebImagePersistence.importRGB(path);
                    this.rgbImages.set(path, image instanceof RGBImageUncompressed ? image : null);
                } catch {
                    this.rgbImages.set(path, null);
                }
                break;
            case "rgba":
                try {
                    const image = await WebImagePersistence.importRGBA(path);
                    this.rgbaImages.set(path, image instanceof RGBAImageUncompressed ? image : null);
                } catch {
                    this.rgbaImages.set(path, null);
                }
                break;
            case "obj":
                try {
                    this.objResources.set(path, await WebEnvironmentPersistence.fetchObjResources(path));
                } catch {
                    this.objResources.set(path, null);
                }
                break;
        }
    }

    private static async fetchBytes(path: string): Promise<Uint8Array | null> {
        try {
            const response = await fetch(path);
            if (!response.ok) return null;
            return new Uint8Array(await response.arrayBuffer());
        } catch {
            return null;
        }
    }

    private fetchedBytes(path: string): Uint8Array | null {
        if (!this.bytes.has(path)) {
            this.request("bytes", path);
            return null;
        }
        return this.bytes.get(path)!;
    }

    public canOpen(path: string): boolean {
        return this.fetchedBytes(path) !== null;
    }

    public readAllBytes(path: string): Uint8Array {
        const contents = this.fetchedBytes(path);
        if (contents === null) throw new IOException('Could not read "' + path + '"');
        return contents;
    }

    /*
    An image is decoded only once its resource is known to exist: the fetch
    that tells is silent, while the decoder reports a missing resource, and a
    pass may name resources that the final pass does not use (the fallback
    of a relative name).
    */
    public importRGB(path: string): RGBImageUncompressed | null {
        if (this.fetchedBytes(path) === null) return null;
        if (!this.rgbImages.has(path)) {
            this.request("rgb", path);
            return null;
        }
        return this.rgbImages.get(path)!;
    }

    public importRGBA(path: string): RGBAImageUncompressed | null {
        if (this.fetchedBytes(path) === null) return null;
        if (!this.rgbaImages.has(path)) {
            this.request("rgba", path);
            return null;
        }
        return this.rgbaImages.get(path)!;
    }

    public importEnvironment(path: string, scene: SimpleScene): void {
        if (WebEnvironmentPersistence.extractExtensionFromUrl(path).toLowerCase() !== "obj") return;
        if (!this.objResources.has(path)) {
            this.request("obj", path);
            return;
        }
        const provider = this.objResources.get(path)!;
        if (provider !== null) ReaderObj.importEnvironment(path, scene, provider);
    }

    public importHeightField(path: string): HeightFieldSolid {
        const contents = this.fetchedBytes(path);
        if (contents === null) throw new VSDKFatalException("ReaderAltimetry: could not open file");
        return ReaderAltimetry.importHeightField(new ByteArrayInputStream(contents));
    }
}
