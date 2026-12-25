package vsdk.toolkit.io.geometry.max3ds;

import java.io.File;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.function.Function;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.PersistenceLabel;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.io.geometry._ImportedBody;

/**
The materials of a 3DS file, read from its `_Reader3dsChunk.ID_MATERIAL`
chunks, and the images of their texture maps, which are asked for the first
time a mesh uses them.
*/
final class _Reader3dsMaterialLibrary
{
    private final Function<String, Image> textureImages;
    /// OWN: the elements belong to this object; released with it.
    private final ArrayList<SimpleMaterial> materials =
        new ArrayList<SimpleMaterial>();
    private final ArrayList<String> textureFilenames = new ArrayList<String>();
    /// BORROW: elements owned by the scene that received them with `addImage`; null for an image
    /// not found.
    private final HashMap<String, Image> images = new HashMap<String, Image>();
    private boolean bumpMapReported = false;
    private boolean secondTextureReported = false;

    /**
    @param textureImages gives the image of a texture map from the name of
    its file; null for no textures
    */
    _Reader3dsMaterialLibrary(Function<String, Image> textureImages)
    {
        this.textureImages = textureImages;
    }

    /**
    The images of the folder of a file. Texture maps of 3DS files name their
    images in upper case, as DOS did; the images are looked for in lower
    case. An image that cannot be read is replaced by a test pattern.
    */
    static Function<String, Image> folderImages(String folder)
    {
        return filename -> {
            String path = folder + "/" + filename.toLowerCase();
            try {
                return ImagePersistence.importRGB(new File(path));
            }
            catch ( Exception e ) {
                Logger.reportMessage(null, VSDK.WARNING, "Reader3ds.loadImage",
                    "Cannot read the image \"" + path +
                    "\", using a test pattern: " + e);
                /// OWN: returned to the caller.
                RGBImageUncompressed pattern = new RGBImageUncompressed();
                pattern.init(64, 64);
                pattern.createTestPattern();
                return pattern;
            }
        };
    }

    void read(_Reader3dsChunk materialChunk) throws IOException
    {
        SimpleMaterial material = new SimpleMaterial().withDoubleSided(false);
        String textureFilename = null;
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = materialChunk.getData();

        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(
            SimpleMaterial.class, "material") ) {
            while ( materialChunk.hasSubChunk() ) {
                /// BORROW: `chunkLabelRef`: label of the persistence element; valid until
                /// `endLabel`, which releases it.
                try ( PersistenceLabel chunkLabelRef = dataRef.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = materialChunk.nextSubChunk();
                    switch ( chunk.getId() ) {
                      case _Reader3dsChunk.ID_MATERIAL_NAME:
                        material = material.withName(readName(chunk));
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_AMBIENT:
                        material = material.withAmbient(
                            readColor(chunk, "ambient"));
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_DIFFUSE:
                        material = material.withDiffuse(
                            readColor(chunk, "diffuse"));
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_SPECULAR:
                        material = material.withSpecular(
                            readColor(chunk, "specular"));
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_SHININESS:
                        material = material.withPhongExponent(
                            readPercentage(chunk, "shininess"));
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY:
                        int transparency = Math.min(
                            readPercentage(chunk, "transparency"), 100);
                        if ( transparency > 0 ) {
                            material = material.withOpacity(
                                1.0 - transparency / 100.0);
                        }
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_TWO_SIDED:
                        material = material.withDoubleSided(true);
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_TEXTURE1:
                        textureFilename = readMapFilename(chunk);
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_BUMP_MAP:
                        bumpMapReported = reportOnce(bumpMapReported,
                            "bump maps");
                        break;
                      case _Reader3dsChunk.ID_MATERIAL_TEXTURE2:
                        secondTextureReported = reportOnce(
                            secondTextureReported, "second texture maps");
                        break;
                      default:
                        break;
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        dataRef.skip(rest);
                    }
                }
            }
        }
        materials.add(material);
        textureFilenames.add(textureFilename);
    }

    /** The material with the name, or the default material. */
    /// OWN (return): new object; the caller holds it.
    SimpleMaterial material(String name)
    {
        int index = indexOf(name);
        return index >= 0 ? materials.get(index) :
            _ImportedBody.defaultMaterial(true);
    }

    /** The texture image of the material with the name, or null. */
    /// BORROW (return): image owned by the scene, or null.
    Image texture(String name)
    {
        int index = indexOf(name);
        if ( index < 0 || textureImages == null ) {
            return null;
        }
        String filename = textureFilenames.get(index);
        if ( filename == null || filename.isEmpty() ) {
            return null;
        }
        return images.computeIfAbsent(filename, textureImages);
    }

    private int indexOf(String name)
    {
        int i;
        for ( i = 0; i < materials.size(); i++ ) {
            if ( name.equals(materials.get(i).getName()) ) {
                return i;
            }
        }
        return -1;
    }

    private boolean reportOnce(boolean reported, String feature)
    {
        if ( !reported ) {
            Logger.reportMessage(this, VSDK.WARNING, "Reader3ds.read",
                "The " + feature + " of the materials are not imported.");
        }
        return true;
    }

    private static String readName(_Reader3dsChunk chunk) throws IOException
    {
        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = chunk.getData().startLabel(String.class,
            "name") ) {
            return chunk.getData().readAsciiString();
        }
    }

    /** Color of a color chunk: black when it has no color sub-chunk. */
    private static ColorRgb readColor(_Reader3dsChunk colorChunk, String role)
        throws IOException
    {
        ColorRgb color = new ColorRgb();
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = colorChunk.getData();

        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(ColorRgb.class,
            role) ) {
            while ( colorChunk.hasSubChunk() ) {
                /// BORROW: `chunkLabelRef`: label of the persistence element; valid until
                /// `endLabel`, which releases it.
                try ( PersistenceLabel chunkLabelRef = dataRef.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = colorChunk.nextSubChunk();
                    if ( chunk.getId() == _Reader3dsChunk.ID_COLOR_BYTES ) {
                        /// BORROW: `lRef`: label of the persistence element; valid until
                        /// `endLabel`, which releases it.
                        try ( PersistenceLabel lRef = dataRef.startLabel(
                            ColorRgb.class, "color") ) {
                            double r = dataRef.readUInt8() / 255.0;
                            double g = dataRef.readUInt8() / 255.0;
                            double b = dataRef.readUInt8() / 255.0;
                            color = new ColorRgb(r, g, b);
                        }
                    }
                    else if ( chunk.getId() == _Reader3dsChunk.ID_COLOR_FLOAT ) {
                        /// BORROW: `lRef`: label of the persistence element; valid until
                        /// `endLabel`, which releases it.
                        try ( PersistenceLabel lRef = dataRef.startLabel(
                            ColorRgb.class, "color") ) {
                            double r = dataRef.readFloat32LE();
                            double g = dataRef.readFloat32LE();
                            double b = dataRef.readFloat32LE();
                            color = new ColorRgb(r, g, b);
                        }
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        dataRef.skip(rest);
                    }
                }
            }
        }
        return color;
    }

    /** Percentage of a chunk: 0 when it has no percentage sub-chunk. */
    private static int readPercentage(_Reader3dsChunk percentageChunk,
        String role) throws IOException
    {
        int percentage = 0;
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = percentageChunk.getData();

        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(
            Integer.class, role) ) {
            while ( percentageChunk.hasSubChunk() ) {
                /// BORROW: `chunkLabelRef`: label of the persistence element; valid until
                /// `endLabel`, which releases it.
                try ( PersistenceLabel chunkLabelRef = dataRef.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = percentageChunk.nextSubChunk();
                    if ( chunk.getId() == _Reader3dsChunk.ID_PERCENTAGE ) {
                        /// BORROW: `lRef`: label of the persistence element; valid until
                        /// `endLabel`, which releases it.
                        try ( PersistenceLabel lRef = dataRef.startLabel(
                            Integer.class, "percentage") ) {
                            percentage = dataRef.readUInt16LE();
                        }
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        dataRef.skip(rest);
                    }
                }
            }
        }
        return percentage;
    }

    private static String readMapFilename(_Reader3dsChunk mapChunk)
        throws IOException
    {
        String filename = null;
        /// BORROW: result of `_Reader3dsChunk.getData`; valid in this method.
        PersistenceElement dataRef = mapChunk.getData();

        /// BORROW: `labelRef`: label of the persistence element; valid until `endLabel`, which
        /// releases it.
        try ( PersistenceLabel labelRef = dataRef.startLabel(Image.class,
            "textureMap") ) {
            while ( mapChunk.hasSubChunk() ) {
                /// BORROW: `chunkLabelRef`: label of the persistence element; valid until
                /// `endLabel`, which releases it.
                try ( PersistenceLabel chunkLabelRef = dataRef.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = mapChunk.nextSubChunk();
                    if ( chunk.getId() ==
                         _Reader3dsChunk.ID_MATERIAL_MAP_FILENAME ) {
                        /// BORROW: `lRef`: label of the persistence element; valid until
                        /// `endLabel`, which releases it.
                        try ( PersistenceLabel lRef = dataRef.startLabel(
                            String.class, "filename") ) {
                            filename = dataRef.readAsciiString();
                        }
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        dataRef.skip(rest);
                    }
                }
            }
        }
        return filename;
    }
}
