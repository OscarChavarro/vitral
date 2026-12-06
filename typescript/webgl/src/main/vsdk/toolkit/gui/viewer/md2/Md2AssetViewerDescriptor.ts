import type { AssetViewerDescriptor } from "../AssetViewer.js";

/**
The descriptor of `Md2AssetViewer`, in its own file so that the registry can
list it without loading the viewer.
*/
export const MD2_ASSET_VIEWER_DESCRIPTOR: AssetViewerDescriptor = {
    id: "md2",
    name: "Quake II MD2 model",
    formats: ["MD2"],
    extensions: ["md2"],
};
