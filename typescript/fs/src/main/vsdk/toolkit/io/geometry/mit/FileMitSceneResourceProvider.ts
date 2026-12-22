/*
Deep module specifiers rather than the `@vitral/base` barrel: this module is on
the import path of the raytracing worker thread, and the barrel makes every
worker compile the whole library (measured: 19.7 s versus 1.3 s to boot 72
workers on a 72-core host).
*/
import type { MitSceneResourceProvider } from "@vitral/base/vsdk/toolkit/io/geometry/mit/MitSceneResourceProvider";
import type { HeightFieldSolid } from "@vitral/base/vsdk/toolkit/environment/geometry/volume/HeightFieldSolid";
import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import type { RGBAImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBAImageUncompressed";
import type { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import { File } from "../../../../../java/io/File.js";
import { FileInputStream } from "../../../../../java/io/FileInputStream.js";
import { ImagePersistenceRasterImport } from "../../image/ImagePersistenceRasterImport.js";
import { EnvironmentPersistence } from "../EnvironmentPersistence.js";
import { ReaderAltimetry } from "../ReaderAltimetry.js";

/**
The local file system half of {@link MitSceneResourceProvider}: resources are
file names, relative ones to the working directory.
*/
export class FileMitSceneResourceProvider implements MitSceneResourceProvider {
    public canOpen(path: string): boolean {
        return new File(path).canRead();
    }

    public readAllBytes(path: string): Uint8Array {
        const stream = new FileInputStream(path);
        try {
            return stream.readAllBytes();
        } finally {
            stream.close();
        }
    }

    public importRGB(path: string): RGBImageUncompressed | null {
        return ImagePersistenceRasterImport.importRGB(path);
    }

    public importRGBA(path: string): RGBAImageUncompressed | null {
        return ImagePersistenceRasterImport.importRGBA(path);
    }

    public importEnvironment(path: string, scene: SimpleScene): void {
        EnvironmentPersistence.importEnvironment(new File(path), scene);
    }

    public importHeightField(path: string): HeightFieldSolid {
        return ReaderAltimetry.importHeightField(path);
    }
}
