import type { AssetViewerDescriptor } from "../AssetViewer.js";

/**
The descriptor of `MeshAssetViewer`, in its own file so that the registry can
list it without loading the viewer.
*/
export const MESH_ASSET_VIEWER_DESCRIPTOR: AssetViewerDescriptor = {
    id: "mesh",
    name: "3D Studio mesh",
    formats: ["3DS"],
    extensions: ["3ds"],
};
