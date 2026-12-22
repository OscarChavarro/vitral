//= References:                                                             =
//= [FERC1996] Fercoq, Robin. "3D Studio SimpleMaterial Library File Format",     =
//=     internet document posted at alt.3d and alt.3d-studio                =
//=     (usenet lists), revision 0.1, may 1996                              =
//= [PITT1994] Pitts, Jim. "3D Studio File Format", internet document       =
//=     posted at alt.3d and alt.3d-studio (usenet lists), december 1994    =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

import type { SimpleScene } from "@vitral/base/vsdk/toolkit/environment/scene/SimpleScene";
import { VSDK } from "@vitral/base/vsdk/toolkit/common/VSDK";
import { Logger } from "@vitral/base/vsdk/toolkit/common/logging/Logger";
import type { PersistenceElement } from "@vitral/base/vsdk/toolkit/io/PersistenceElement";
import { Reader3ds as BaseReader3ds } from "@vitral/base/vsdk/toolkit/io/geometry/max3ds/Reader3ds";
import type { Image } from "@vitral/base/vsdk/toolkit/media/image/Image";
import { RGBImageUncompressed } from "@vitral/base/vsdk/toolkit/media/image/RGBImageUncompressed";
import { File } from "../../../../../java/io/File.js";
import { ImagePersistence } from "../../image/ImagePersistence.js";

/**
The file system part of `vsdk.toolkit.io.geometry.Reader3ds`: reading 3DS
data with the texture images of a folder. The reader itself, which reads
only the `PersistenceElement` it is given, is `Reader3ds` of `@vitral/base`.
*/
export class Reader3ds {
    /**
    Adds to the scene a body for each triangle mesh of the 3DS data, read
    from their start, with the texture images of a folder. Throws IOException
    when the data are not a 3DS file or a mesh is not consistent.
    @param source the 3DS data; the caller closes it
    @param pathname folder of the texture images
    @param sourcename name of the data, for error messages
    */
    public static importEnvironment(
        source: PersistenceElement,
        pathname: string,
        sourcename: string,
        inoutSimpleScene: SimpleScene,
    ): void {
        BaseReader3ds.read(source, sourcename, Reader3ds.folderImages(pathname), inoutSimpleScene);
    }

    /**
    The images of the folder of a file. Texture maps of 3DS files name their
    images in upper case, as DOS did; the images are looked for in lower
    case. An image that cannot be read is replaced by a test pattern.
    */
    public static folderImages(folder: string): (filename: string) => Image {
        return (filename) => {
            const path = folder + "/" + filename.toLowerCase();
            try {
                return ImagePersistence.importRGB<RGBImageUncompressed>(new File(path));
            } catch (e) {
                Logger.reportMessage(
                    null,
                    VSDK.WARNING,
                    "Reader3ds.loadImage",
                    'Cannot read the image "' + path + '", using a test pattern: ' + String(e),
                );
                const pattern = new RGBImageUncompressed();
                pattern.init(64, 64);
                pattern.createTestPattern();
                return pattern;
            }
        };
    }
}
