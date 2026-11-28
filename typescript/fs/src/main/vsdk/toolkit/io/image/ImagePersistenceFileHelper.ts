import { ImagePersistenceHelper } from "@vitral/base/vsdk/toolkit/io/image/ImagePersistenceHelper";
import { ImageNotRecognizedException } from "@vitral/base/vsdk/toolkit/io/image/ImageNotRecognizedException";
import type { Image } from "@vitral/base/vsdk/toolkit/media/Image";
import type { IndexedColorImageUncompressed } from "@vitral/base/vsdk/toolkit/media/IndexedColorImageUncompressed";
import type { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBAImageUncompressed";
import type { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/RGBImageUncompressed";
import type { File } from "../../../../java/io/File.js";

/**
The `java.io.File` flavors of Java's `ImagePersistenceHelper`
(`importRGB(File)`, `importRGBA(File)`, `importIndexedColor(File)`,
`exportGIF(File, Image)` and `exportPNG(File, Image)`). The platform-neutral
helper of `@vitral/base` declares only the stream operations, so a helper that
reads files extends this class, and the `@vitral/fs` `ImagePersistence`
dispatches its file methods to the registered helpers of this kind.
*/
export abstract class ImagePersistenceFileHelper extends ImagePersistenceHelper {
    public importRGBFromFile(fd: File): RGBImageUncompressed {
        throw new ImageNotRecognizedException("Not implemented in helper", fd.getPath().toCString());
    }

    public importRGBAFromFile(fd: File): RGBAImageUncompressed {
        throw new ImageNotRecognizedException("Not implemented in helper", fd.getPath().toCString());
    }

    public importIndexedColorFromFile(fd: File): IndexedColorImageUncompressed {
        throw new ImageNotRecognizedException("Not implemented in helper", fd.getPath().toCString());
    }

    public exportGIFToFile(_fd: File, _img: Image): boolean {
        return false;
    }

    public exportPNGToFile(_fd: File, _img: Image): void {
        throw new Error("No helper supported");
    }
}
