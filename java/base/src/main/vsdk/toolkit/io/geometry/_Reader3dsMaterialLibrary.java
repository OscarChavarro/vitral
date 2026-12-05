package vsdk.toolkit.io.geometry;

import java.io.File;
import java.util.ArrayList;
import java.util.HashMap;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.Image;
import vsdk.toolkit.media.RGBImageUncompressed;

/**
The materials of a 3DS file, read from its `_Reader3dsChunk.ID_MATERIAL`
chunks, and the images of their texture maps, which are loaded from the
folder of the file the first time a mesh uses them.
*/
final class _Reader3dsMaterialLibrary
{
    private final String folder;
    private final ArrayList<SimpleMaterial> materials =
        new ArrayList<SimpleMaterial>();
    private final ArrayList<String> textureFilenames = new ArrayList<String>();
    private final HashMap<String, Image> images = new HashMap<String, Image>();
    private boolean bumpMapReported = false;
    private boolean secondTextureReported = false;

    _Reader3dsMaterialLibrary(String folder)
    {
        this.folder = folder;
    }

    void read(_Reader3dsChunk materialChunk) throws Exception
    {
        SimpleMaterial material = new SimpleMaterial().withDoubleSided(false);
        String textureFilename = null;

        while ( materialChunk.hasSubChunk() ) {
            _Reader3dsChunk chunk = materialChunk.nextSubChunk();
            switch ( chunk.id ) {
              case _Reader3dsChunk.ID_MATERIAL_NAME:
                material = material.withName(chunk.readString());
                break;
              case _Reader3dsChunk.ID_MATERIAL_AMBIENT:
                material = material.withAmbient(readColor(chunk));
                break;
              case _Reader3dsChunk.ID_MATERIAL_DIFFUSE:
                material = material.withDiffuse(readColor(chunk));
                break;
              case _Reader3dsChunk.ID_MATERIAL_SPECULAR:
                material = material.withSpecular(readColor(chunk));
                break;
              case _Reader3dsChunk.ID_MATERIAL_SHININESS:
                material = material.withPhongExponent(readPercentage(chunk));
                break;
              case _Reader3dsChunk.ID_MATERIAL_TRANSPARENCY:
                int transparency = Math.min(readPercentage(chunk), 100);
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
                bumpMapReported = reportOnce(bumpMapReported, "bump maps");
                break;
              case _Reader3dsChunk.ID_MATERIAL_TEXTURE2:
                secondTextureReported = reportOnce(secondTextureReported,
                    "second texture maps");
                break;
              default:
                break;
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

        if ( index < 0 ) {
            return null;
        }
        String filename = textureFilenames.get(index);
        if ( filename == null || filename.isEmpty() ) {
            return null;
        }
        return images.computeIfAbsent(filename, this::loadImage);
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

    /**
    Texture maps of 3DS files name their images in upper case, as DOS did;
    the images are looked for in lower case. An image that cannot be read is
    replaced by a test pattern.
    */
    private Image loadImage(String filename)
    {
        String path = folder + "/" + filename.toLowerCase();

        try {
            return ImagePersistence.importRGB(new File(path));
        }
        catch ( Exception e ) {
            Logger.reportMessage(this, VSDK.WARNING, "Reader3ds.loadImage",
                "Cannot read the image \"" + path +
                "\", using a test pattern: " + e);
            RGBImageUncompressed pattern = new RGBImageUncompressed();
            pattern.init(64, 64);
            pattern.createTestPattern();
            return pattern;
        }
    }

    private boolean reportOnce(boolean reported, String feature)
    {
        if ( !reported ) {
            Logger.reportMessage(this, VSDK.WARNING, "Reader3ds.read",
                "The " + feature + " of the materials are not imported.");
        }
        return true;
    }

    /** Color of a color chunk: black when it has no color sub-chunk. */
    private static ColorRgb readColor(_Reader3dsChunk colorChunk)
        throws Exception
    {
        ColorRgb color = new ColorRgb();

        while ( colorChunk.hasSubChunk() ) {
            _Reader3dsChunk chunk = colorChunk.nextSubChunk();
            if ( chunk.id == _Reader3dsChunk.ID_COLOR_BYTES ) {
                color = new ColorRgb(chunk.readByte() / 255.0,
                    chunk.readByte() / 255.0, chunk.readByte() / 255.0);
            }
            else if ( chunk.id == _Reader3dsChunk.ID_COLOR_FLOAT ) {
                color = new ColorRgb(chunk.readFloat(), chunk.readFloat(),
                    chunk.readFloat());
            }
        }
        return color;
    }

    /** Percentage of a chunk: 0 when it has no percentage sub-chunk. */
    private static int readPercentage(_Reader3dsChunk percentageChunk)
        throws Exception
    {
        int percentage = 0;

        while ( percentageChunk.hasSubChunk() ) {
            _Reader3dsChunk chunk = percentageChunk.nextSubChunk();
            if ( chunk.id == _Reader3dsChunk.ID_PERCENTAGE ) {
                percentage = chunk.readWord();
            }
        }
        return percentage;
    }

    private static String readMapFilename(_Reader3dsChunk mapChunk)
        throws Exception
    {
        String filename = null;

        while ( mapChunk.hasSubChunk() ) {
            _Reader3dsChunk chunk = mapChunk.nextSubChunk();
            if ( chunk.id == _Reader3dsChunk.ID_MATERIAL_MAP_FILENAME ) {
                filename = chunk.readString();
            }
        }
        return filename;
    }
}
