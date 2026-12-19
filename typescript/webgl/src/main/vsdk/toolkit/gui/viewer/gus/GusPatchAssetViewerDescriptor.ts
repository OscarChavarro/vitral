import type { AssetViewerDescriptor } from "../AssetViewer.js";

/**
The descriptor of `GusPatchAssetViewer`, in its own file so that the registry can
list it without loading the viewer.
*/
export const GUS_PATCH_ASSET_VIEWER_DESCRIPTOR: AssetViewerDescriptor = {
    id: "gusPatch",
    name: "Gravis UltraSound patch",
    formats: ["GUS_PATCH"],
    extensions: ["pat"],
};
