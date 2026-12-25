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
    private final ArrayList<SimpleMaterial> materials =
        new ArrayList<SimpleMaterial>();
    private final ArrayList<String> textureFilenames = new ArrayList<String>();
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
        PersistenceElement data = materialChunk.getData();

        try ( PersistenceLabel label = data.startLabel(
            SimpleMaterial.class, "material") ) {
            while ( materialChunk.hasSubChunk() ) {
                try ( PersistenceLabel chunkLabel = data.startLabel(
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
                        data.skip(rest);
                    }
                }
            }
        }
        materials.add(material);
        textureFilenames.add(textureFilename);
    }

    /** The material with the name, or the default material. */
    SimpleMaterial material(String name)
    {
        int index = indexOf(name);
        return index >= 0 ? materials.get(index) :
            _ImportedBody.defaultMaterial(true);
    }

    /** The texture image of the material with the name, or null. */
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
        try ( PersistenceLabel label = chunk.getData().startLabel(String.class,
            "name") ) {
            return chunk.getData().readAsciiString();
        }
    }

    /** Color of a color chunk: black when it has no color sub-chunk. */
    private static ColorRgb readColor(_Reader3dsChunk colorChunk, String role)
        throws IOException
    {
        ColorRgb color = new ColorRgb();
        PersistenceElement data = colorChunk.getData();

        try ( PersistenceLabel label = data.startLabel(ColorRgb.class,
            role) ) {
            while ( colorChunk.hasSubChunk() ) {
                try ( PersistenceLabel chunkLabel = data.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = colorChunk.nextSubChunk();
                    if ( chunk.getId() == _Reader3dsChunk.ID_COLOR_BYTES ) {
                        try ( PersistenceLabel l = data.startLabel(
                            ColorRgb.class, "color") ) {
                            double r = data.readUInt8() / 255.0;
                            double g = data.readUInt8() / 255.0;
                            double b = data.readUInt8() / 255.0;
                            color = new ColorRgb(r, g, b);
                        }
                    }
                    else if ( chunk.getId() == _Reader3dsChunk.ID_COLOR_FLOAT ) {
                        try ( PersistenceLabel l = data.startLabel(
                            ColorRgb.class, "color") ) {
                            double r = data.readFloat32LE();
                            double g = data.readFloat32LE();
                            double b = data.readFloat32LE();
                            color = new ColorRgb(r, g, b);
                        }
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        data.skip(rest);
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
        PersistenceElement data = percentageChunk.getData();

        try ( PersistenceLabel label = data.startLabel(
            Integer.class, role) ) {
            while ( percentageChunk.hasSubChunk() ) {
                try ( PersistenceLabel chunkLabel = data.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = percentageChunk.nextSubChunk();
                    if ( chunk.getId() == _Reader3dsChunk.ID_PERCENTAGE ) {
                        try ( PersistenceLabel l = data.startLabel(
                            Integer.class, "percentage") ) {
                            percentage = data.readUInt16LE();
                        }
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        data.skip(rest);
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
        PersistenceElement data = mapChunk.getData();

        try ( PersistenceLabel label = data.startLabel(Image.class,
            "textureMap") ) {
            while ( mapChunk.hasSubChunk() ) {
                try ( PersistenceLabel chunkLabel = data.startLabel(
                    _Reader3dsChunk.TYPE, "chunk") ) {
                    _Reader3dsChunk chunk = mapChunk.nextSubChunk();
                    if ( chunk.getId() ==
                         _Reader3dsChunk.ID_MATERIAL_MAP_FILENAME ) {
                        try ( PersistenceLabel l = data.startLabel(
                            String.class, "filename") ) {
                            filename = data.readAsciiString();
                        }
                    }
                    long rest = chunk.remaining();
                    if ( rest > 0 ) {
                        data.skip(rest);
                    }
                }
            }
        }
        return filename;
    }
}
