#include "vsdk/toolkit/io/image/exr/_ExrLibraryReader.h"

#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

#ifdef VITRAL_WITH_OPENEXR

#include <exception>

#include <IexBaseExc.h>
#include <ImathBox.h>
#include <ImfIO.h>
#include <ImfRgba.h>
#include <ImfRgbaFile.h>
#include <OpenEXRConfig.h>

#if OPENEXR_VERSION_MAJOR >= 3
typedef uint64_t ExrPosition;
#else
typedef OPENEXR_IMF_NAMESPACE::Int64 ExrPosition;
#endif

/// The pixels of the library are written straight into the ones of the image
static_assert(sizeof(OPENEXR_IMF_NAMESPACE::Rgba) == RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL * sizeof(unsigned short),
    "The pixels of OpenEXR have only four components of 16 bits");

/**
Gives the library the bytes of an element, from the place where it is. The library expects exceptions.
*/
class ExrElementStream: public OPENEXR_IMF_NAMESPACE::IStream {
  private:
    /// BORROW: data of the caller; valid during the call that makes this object; never deleted
    /// here.
    PersistenceElement &element;
    long start;
    long size;
    bool cutShort;

  public:
    ExrElementStream(PersistenceElement &element, const char *nameRef):
        OPENEXR_IMF_NAMESPACE::IStream(nameRef),
        element(element),
        start(0),
        size(0),
        cutShort(false)
    {
        if ( element.position(&start) != PERSISTENCE_OK || element.length(&size) != PERSISTENCE_OK ) {
            throw IEX_NAMESPACE::InputExc("The size of the file is not known");
        }
    }

    bool read(char bytesRef[], int count) override
    {
        if ( element.readBytes(reinterpret_cast<unsigned char *>(bytesRef), 0, count) != PERSISTENCE_OK ) {
            cutShort = true;
            throw IEX_NAMESPACE::InputExc("The file is cut short");
        }
        long place = 0;
        return element.position(&place) == PERSISTENCE_OK && place < size;
    }

    /** @return true after a read past the end: OpenEXR 3 does not pass on that exception for the bytes of the pixels */
    bool isCutShort() const { return cutShort; }

    ExrPosition tellg() override
    {
        long place = 0;
        if ( element.position(&place) != PERSISTENCE_OK ) {
            throw IEX_NAMESPACE::InputExc("The place in the file is not known");
        }
        return static_cast<ExrPosition>(place - start);
    }

    void seekg(ExrPosition place) override
    {
        if ( place > static_cast<ExrPosition>(size - start) ||
            element.seek(start + static_cast<long>(place)) != PERSISTENCE_OK ) {
            throw IEX_NAMESPACE::InputExc("The file points out of itself");
        }
    }
};

bool
_ExrLibraryReader::isAvailable()
{
    return true;
}

RGBAImageHDRUncompressed *
_ExrLibraryReader::readImage(PersistenceElement &element, const java::String &name, java::String *reasonRef)
{
    /// OWN: returned to the caller, or deleted here when the library can not read it.
    RGBAImageHDRUncompressed *image = nullptr;
    try {
        ExrElementStream stream(element, name.c_str());
        OPENEXR_IMF_NAMESPACE::RgbaInputFile file(stream);
        const IMATH_NAMESPACE::Box2i window = file.dataWindow();
        const long width = static_cast<long>(window.max.x) - window.min.x + 1;
        const long height = static_cast<long>(window.max.y) - window.min.y + 1;
        if ( width < 1 || height < 1 || width > LARGEST_SIDE || height > LARGEST_SIDE ) {
            *reasonRef = java::String("Its size is not supported");
            return nullptr;
        }
        const int colors = OPENEXR_IMF_NAMESPACE::WRITE_RGB | OPENEXR_IMF_NAMESPACE::WRITE_YC;
        if ( (file.channels() & colors) == 0 ) {
            *reasonRef = java::String("It has no channels of colors");
            return nullptr;
        }
        image = new RGBAImageHDRUncompressed();
        image->allocate(static_cast<int>(width), static_cast<int>(height));
        // The library counts the pixels from the origin of the picture, which may be out of the image
        OPENEXR_IMF_NAMESPACE::Rgba *const pixelsRef =
            reinterpret_cast<OPENEXR_IMF_NAMESPACE::Rgba *>(image->getRawImageDirectBuffer());
        file.setFrameBuffer(pixelsRef - window.min.x - window.min.y * width, 1, static_cast<size_t>(width));
        file.readPixels(window.min.y, window.max.y);
        if ( stream.isCutShort() ) {
            throw IEX_NAMESPACE::InputExc("The file is cut short");
        }
        return image;
    } catch ( const std::exception &problem ) {
        *reasonRef = java::String(problem.what());
        delete image;
        return nullptr;
    }
}

#else

bool
_ExrLibraryReader::isAvailable()
{
    return false;
}

RGBAImageHDRUncompressed *
_ExrLibraryReader::readImage(PersistenceElement & /*element*/, const java::String & /*name*/, java::String *reasonRef)
{
    *reasonRef = java::String("Only the ones of 16 bits in rows, without compression or with PIZ, are read "
        "without the OpenEXR library (WITH_OPENEXR)");
    return nullptr;
}

#endif
