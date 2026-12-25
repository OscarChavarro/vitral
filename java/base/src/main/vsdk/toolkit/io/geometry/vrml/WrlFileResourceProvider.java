package vsdk.toolkit.io.geometry.vrml;

import java.io.File;
import java.io.IOException;
import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.io.GzipPersistenceElement;
import vsdk.toolkit.io.PersistenceElement;
import vsdk.toolkit.io.image.ImagePersistence;
import vsdk.toolkit.media.image.Image;

/**
The resources of a VRML document from local files: a URL is a path, with
or without "file:", a file compressed with gzip is inflated by
`GzipPersistenceElement`, and images are decoded by `ImagePersistence`
(with the formats it has helpers for). URLs of other schemes ("http:",
"urn:") give nothing.
*/
public class WrlFileResourceProvider extends WrlResourceProvider {
    /// OWN (return): new element, or null when it can not be had; the caller holds it.
    @Override
    public PersistenceElement open(String url)
    {
        String path = pathOf(url);
        if ( path.isEmpty() ) {
            return null;
        }
        /// OWN: handed to `compressed`, returned to the caller.
        FilePersistenceElement file;
        try {
            file = new FilePersistenceElement(new File(path),
                FilePersistenceElement.Mode.READ);
        }
        catch ( IOException e ) {
            return null;
        }
        if ( !GzipPersistenceElement.startsWithGzipMagic(file) ) {
            return file;
        }
        return GzipPersistenceElement.of(file);
    }

    /// OWN (return): new image, or null when it can not be had; the caller holds it.
    @Override
    public Image readImage(String url)
    {
        String path = pathOf(url);
        if ( path.isEmpty() || !new File(path).exists() ) {
            return null;
        }
        try {
            return ImagePersistence.importRGBA(new File(path));
        }
        catch ( Exception e ) {
            return null;
        }
    }

    /**
    The local path of a URL, without "file:" or "file://"; an empty text for another scheme
    */
    public static String pathOf(String url)
    {
        if ( url.startsWith("file://") ) {
            return url.substring(7);
        }
        if ( url.startsWith("file:") ) {
            return url.substring(5);
        }
        // A scheme is two or more letters before ':'; one letter is a drive (C:)
        int colon = url.indexOf(':');
        if ( colon > 1 ) {
            boolean scheme = true;
            for ( int i = 0; i < colon && scheme; i++ ) {
                char c = url.charAt(i);
                scheme = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (i > 0 && ((c >= '0' && c <= '9') ||
                    c == '+' || c == '-' || c == '.'));
            }
            if ( scheme ) {
                return "";
            }
        }
        return url;
    }
}
