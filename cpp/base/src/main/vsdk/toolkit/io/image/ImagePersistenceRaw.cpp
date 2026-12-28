#include "vsdk/toolkit/io/image/ImagePersistenceRaw.h"

#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/ImageOperations.h"

Image *
ImagePersistenceRaw::importImage(PersistenceElement &element, const java::String &name, int width, int height,
                                 int bytesPerPixel)
{
    const long largestSize = 0x7fffffffL;
    // In floating point, as the product can be too large for a whole number
    const bool possible = width > 0 && height > 0 && bytesPerPixel >= 1 && bytesPerPixel <= 4 &&
        static_cast<double>(width) * height * bytesPerPixel <= static_cast<double>(largestSize);
    const long expected = possible ? static_cast<long>(width) * height * bytesPerPixel : -1;
    long size = 0;
    /// OWN: returned to the caller, or deleted here when it can not be read.
    Image *image = nullptr;
    if ( possible && element.length(&size) == PERSISTENCE_OK && size == expected ) {
        image = ImageOperations::createImage(bytesPerPixel, width, height);
        /// BORROW: array of the image; never deleted here.
        unsigned char *const pixelsRef = reinterpret_cast<unsigned char *>(image->getRawImageDirectBuffer());
        if ( element.readBytes(pixelsRef, 0, static_cast<int>(expected)) != PERSISTENCE_OK ) {
            delete image;
            image = nullptr;
        }
    }
    if ( image == nullptr ) {
        Logger::reportMessage("ImagePersistenceRaw", Logger::ERROR, "importImage",
            java::String::format("It is not an image of %d x %d pixels of %d bytes: ", width, height, bytesPerPixel) +
                name);
        return nullptr;
    }
    if ( !image->isRawImageFromTop() ) {
        ImageOperations::reverseRows(*image);
    }
    return image;
}

Image *
ImagePersistenceRaw::importImage(const java::File &file, int width, int height, int bytesPerPixel)
{
    /// OWN: deleted here.
    PersistenceElement *element =
        FilePersistenceElement::open(file.getPath().c_str(), FilePersistenceElement::OPEN_READ);
    if ( element == nullptr ) {
        Logger::reportMessage("ImagePersistenceRaw", Logger::ERROR, "importImage",
            java::String("Can not open ") + file.getPath());
        return nullptr;
    }
    /// OWN: returned to the caller.
    Image *image = importImage(*element, file.getPath(), width, height, bytesPerPixel);
    delete element;
    return image;
}
