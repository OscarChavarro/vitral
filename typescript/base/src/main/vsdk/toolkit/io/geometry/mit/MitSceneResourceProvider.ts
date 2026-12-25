import type { HeightFieldSolid } from "../../../environment/geometry/volume/HeightFieldSolid.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import type { RGBAImageUncompressed } from "../../../media/image/RGBAImageUncompressed.js";
import type { RGBImageUncompressed } from "../../../media/image/RGBImageUncompressed.js";

/**
The file-system seam of {@link ReaderMitScene}, as {@link ObjResourceProvider}
is the seam of `ReaderObj`.

The Java and cpp readers open the scene file and every file it names (texture
images, bump maps, OBJ files, height fields and cubemap faces) from the local
file system. The TypeScript edition serves Node, which has one, and the
browser, which names a resource by URL. The parser stays one port of the
reference text, and each runtime supplies these operations: `@vitral/fs`
reads local files, and `@vitral/webgl` answers from resources it fetched
before the parse began.

Every operation is synchronous, as it is in the reference.
*/
export interface MitSceneResourceProvider {
    /**
    cpp `fopen(path, "rb")` succeeding.
    @param path name of the resource, as the scene resolves it
    */
    canOpen(path: string): boolean;

    /**
    Whole contents of a resource; throws when it can not be read.
    @param path name of the resource
    */
    readAllBytes(path: string): Uint8Array;

    /**
    cpp `ImagePersistence::importRGB`: an empty image (or null) for a file
    that can not be read.
    @param path name of the image resource
    */
    /// OWN (return): new object; the caller owns it
    importRGB(path: string): RGBImageUncompressed | null;

    /**
    cpp `ImagePersistence::importRGBA`: null (or an empty image) for a file
    that can not be read.
    @param path name of the image resource
    */
    /// OWN (return): new object; the caller owns it
    importRGBA(path: string): RGBAImageUncompressed | null;

    /**
    `EnvironmentPersistence.importEnvironment`: adds to the scene the bodies
    of a geometry file, picked by its extension.
    @param path name of the geometry resource
    @param sceneRef scene that receives the bodies
    */
    /// BORROW: `sceneRef`: valid during the call
    importEnvironment(path: string, sceneRef: SimpleScene): void;

    /**
    cpp `ReaderAltimetry::importHeightField`; throws `VSDKFatalException`
    for unreadable or malformed files.
    @param path name of the altimetry resource
    */
    /// OWN (return): new object; the caller owns it
    importHeightField(path: string): HeightFieldSolid;
}
