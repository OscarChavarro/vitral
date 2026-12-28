import { IOException } from "@vitral/base/java/io/IOException";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import { ImagePersistenceRaw as BaseReader } from "@vitral/base/vsdk/toolkit/io/image/ImagePersistenceRaw";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import type { Image } from "@vitral/base/vsdk/toolkit/media/image/Image";
import { File } from "../../../../java/io/File.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";

/**
File-system-bound half of `vsdk.toolkit.io.image.ImagePersistenceRaw`: the
flavor that opens a `java.io.File`. The reader itself is the class of the same
name of `@vitral/base`.
*/
export class ImagePersistenceRaw extends BaseReader {
    /// OWN (return): new object, or null if the file has another size (reported to the `Logger`);
    /// the caller holds it.
    public static override importImage(file: File, width: number, height: number, bytesPerPixel: number): Image | null;
    public static override importImage(
        element: PersistenceElement,
        name: string,
        width: number,
        height: number,
        bytesPerPixel: number,
    ): Image | null;
    public static override importImage(
        source: File | PersistenceElement,
        name: string | number,
        width: number,
        height: number,
        bytesPerPixel?: number,
    ): Image | null {
        if (!(source instanceof File)) {
            return BaseReader.importImage(source, name as string, width, height, bytesPerPixel!);
        }
        const path = source.getPath().toString();
        let element: FilePersistenceElement;
        try {
            element = FilePersistenceElement.open(source);
        } catch (error) {
            if (!(error instanceof IOException)) throw error;
            Logger.reportMessage(null, Logger.ERROR, "ImagePersistenceRaw.importImage", "Can not open " + path);
            return null;
        }
        try {
            // For a file, the numbers are one place before
            return BaseReader.importImage(element, path, name as number, width, height);
        } finally {
            element.close();
        }
    }
}
