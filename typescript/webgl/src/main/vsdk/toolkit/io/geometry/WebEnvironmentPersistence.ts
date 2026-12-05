import {
    IOException,
    FilePersistenceElement,
    ReaderObj,
    SimpleScene,
    StringReader,
    StringTokenizer,
    type ObjResourceProvider,
    type Reader,
    type ReaderPlyWorkerFactory,
} from "@vitral/base";
import { WebReaderPly } from "./WebReaderPly.js";

/**
The URL-bound half of `vsdk.toolkit.io.geometry.EnvironmentPersistence`, the
counterpart of the `java.io.File` importer in `@vitral/fs`.

A browser has no local file system, so the resource a browser program names is
a URL fetched over HTTP. This class is to `@vitral/webgl` what
`EnvironmentPersistence` is to Node: the same extension dispatch, over the same
reader. `ReaderObj` itself is not duplicated — it lives in `@vitral/base` under
its Java package and takes an {@link ObjResourceProvider} for its two file
operations, and what this class supplies is the browser one.

The provider must answer synchronously, because the Java parser it serves is
synchronous from beginning to end. A `fetch` is not, so the whole resource
graph is pulled in first: the `.obj` text, then the text of every `.mtl` its
`mtllib` lines name. That pre-pass is the only thing this port adds to the Java
control flow; the parse that follows sees exactly what Java's `FileReader`
would have handed it.

The PLY branch fetches the binary resource and waits for mesh assembly on the
browser workers. Unknown extensions leave the scene untouched.
*/
export class WebEnvironmentPersistence extends FilePersistenceElement {
    public static async importEnvironment(
        sceneUrl: string,
        inoutScene: SimpleScene,
        createPlyWorker?: ReaderPlyWorkerFactory,
    ): Promise<void> {
        const type = WebEnvironmentPersistence.extractExtensionFromUrl(sceneUrl).toLowerCase();

        if (type === "obj") {
            const provider = await WebFetchedObjResourceProvider.forObjUrl(sceneUrl);
            ReaderObj.importEnvironment(sceneUrl, inoutScene, provider);
        } else if (type === "ply") {
            if (createPlyWorker === undefined) {
                throw new IOException("PLY import requires a browser mesh worker factory");
            }
            const response = await fetch(sceneUrl);
            if (!response.ok) {
                throw new IOException(
                    'Could not read "' + sceneUrl + '" (HTTP ' + response.status + " " + response.statusText + ")",
                );
            }
            await WebReaderPly.importEnvironment(
                new Uint8Array(await response.arrayBuffer()),
                inoutScene,
                createPlyWorker,
            );
        }
    }

    /**
    The same dispatch over a resource whose contents are already at hand
    (i.e. a file of the user's computer, given by the browser's file
    chooser). Resources that a scene names beside it (the material libraries
    of an `.obj`) are fetched relative to `resourceName`; for a local file
    there is no folder to fetch them from, and they are left out, as Java does
    when they are missing.

    @param resourceName name (or URL) of the resource, whose extension tells
    its format
    @param contents bytes of the resource
    @param inoutScene scene that receives what the resource holds
    */
    public static async importEnvironmentFromBytes(
        resourceName: string,
        contents: Uint8Array,
        inoutScene: SimpleScene,
        createPlyWorker?: ReaderPlyWorkerFactory,
    ): Promise<void> {
        const type = WebEnvironmentPersistence.extractExtensionFromUrl(resourceName).toLowerCase();

        if (type === "obj") {
            const objText = new TextDecoder().decode(contents);
            const provider = await WebFetchedObjResourceProvider.forObjText(resourceName, objText);
            ReaderObj.importEnvironment(resourceName, inoutScene, provider);
        } else if (type === "ply") {
            if (createPlyWorker === undefined) {
                throw new IOException("PLY import requires a browser mesh worker factory");
            }
            await WebReaderPly.importEnvironment(contents, inoutScene, createPlyWorker);
        }
    }

    /**
    Fetches an `.obj` resource and the material libraries it names, so that a
    synchronous caller (such as `WebReaderMitScene`) can later parse it with
    `ReaderObj.importEnvironment(objUrl, scene, provider)`.

    @param objUrl URL of the `.obj` resource
    @return the provider that replays the fetched texts; throws when the
    `.obj` resource can not be fetched
    */
    public static async fetchObjResources(objUrl: string): Promise<ObjResourceProvider> {
        return WebFetchedObjResourceProvider.forObjUrl(objUrl);
    }

    /**
    The counterpart of Java's `extractExtensionFromFile`, which asks a `File`
    for its name. A URL can carry a query string and a fragment, and neither is
    part of the resource name, so both are dropped before the last dot is
    looked for.
    */
    public static extractExtensionFromUrl(resourceUrl: string): string {
        const withoutFragment = resourceUrl.split("#")[0] ?? "";
        const withoutQuery = withoutFragment.split("?")[0] ?? "";
        const name = withoutQuery.substring(withoutQuery.lastIndexOf("/") + 1);
        const dot = name.lastIndexOf(".");
        if (dot < 0) {
            return "";
        }
        return name.substring(dot + 1);
    }
}

/**
The browser half of {@link ObjResourceProvider}: it replays text that has
already been fetched.
*/
class WebFetchedObjResourceProvider implements ObjResourceProvider {
    private constructor(private readonly texts: ReadonlyMap<string, string>) {}

    /**
    Fetches the `.obj` resource and, before any parsing begins, every `.mtl`
    resource its `mtllib` lines name, so that the synchronous parser can be
    served from memory. A material library that cannot be fetched is left out
    of the map, and `openReader` then throws where Java's `FileReader`
    constructor would have thrown `FileNotFoundException` — which `ReaderObj`
    already catches around its material read.
    */
    public static async forObjUrl(objUrl: string): Promise<WebFetchedObjResourceProvider> {
        return WebFetchedObjResourceProvider.forObjText(objUrl, await WebFetchedObjResourceProvider.fetchText(objUrl));
    }

    /**
    The same, over the text of an `.obj` already at hand: only its material
    libraries are fetched.
    */
    public static async forObjText(objUrl: string, objText: string): Promise<WebFetchedObjResourceProvider> {
        const texts = new Map<string, string>();
        texts.set(objUrl, objText);

        for (const lineOfText of objText.split("\n")) {
            if (!lineOfText.startsWith("mtllib ")) {
                continue;
            }
            const st = new StringTokenizer(lineOfText, " ");
            st.nextToken(); // "mtllib" token
            if (!st.hasMoreTokens()) {
                continue;
            }
            const materialUrl = WebFetchedObjResourceProvider.resolve(objUrl, st.nextToken().toString().trim());
            if (texts.has(materialUrl)) {
                continue;
            }
            try {
                texts.set(materialUrl, await WebFetchedObjResourceProvider.fetchText(materialUrl));
            } catch {
                // Left absent on purpose: see the note above.
            }
        }

        return new WebFetchedObjResourceProvider(texts);
    }

    public openReader(resourceName: string): Reader {
        const text = this.texts.get(resourceName);
        if (text === undefined) {
            throw new IOException('Resource not fetched: "' + resourceName + '"');
        }
        return new StringReader(text);
    }

    public resolveSibling(resourceName: string, siblingName: string): string {
        return WebFetchedObjResourceProvider.resolve(resourceName, siblingName);
    }

    private static resolve(baseUrl: string, siblingName: string): string {
        return new URL(siblingName, new URL(baseUrl, globalThis.location.href)).href;
    }

    private static async fetchText(resourceUrl: string): Promise<string> {
        const response = await fetch(resourceUrl);
        if (!response.ok) {
            throw new IOException(
                'Could not read "' + resourceUrl + '" (HTTP ' + response.status + " " + response.statusText + ")",
            );
        }
        return response.text();
    }
}
