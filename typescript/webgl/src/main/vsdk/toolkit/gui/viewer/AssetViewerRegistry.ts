import type { AssetViewerDescriptor, AssetViewerModule } from "./AssetViewer.js";
import { DOOM_ASSET_VIEWER_DESCRIPTOR } from "./doom/DoomAssetViewerDescriptor.js";
import { GUS_PATCH_ASSET_VIEWER_DESCRIPTOR } from "./gus/GusPatchAssetViewerDescriptor.js";
import { MD2_ASSET_VIEWER_DESCRIPTOR } from "./md2/Md2AssetViewerDescriptor.js";
import { MESH_ASSET_VIEWER_DESCRIPTOR } from "./mesh/MeshAssetViewerDescriptor.js";

interface AssetViewerEntry {
    readonly descriptor: AssetViewerDescriptor;
    readonly load: () => Promise<AssetViewerModule>;
}

/**
The asset viewers of Vitral. Each viewer is loaded with a dynamic `import()`,
so bundlers put it in a chunk of its own, which a page downloads only when it
shows a file of that kind. The descriptors are small modules of their own, so
listing the viewers loads none of them.
*/
export class AssetViewerRegistry {
    private static readonly entries: readonly AssetViewerEntry[] = [
        {
            descriptor: MD2_ASSET_VIEWER_DESCRIPTOR,
            load: async () => (await import("./md2/Md2AssetViewer.js")).MD2_ASSET_VIEWER_MODULE,
        },
        {
            descriptor: MESH_ASSET_VIEWER_DESCRIPTOR,
            load: async () => (await import("./mesh/MeshAssetViewer.js")).MESH_ASSET_VIEWER_MODULE,
        },
        {
            descriptor: DOOM_ASSET_VIEWER_DESCRIPTOR,
            load: async () => (await import("./doom/DoomAssetViewer.js")).DOOM_ASSET_VIEWER_MODULE,
        },
        {
            descriptor: GUS_PATCH_ASSET_VIEWER_DESCRIPTOR,
            load: async () => (await import("./gus/GusPatchAssetViewer.js")).GUS_PATCH_ASSET_VIEWER_MODULE,
        },
    ];

    public static descriptors(): readonly AssetViewerDescriptor[] {
        return AssetViewerRegistry.entries.map((entry) => entry.descriptor);
    }

    /** The viewer of a file name extension (with or without its dot, in any case), or null. */
    public static findByExtension(extension: string): AssetViewerDescriptor | null {
        const key = extension.replace(/^\./, "").toLowerCase();
        return AssetViewerRegistry.descriptors().find((d) => d.extensions.includes(key)) ?? null;
    }

    /** The viewer of a file format of the host application, or null. */
    public static findByFormat(format: string): AssetViewerDescriptor | null {
        return AssetViewerRegistry.descriptors().find((d) => d.formats.includes(format)) ?? null;
    }

    /**
    Loads the code of a viewer.
    @throws Error when no viewer has that id
    */
    public static async load(id: string): Promise<AssetViewerModule> {
        const entry = AssetViewerRegistry.entries.find((e) => e.descriptor.id === id);
        if (entry === undefined) {
            throw new Error('No asset viewer "' + id + '"');
        }
        return entry.load();
    }
}
