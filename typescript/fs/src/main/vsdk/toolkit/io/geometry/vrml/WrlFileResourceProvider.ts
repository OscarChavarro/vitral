import { IOException } from "@vitral/base/java/io/IOException";
import type { Image } from "@vitral/base/vsdk/toolkit/media/image/Image";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { WrlResourceProvider } from "@vitral/base/vsdk/toolkit/io/geometry/vrml/WrlResourceProvider";
import { File } from "../../../../../java/io/File.js";
import { FilePersistenceElement } from "../../FilePersistenceElement.js";
import { GzipPersistenceElement } from "../../GzipPersistenceElement.js";
import { ImagePersistence } from "../../image/ImagePersistence.js";

/**
The resources of a VRML document from local files: a URL is a path, with
or without "file:", a file compressed with gzip is inflated by
`GzipPersistenceElement`, and images are decoded by `ImagePersistence`
(with the formats it has helpers for). URLs of other schemes ("http:",
"urn:") give nothing.
*/
export class WrlFileResourceProvider extends WrlResourceProvider {
    public override open(url: string): PersistenceElement | null {
        const path: string = WrlFileResourceProvider.pathOf(url);
        if (path.length === 0) {
            return null;
        }
        let file: FilePersistenceElement;
        try {
            file = FilePersistenceElement.open(new File(path), "read");
        } catch (caught) {
            if (caught instanceof IOException) {
                return null;
            }
            throw caught;
        }
        if (!GzipPersistenceElement.startsWithGzipMagic(file)) {
            return file;
        }
        return GzipPersistenceElement.of(file);
    }

    public override readImage(url: string): Image | null {
        const path: string = WrlFileResourceProvider.pathOf(url);
        if (path.length === 0 || !new File(path).exists()) {
            return null;
        }
        try {
            return ImagePersistence.importRGBA(new File(path));
        } catch {
            return null;
        }
    }

    /**
    The local path of a URL, without "file:" or "file://"; an empty text for another scheme
    */
    public static pathOf(url: string): string {
        if (url.startsWith("file://")) {
            return url.substring(7);
        }
        if (url.startsWith("file:")) {
            return url.substring(5);
        }
        // A scheme is two or more letters before ':'; one letter is a drive (C:)
        const colon: number = url.indexOf(":");
        if (colon > 1) {
            let scheme: boolean = true;
            for (let i: number = 0; i < colon && scheme; i++) {
                const c: string = url.charAt(i);
                scheme =
                    (c >= "a" && c <= "z") ||
                    (c >= "A" && c <= "Z") ||
                    (i > 0 && ((c >= "0" && c <= "9") || c === "+" || c === "-" || c === "."));
            }
            if (scheme) {
                return "";
            }
        }
        return url;
    }
}
