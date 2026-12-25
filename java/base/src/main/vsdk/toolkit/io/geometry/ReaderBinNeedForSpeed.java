package vsdk.toolkit.io.geometry;

import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.ArrayList;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.RGBAImageUncompressed;
import vsdk.toolkit.media.image.RGBAPixel;

/**
Reader of the car geometry files (.bin) of Need for Speed Underground, a
format known only in part.

<p>The header gives the number of parts and two tables of identifiers. Each
part becomes a body (`_ReaderBinNeedForSpeedPart`). The textures of the
parts are images that `setTextures` gives by identifier; a texture that is
missing there becomes a 64x64 image of a color that
`classifyTextureColor` chooses.</p>
*/
public class ReaderBinNeedForSpeed extends FilePersistenceElement
{
    private static final long MAGIC_FILE_START = 0x00134002;
    private static final long MAGIC_PART_TABLE = 0x00134003;
    private static final long MAGIC_SECOND_TABLE = 0x00134004;
    private static final long MAGIC_PART = 0x00134011;
    private static final long HEADER_SIZE = 128;
    private static final int MISSING_TEXTURE_SIZE = 64;

    /// BORROW: images of the caller of `setTextures`; must outlive the next imports. Not protected
    /// between threads.
    private static ArrayList<RGBAImageUncompressed> images = null;
    private static ArrayList<Long> ids = null;

    /**
    Gives the textures of the next imports: an image for each identifier.
    @param labels the names of the textures, not used
    */
    public static void setTextures(ArrayList<RGBAImageUncompressed> images,
                                   ArrayList<Long> ids,
                                   ArrayList<String> labels)
    {
        ReaderBinNeedForSpeed.images = images;
        ReaderBinNeedForSpeed.ids = ids;
    }

    /**
    Color for a missing texture: some known textures get green, blue,
    yellow (as the body of the Peugeot) or cyan, and the others white.
    */
    public static RGBAPixel classifyTextureColor(long id)
    {
        RGBAPixel p = new RGBAPixel();
        byte max = (byte)0xFF;
        byte min = (byte)0x00;

        p.setR(max);
        p.setG(max);
        p.setB(max);
        p.setA(max);
        if ( id == 0x5DD503ADL ) {
            p.setR(min);
            p.setB(min);
        }
        else if ( id == 0x96D34D66L ) {
            p.setR(min);
            p.setG(min);
        }
        else if ( id == 0x18E440E0L || id == 0xA2BF8E18L ) {
            p.setB(min);
        }
        else if ( id == 0x71ABC1B9L ) {
            p.setR(min);
        }
        return p;
    }

    /** The image that `setTextures` gave for the identifier, or a color. */
    /// BORROW (return): element of `images`, or a new image when it is missing.
    static Image texture(long id)
    {
        int index = ids == null ? -1 : ids.indexOf(id);

        if ( index >= 0 ) {
            return images.get(index);
        }
        /// OWN: returned to the caller.
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(MISSING_TEXTURE_SIZE, MISSING_TEXTURE_SIZE);
        RGBAPixel color = classifyTextureColor(id);
        for ( int x = 0; x < image.getXSize(); x++ ) {
            for ( int y = 0; y < image.getYSize(); y++ ) {
                image.putPixel(x, y, color);
            }
        }
        return image;
    }

    /**
    Adds to the scene a body for each part of the file, up to the number in
    its header or to the end of the file.
    @throws IOException when the header or a part is not as expected
    */
    /// BORROW: `inoutSimpleSceneRef`: valid during the call.
    public static void
    importEnvironment(File inSceneFileFd, SimpleScene inoutSimpleSceneRef)
        throws Exception
    {
        try ( InputStream file = new BufferedInputStream(
                  new FileInputStream(inSceneFileFd)) ) {
            _ReaderBinNeedForSpeedStream in =
                new _ReaderBinNeedForSpeedStream(file);
            long numParts = readHeader(in);
            for ( long i = 0; i < numParts && in.skipUntil(MAGIC_PART); i++ ) {
                inoutSimpleSceneRef.getSimpleBodies().add(
                    _ReaderBinNeedForSpeedPart.read(in));
            }
        }
    }

    /** Reads the header and its tables, and gives the number of parts. */
    private static long readHeader(_ReaderBinNeedForSpeedStream in)
        throws IOException
    {
        // The key and size of the file chunk, and four unknown words
        in.skipWords(6);
        if ( in.readWord() != MAGIC_FILE_START ||
             in.readWord() != HEADER_SIZE ) {
            throw new IOException("Not a Need for Speed geometry file: " +
                "bad header");
        }
        in.skipWords(3);
        long numParts = in.readWord();

        if ( !in.skipUntil(MAGIC_PART_TABLE) ||
             in.readWord() / 8 != numParts ) {
            throw new IOException("Need for Speed part table does not " +
                "match the header");
        }
        for ( long i = 0; i < numParts; i++ ) {
            in.readWord();
            if ( in.readWord() != 0 ) {
                Logger.reportMessage(null, VSDK.WARNING,
                    "ReaderBinNeedForSpeed.readHeader",
                    "Wrong entry " + i + " in the part table");
            }
        }

        if ( in.readWord() != MAGIC_SECOND_TABLE ) {
            throw new IOException("Need for Speed file misses its second " +
                "table");
        }
        in.skipWords(2 * (in.readWord() / 8));
        return numParts;
    }
}
