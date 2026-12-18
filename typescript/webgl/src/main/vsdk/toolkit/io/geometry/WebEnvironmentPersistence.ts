import {
    ArrayList,
    IOException,
    FilePersistenceElement,
    Logger,
    PersistenceWrl,
    ReaderObj,
    SimpleScene,
    StringReader,
    StringTokenizer,
    WrlDiagnostic,
    WrlResourceProvider,
    type Image,
    type ObjResourceProvider,
    type PersistenceElement,
    type Reader,
    type ReaderPlyWorkerFactory,
} from "@vitral/base";
import { WebImagePersistence } from "../image/WebImagePersistence.js";
import { WebReaderPly } from "./ply/WebReaderPly.js";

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
browser workers.

VRML 97 (`.wrl`, and `.wrz` or `.wrl.gz` compressed with gzip; a `.wrl`
compressed with gzip is read too) is read by `PersistenceWrl`, whose
`WrlResourceProvider` is synchronous as well. The files and images a document
names (`Inline`, `EXTERNPROTO`, `ImageTexture`, the `Background` panorama) are
fetched first, by passes of the import into a scratch scene: each pass records
what the provider was asked for and did not have, and those resources are
fetched, until a pass asks for nothing new. The URLs are thus resolved by the
package itself. gzip is inflated by the browser's `DecompressionStream`, and
the images are decoded by `WebImagePersistence`, the browser's decoders.

Unknown extensions leave the scene untouched, with a warning.
*/
export class WebEnvironmentPersistence extends FilePersistenceElement {
    /**
    Adds the contents of a scene resource to `inoutScene`, by its extension:
    obj, ply and VRML 97.
    @param messages when not null, receives the warnings of the reading,
    one per text (VRML: each with its line); when null, they go to the log
    @throws IOException when a VRML resource can not be read or has an
    error; the scene is then left as it was
    */
    public static async importEnvironment(
        sceneUrl: string,
        inoutScene: SimpleScene,
        createPlyWorker?: ReaderPlyWorkerFactory,
        messages: ArrayList<string> | null = null,
    ): Promise<void> {
        const type = WebEnvironmentPersistence.extractExtensionFromUrl(sceneUrl).toLowerCase();

        if (WebEnvironmentPersistence.isWrl(sceneUrl, type)) {
            const contents = await WebEnvironmentPersistence.fetchBytes(sceneUrl);
            await WebEnvironmentPersistence.importWrl(sceneUrl, contents, true, inoutScene, messages);
        } else if (type === "obj") {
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
        } else {
            WebEnvironmentPersistence.reportWarning(
                messages,
                WebEnvironmentPersistence.nameOf(sceneUrl) + ": unsupported scene extension",
            );
        }
    }

    /**
    The same dispatch over a resource whose contents are already at hand
    (i.e. a file of the user's computer, given by the browser's file
    chooser). Resources that a scene names beside it (the material libraries
    of an `.obj`) are fetched relative to `resourceName`; for a local file
    there is no folder to fetch them from, and they are left out, as Java does
    when they are missing (VRML: a warning each).

    @param resourceName name (or URL) of the resource, whose extension tells
    its format
    @param contents bytes of the resource
    @param inoutScene scene that receives what the resource holds
    @param messages as in `importEnvironment`
    */
    public static async importEnvironmentFromBytes(
        resourceName: string,
        contents: Uint8Array,
        inoutScene: SimpleScene,
        createPlyWorker?: ReaderPlyWorkerFactory,
        messages: ArrayList<string> | null = null,
    ): Promise<void> {
        const type = WebEnvironmentPersistence.extractExtensionFromUrl(resourceName).toLowerCase();

        if (WebEnvironmentPersistence.isWrl(resourceName, type)) {
            await WebEnvironmentPersistence.importWrl(resourceName, contents, false, inoutScene, messages);
        } else if (type === "obj") {
            const objText = new TextDecoder().decode(contents);
            const provider = await WebFetchedObjResourceProvider.forObjText(resourceName, objText);
            ReaderObj.importEnvironment(resourceName, inoutScene, provider);
        } else if (type === "ply") {
            if (createPlyWorker === undefined) {
                throw new IOException("PLY import requires a browser mesh worker factory");
            }
            await WebReaderPly.importEnvironment(contents, inoutScene, createPlyWorker);
        } else {
            WebEnvironmentPersistence.reportWarning(
                messages,
                WebEnvironmentPersistence.nameOf(resourceName) + ": unsupported scene extension",
            );
        }
    }

    /**
    The passes that fetch what a VRML document names stop after this many,
    which is deeper than any chain of `Inline`s a scene needs
    */
    private static readonly MAXIMUM_FETCH_PASSES: number = 64;

    /**
    Whether the resource is read as VRML 97: `.wrl`, `.wrz` or `.wrl.gz`
    */
    private static isWrl(resourceName: string, type: string): boolean {
        return (
            type === "wrl" ||
            type === "wrz" ||
            (type === "gz" && WebEnvironmentPersistence.nameOf(resourceName).toLowerCase().endsWith(".wrl.gz"))
        );
    }

    /**
    Sends a warning to `messages`, or to the log when there is no list.
    */
    private static reportWarning(messages: ArrayList<string> | null, text: string): void {
        if (messages !== null) {
            messages.add(text);
            return;
        }
        Logger.reportMessage("WebEnvironmentPersistence", Logger.WARNING, "importEnvironment", text);
    }

    /**
    The last segment of the path of a URL, as Java's `File.getName`
    */
    private static nameOf(resourceUrl: string): string {
        const withoutFragment = resourceUrl.split("#")[0] ?? "";
        const withoutQuery = withoutFragment.split("?")[0] ?? "";
        return withoutQuery.substring(withoutQuery.lastIndexOf("/") + 1);
    }

    private static async fetchBytes(resourceUrl: string): Promise<Uint8Array> {
        let response: Response;
        try {
            response = await fetch(resourceUrl);
        } catch {
            throw new IOException('VRML file "' + resourceUrl + '" cannot be read');
        }
        if (!response.ok) {
            throw new IOException(
                'VRML file "' +
                    resourceUrl +
                    '" cannot be read (HTTP ' +
                    response.status +
                    " " +
                    response.statusText +
                    ")",
            );
        }
        return new Uint8Array(await response.arrayBuffer());
    }

    /**
    Reads a VRML 97 document (plain or gzip-compressed) into `scene`.
    @param resourceName URL of the document, or its name when it is not
    fetched (a file of the user's computer)
    @param fetchResources whether the files and images it names are fetched,
    relative to `resourceName`
    @throws IOException when it cannot be inflated or has an error, with the
    first error and its line; nothing is added to the scene then
    */
    private static async importWrl(
        resourceName: string,
        contents: Uint8Array,
        fetchResources: boolean,
        scene: SimpleScene,
        messages: ArrayList<string> | null,
    ): Promise<void> {
        const name = WebEnvironmentPersistence.nameOf(resourceName);
        // Inflated whole before reading, so a corrupt stream is found before
        // anything is added to the scene
        const inflated = await WebFetchedWrlResourceProvider.inflated(contents);
        if (inflated.problem.length > 0) {
            throw new IOException(name + ": " + inflated.problem);
        }
        const provider = new WebFetchedWrlResourceProvider(fetchResources);
        for (let pass = 0; fetchResources && pass < WebEnvironmentPersistence.MAXIMUM_FETCH_PASSES; pass++) {
            WebEnvironmentPersistence.readWrl(
                inflated.bytes,
                resourceName,
                provider,
                new SimpleScene(),
                new ArrayList(),
            );
            if (!(await provider.fetchRequested())) {
                break;
            }
        }
        const diagnostics = new ArrayList<WrlDiagnostic>();
        const read = WebEnvironmentPersistence.readWrl(inflated.bytes, resourceName, provider, scene, diagnostics);
        for (let i = 0; i < diagnostics.size(); i++) {
            const diagnostic = diagnostics.get(i);
            if (!read && diagnostic.isError()) {
                throw new IOException(name + ": " + diagnostic.toString());
            }
        }
        for (let i = 0; i < diagnostics.size(); i++) {
            WebEnvironmentPersistence.reportWarning(messages, name + ": " + diagnostics.get(i).toString());
        }
    }

    private static readWrl(
        bytes: Uint8Array,
        baseUrl: string,
        provider: WrlResourceProvider,
        scene: SimpleScene,
        diagnostics: ArrayList<WrlDiagnostic>,
    ): boolean {
        const source = FilePersistenceElement.ofBytes(bytes);
        try {
            return PersistenceWrl.importEnvironment(source, baseUrl, provider, scene, diagnostics);
        } finally {
            source.close();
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

/**
The browser `WrlResourceProvider`: it replays the documents and images
fetched by earlier passes, and records the URLs it was asked for and did not
have, for `fetchRequested`. A resource that cannot be fetched or decoded is
kept as absent, so it is not asked for again. Documents compressed with gzip
are inflated, as the file provider of `@vitral/fs` does.
*/
class WebFetchedWrlResourceProvider extends WrlResourceProvider {
    private readonly documents = new Map<string, Uint8Array | null>();

    private readonly images = new Map<string, Image | null>();

    private readonly requestedDocuments = new Set<string>();

    private readonly requestedImages = new Set<string>();

    public constructor(private readonly fetching: boolean) {
        super();
    }

    public open(url: string): PersistenceElement | null {
        const bytes = this.documents.get(url);
        if (bytes === undefined) {
            if (this.fetching) {
                this.requestedDocuments.add(url);
            }
            return null;
        }
        return bytes === null ? null : FilePersistenceElement.ofBytes(bytes);
    }

    public override readImage(url: string): Image | null {
        const image = this.images.get(url);
        if (image === undefined) {
            if (this.fetching) {
                this.requestedImages.add(url);
            }
            return null;
        }
        return image;
    }

    /**
    Fetches what the last pass asked for and was not had.
    @return whether anything was asked for
    */
    public async fetchRequested(): Promise<boolean> {
        const documents = [...this.requestedDocuments];
        const images = [...this.requestedImages];
        this.requestedDocuments.clear();
        this.requestedImages.clear();
        await Promise.all([
            ...documents.map(async (url) => {
                this.documents.set(url, await WebFetchedWrlResourceProvider.fetchDocument(url));
            }),
            ...images.map(async (url) => {
                this.images.set(url, await WebFetchedWrlResourceProvider.fetchImage(url));
            }),
        ]);
        return documents.length > 0 || images.length > 0;
    }

    private static async fetchDocument(url: string): Promise<Uint8Array | null> {
        try {
            const response = await fetch(url);
            if (!response.ok) {
                return null;
            }
            const inflated = await WebFetchedWrlResourceProvider.inflated(new Uint8Array(await response.arrayBuffer()));
            return inflated.problem.length > 0 ? null : inflated.bytes;
        } catch {
            return null;
        }
    }

    private static async fetchImage(url: string): Promise<Image | null> {
        try {
            return await WebImagePersistence.importRGBA(url);
        } catch {
            return null;
        }
    }

    /**
    The bytes, inflated by the browser when they start with the gzip magic
    number (RFC 1952: 0x1f 0x8b), and why they could not be inflated
    */
    public static async inflated(contents: Uint8Array): Promise<{ bytes: Uint8Array; problem: string }> {
        if (contents.length < 2 || contents[0] !== 0x1f || contents[1] !== 0x8b) {
            return { bytes: contents, problem: "" };
        }
        try {
            const stream = new Blob([contents as Uint8Array<ArrayBuffer>])
                .stream()
                .pipeThrough(new DecompressionStream("gzip"));
            return { bytes: new Uint8Array(await new Response(stream).arrayBuffer()), problem: "" };
        } catch (caught) {
            return {
                bytes: new Uint8Array(0),
                problem: "Corrupt gzip stream (" + (caught instanceof Error ? caught.message : String(caught)) + ")",
            };
        }
    }
}
