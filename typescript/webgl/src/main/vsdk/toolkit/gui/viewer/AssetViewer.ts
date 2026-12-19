import type { PersistenceElement } from "@vitral/base";

/**
What an asset viewer shows, known without loading its code: the registry
lists descriptors to choose a viewer for a file.
*/
export interface AssetViewerDescriptor {
    /** The key of the viewer in `AssetViewerRegistry`, such as "md2". */
    readonly id: string;
    readonly name: string;
    /** The file formats it shows, as the format names of the host application. */
    readonly formats: readonly string[];
    /** The file name extensions it shows, in lower case and without the dot. */
    readonly extensions: readonly string[];
}

/**
Opens the companion files of the file a viewer shows, such as the skin image
of a model, which a host finds next to it (a sibling file of a project, a URL
relative to the model's one...).
*/
export interface CompanionResolver {
    /**
    @param role what the companion is for, such as "skin"
    @param candidates file names to try in order, relative to the folder of
    the primary file
    @return an element over the first candidate found, or null when none is
    */
    open(role: string, candidates: readonly string[]): Promise<PersistenceElement | null>;
}

/** What a host gives a viewer to load. */
export interface AssetViewerContext {
    /**
    The file to show, read from its start. The viewer does not close it: the
    host keeps it open until it disposes the viewer, which may read it again.
    */
    readonly primary: PersistenceElement;
    /** The name of the primary file, without folders, such as "samourai.md2". */
    readonly primaryName: string;
    readonly companions: CompanionResolver;
    /** Aborted when the host no longer wants the load, such as when another file is chosen. */
    readonly signal: AbortSignal;
    /** Shows a message over the viewer, such as the progress of the load; null hides it. */
    reportStatus(message: string | null): void;
    /**
    The user went inside the viewer to another file of the folder of the primary one, which the viewer opened as a
    companion and shows now. The host selects that file in its views and takes it as the primary one, and keeps the
    viewer, which it does not load again. A host that can not change its file leaves this method out.
    @param name the name of the file, without folders
    @return false when the host has no such file, and then the primary one is still the one before
    */
    movePrimary?(name: string): boolean;
}

/**
A viewer of one kind of file, independent of any GUI framework: it mounts
itself into an element of the host page, reads the file through a
`PersistenceElement` and draws it. Hosts (an Angular component, a plain page)
create it with `AssetViewerModule.create`, call `attach` once, `load` for each
file, and `dispose` at the end.
*/
export interface AssetViewer {
    /** Creates the viewer's elements (a canvas, controls...) inside the host element, which they fill. */
    attach(host: HTMLElement): Promise<void>;
    /** Reads and shows a file. */
    load(context: AssetViewerContext): Promise<void>;
    /** Stops the viewer, releases its resources and removes its elements. */
    dispose(): void;
}

/** The code of a viewer, loaded on demand by `AssetViewerRegistry.load`. */
export interface AssetViewerModule {
    readonly descriptor: AssetViewerDescriptor;
    create(): AssetViewer;
}
