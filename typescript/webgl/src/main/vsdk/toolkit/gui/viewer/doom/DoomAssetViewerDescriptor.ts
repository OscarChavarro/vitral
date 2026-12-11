import type { AssetViewerDescriptor } from "../AssetViewer.js";

/**
The descriptor of `DoomAssetViewer`, in its own file so that the registry can
list it without loading the viewer.
*/
export const DOOM_ASSET_VIEWER_DESCRIPTOR: AssetViewerDescriptor = {
    id: "doom",
    name: "Doom WAD archive",
    formats: ["WAD"],
    extensions: ["wad"],
};
