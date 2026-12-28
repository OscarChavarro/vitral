#include "java/util/Collections.h"
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "java/io/BufferedInputStream.h"
#include "java/io/BufferedOutputStream.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileNotFoundException.h"
#include "java/io/FileOutputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/palette/GrayScalePalette.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/io/image/ImagePersistenceGif.h"
#include "vsdk/toolkit/io/image/ImagePersistenceRgbe.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/image/RGBImageFloatUncompressed.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
/// BORROW: `dataRef`: valid during the call; never deleted here.
int readIntLE(const unsigned char* dataRef, int offset) {
    return (dataRef[offset] & 0xFF) |
           ((dataRef[offset + 1] & 0xFF) << 8) |
           ((dataRef[offset + 2] & 0xFF) << 16) |
           ((dataRef[offset + 3] & 0xFF) << 24);
}

/// BORROW: `fourCCRef`: valid during the call; never deleted here.
int ddsFourCCToCompressionFormat(const char fourCCRef[5]) {
    if (std::strncmp(fourCCRef, "DXT1", 4) == 0) {
        return RGBAImageCompressed::COMPRESSION_DXT1;
    }
    if (std::strncmp(fourCCRef, "DXT3", 4) == 0) {
        return RGBAImageCompressed::COMPRESSION_DXT3;
    }
    if (std::strncmp(fourCCRef, "DXT5", 4) == 0) {
        return RGBAImageCompressed::COMPRESSION_DXT5;
    }
    return RGBAImageCompressed::COMPRESSION_UNKNOWN;
}

/// BORROW: `pRef`: valid during the call; never deleted here.
unsigned short readU16BE(const unsigned char* pRef) {
    return (unsigned short)((pRef[0] << 8) | pRef[1]);
}

/// BORROW: `pRef`: valid during the call; never deleted here.
unsigned int readU32BE(const unsigned char* pRef) {
    return ((unsigned int)pRef[0] << 24) |
           ((unsigned int)pRef[1] << 16) |
           ((unsigned int)pRef[2] << 8) |
           ((unsigned int)pRef[3]);
}

/// OWN (return): new object; the caller deletes it.
IndexedColorImageUncompressed* importSgiIndexed(const java::File& inImageFd)
{
    java::String filePath = inImageFd.getPath();
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fRef = std::fopen(filePath.c_str(), "rb");
    if (fRef == nullptr) return nullptr;

    unsigned char header[512];
    if (std::fread(header, 1, sizeof(header), fRef) != sizeof(header)) {
        std::fclose(fRef);
        return nullptr;
    }

    const unsigned short magic = readU16BE(&header[0]);
    const unsigned char storageFormat = header[2];
    const unsigned char bytesPerChannel = header[3];
    const unsigned short dimensions = readU16BE(&header[4]);
    const unsigned short xSize = readU16BE(&header[6]);
    const unsigned short ySize = readU16BE(&header[8]);
    const unsigned short channels = readU16BE(&header[10]);
    const unsigned int colormapId = readU32BE(&header[104]);

    if (magic != 474 || storageFormat != 0x01 || bytesPerChannel != 1 ||
        dimensions < 2 || channels != 1 || colormapId != 0 || xSize == 0 || ySize == 0) {
        std::fclose(fRef);
        return nullptr;
    }

    const int tables = (int)ySize * (int)channels;
    java::ArrayList<unsigned int> starts;
    starts.ensureCapacity((long int)tables);
    for (long int i = 0; i < (long int)tables; i++) starts.add(0u);
    java::ArrayList<unsigned int> lengths;
    lengths.ensureCapacity((long int)tables);
    for (long int i = 0; i < (long int)tables; i++) lengths.add(0u);
    java::ArrayList<unsigned char> tmp;
    tmp.ensureCapacity((long int)tables * 4);
    for (long int i = 0; i < (long int)tables * 4; i++) tmp.add(0u);
    if (std::fread(ArrayListStorage::data(tmp), 1, (size_t)tmp.size(), fRef) != (size_t)tmp.size()) {
        std::fclose(fRef);
        return nullptr;
    }
    for (int i = 0; i < tables; i++) starts.get((long int)i) = readU32BE(&tmp.get((long int)i * 4));
    if (std::fread(ArrayListStorage::data(tmp), 1, (size_t)tmp.size(), fRef) != (size_t)tmp.size()) {
        std::fclose(fRef);
        return nullptr;
    }
    for (int i = 0; i < tables; i++) lengths.get((long int)i) = readU32BE(&tmp.get((long int)i * 4));

    /// OWN: deleted in this function, returned to the caller.
    IndexedColorImageUncompressed* img = new IndexedColorImageUncompressed(new GrayScalePalette());
    if (!img->init((int)xSize, (int)ySize)) {
        delete img;
        std::fclose(fRef);
        return nullptr;
    }

    for (int y = 0; y < (int)ySize; y++) {
        const unsigned int start = starts.get((long int)y);
        const unsigned int length = lengths.get((long int)y);
        if (length == 0) continue;
        if (std::fseek(fRef, (long)start, SEEK_SET) != 0) continue;
        java::ArrayList<unsigned char> line;
        line.ensureCapacity((long int)length);
        for (long int li = 0; li < (long int)length; li++) line.add(0u);
        if (std::fread(ArrayListStorage::data(line), 1, length, fRef) != length) continue;

        int x = 0;
        for (unsigned int pos = 0; pos < length && x < (int)xSize; pos++) {
            bool literal = (line.get((long int)pos) & 0x80) != 0;
            int count = (line.get((long int)pos) & 0x7F);
            if (count == 0) break;

            if (literal) {
                for (int i = 0; i < count && x < (int)xSize; i++) {
                    pos++;
                    if (pos >= length) break;
                    img->putPixel(x, (int)ySize - y - 1, (char)line.get((long int)pos));
                    x++;
                }
            }
            else {
                pos++;
                if (pos >= length) break;
                char v = (char)line.get((long int)pos);
                for (int i = 0; i < count && x < (int)xSize; i++) {
                    img->putPixel(x, (int)ySize - y - 1, v);
                    x++;
                }
            }
        }
    }

    std::fclose(fRef);
    return img;
}

/// OWN (return): new object; the caller deletes it.
RGBAImageCompressed* importDDSCompressed(const java::File& inImageFd) {
    java::String filePath = inImageFd.getPath();
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fRef = std::fopen(filePath.c_str(), "rb");
    if (fRef == nullptr) {
        std::fprintf(stderr, "Error: could not open DDS file \"%s\"\\n", filePath.c_str());
        return nullptr;
    }

    std::fseek(fRef, 0, SEEK_END);
    long fileSize = std::ftell(fRef);
    std::fseek(fRef, 0, SEEK_SET);
    if (fileSize < 128) {
        std::fclose(fRef);
        std::fprintf(stderr, "Error: DDS file too short\\n");
        return nullptr;
    }

    java::ArrayList<unsigned char> fileData;
    fileData.ensureCapacity((long int)fileSize);
    for (long int i = 0; i < (long int)fileSize; i++) fileData.add(0u);
    size_t readCount = std::fread(ArrayListStorage::data(fileData), 1, (size_t)fileData.size(), fRef);
    std::fclose(fRef);
    if (readCount != (size_t)fileData.size()) {
        std::fprintf(stderr, "Error: could not read complete DDS file\\n");
        return nullptr;
    }

    if (fileData.get(0) != 'D' || fileData.get(1) != 'D' ||
        fileData.get(2) != 'S' || fileData.get(3) != (unsigned char)' ') {
        std::fprintf(stderr, "Error: DDS signature not recognized\\n");
        return nullptr;
    }

    int headerSize = readIntLE(ArrayListStorage::data(fileData), 4);
    if (headerSize != 124) {
        std::fprintf(stderr, "Error: DDS header size not recognized\\n");
        return nullptr;
    }

    int height = readIntLE(ArrayListStorage::data(fileData), 12);
    int width = readIntLE(ArrayListStorage::data(fileData), 16);
    int pixelFormatFlags = readIntLE(ArrayListStorage::data(fileData), 80);
    char fourCC[5] = {0, 0, 0, 0, 0};
    std::memcpy(fourCC, ArrayListStorage::data(fileData) + 84, 4);

    if ((pixelFormatFlags & 0x04) == 0) {
        std::fprintf(stderr, "Error: DDS file does not use a FourCC compressed format\\n");
        return nullptr;
    }

    int compressionFormat = ddsFourCCToCompressionFormat(fourCC);
    if (compressionFormat == RGBAImageCompressed::COMPRESSION_UNKNOWN) {
        std::fprintf(stderr, "Error: DDS compressed format not supported: %.4s\\n", fourCC);
        return nullptr;
    }

    int dataOffset = 128;
    int dataSize = static_cast<int>(fileData.size()) - dataOffset;
    if (dataSize <= 0) {
        std::fprintf(stderr, "Error: DDS has no payload data\\n");
        return nullptr;
    }

    /// OWN: deleted in this function, returned to the caller.
    RGBAImageCompressed* image = new RGBAImageCompressed();
    if (!image->initCompressed(width, height, compressionFormat,
                               reinterpret_cast<char*>(ArrayListStorage::data(fileData) + dataOffset),
                               dataSize)) {
        delete image;
        std::fprintf(stderr, "Error: could not initialize compressed DDS image\\n");
        return nullptr;
    }

    return image;
}

#ifdef VITRAL_WITH_JPEG
#include <jpeglib.h>
#endif

#ifdef VITRAL_WITH_PNG
#include <png.h>
#endif

bool ImagePersistence::isTextComment(const java::String& line) {
    if (line.isEmpty()) {
        return false;
    }

    // The leading spaces and tabs are skipped
    int i = 0;
    while (i < line.length() &&
           (line.charAt(i) == ' ' || line.charAt(i) == '\t')) {
        i++;
    }

    return i < line.length() && line.charAt(i) == '#';
}

java::String* ImagePersistence::extractExtensionFromFile(const java::File& fd) {
    java::String path = fd.getName();
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* pathStrRef = path.c_str();

    /// BORROW: result of `strrchr`; valid in this function; never deleted here.
    const char* lastDotRef = strrchr(pathStrRef, '.');
    if (lastDotRef != nullptr && lastDotRef != pathStrRef) {
        /// OWN: deleted in this function.
        java::String* ext = new java::String(lastDotRef + 1);
        char extBuffer[256];
        strcpy(extBuffer, ext->c_str());
        for (int i = 0; i < (int)strlen(extBuffer); i++) {
            extBuffer[i] = tolower(extBuffer[i]);
        }
        delete ext;
        /// OWN: returned to the caller.
        java::String* result = new java::String(extBuffer);
        return result;
    }
    return new java::String("");
}

RGBImageUncompressed* ImagePersistence::importRGB(const java::File& inImageFd) {
    /// OWN: deleted in this function.
    java::String* type = extractExtensionFromFile(inImageFd);
    /// OWN: deleted in this function, returned to the caller.
    RGBImageUncompressed* retImage = nullptr;

    ImagePersistenceTarga targa;
    if (targa.rgbFormatSupported(*type)) {
        delete type;
        return targa.importRGB(inImageFd);
    }

    ImagePersistenceGif gif;
    if (gif.rgbFormatSupported(*type)) {
        delete type;
        return gif.importRGB(inImageFd);
    }

#ifdef VITRAL_WITH_JPEG
    if (type->equals("jpg") || type->equals("jpeg")) {
        java::String nameStr = inImageFd.getPath();
        /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
        const char* filenameRef = nameStr.c_str();
        /// BORROW: result of `fopen`; valid in this function; never deleted here.
        FILE* infileRef = fopen(filenameRef, "rb");
        if (infileRef == nullptr) {
            fprintf(stderr, "Cannot open JPEG file: %s\n", filenameRef);
            delete type;
            return new RGBImageUncompressed();
        }

        struct jpeg_decompress_struct cinfo;
        struct jpeg_error_mgr jerr;
        cinfo.err = jpeg_std_error(&jerr);
        jpeg_create_decompress(&cinfo);
        jpeg_stdio_src(&cinfo, infileRef);
        jpeg_read_header(&cinfo, TRUE);

        cinfo.out_color_space = JCS_RGB;
        jpeg_start_decompress(&cinfo);

        int xSize = (int)cinfo.output_width;
        int ySize = (int)cinfo.output_height;
        int channels = (int)cinfo.output_components;

        retImage = new RGBImageUncompressed();
        if (!retImage->initNoFill(xSize, ySize)) {
            fprintf(stderr, "Failed to allocate image memory for JPEG\n");
            jpeg_destroy_decompress(&cinfo);
            fclose(infileRef);
            delete retImage;
            delete type;
            return new RGBImageUncompressed();
        }

        /// OWN: deleted in this function.
        unsigned char* rowBuffer = new unsigned char[xSize * channels];
        for (int y = 0; y < ySize; y++) {
            /// BORROW: the buffer of a row of this function; valid in this loop; never deleted
            /// through it.
            JSAMPROW rowPtrRef = rowBuffer;
            jpeg_read_scanlines(&cinfo, &rowPtrRef, 1);
            for (int x = 0; x < xSize; x++) {
                unsigned char r = rowBuffer[x * channels + 0];
                unsigned char g = (channels >= 3) ? rowBuffer[x * channels + 1] : r;
                unsigned char b = (channels >= 3) ? rowBuffer[x * channels + 2] : r;
                retImage->putPixel(x, y, (char)r, (char)g, (char)b);
            }
        }
        delete[] rowBuffer;

        jpeg_finish_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        fclose(infileRef);

        delete type;
        return retImage;
    }
#endif

#ifdef VITRAL_WITH_PNG
    if (type->equals("png")) {
        java::String pngNameStr = inImageFd.getPath();
        /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
        const char* filenameRef = pngNameStr.c_str();
        /// BORROW: result of `fopen`; valid in this function; never deleted here.
        FILE* fpRef = std::fopen(filenameRef, "rb");
        if (fpRef == nullptr) {
            delete type;
            return new RGBImageUncompressed();
        }

        /// BORROW: result of `png_create_read_struct`; valid in this function; never deleted here.
        png_structp png_ptrRef = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
        if (!png_ptrRef) {
            std::fclose(fpRef);
            delete type;
            return new RGBImageUncompressed();
        }
        /// BORROW: result of `png_create_info_struct`; valid in this function; never deleted here.
        png_infop info_ptrRef = png_create_info_struct(png_ptrRef);
        if (!info_ptrRef) {
            png_destroy_read_struct(&png_ptrRef, nullptr, nullptr);
            std::fclose(fpRef);
            delete type;
            return new RGBImageUncompressed();
        }

        if (setjmp(png_jmpbuf(png_ptrRef))) {
            png_destroy_read_struct(&png_ptrRef, &info_ptrRef, nullptr);
            std::fclose(fpRef);
            delete type;
            return new RGBImageUncompressed();
        }

        png_init_io(png_ptrRef, fpRef);
        png_read_info(png_ptrRef, info_ptrRef);

        int width = (int)png_get_image_width(png_ptrRef, info_ptrRef);
        int height = (int)png_get_image_height(png_ptrRef, info_ptrRef);
        int color_type = png_get_color_type(png_ptrRef, info_ptrRef);
        int bit_depth = png_get_bit_depth(png_ptrRef, info_ptrRef);

        if (bit_depth == 16) png_set_strip_16(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png_ptrRef);
        if (png_get_valid(png_ptrRef, info_ptrRef, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_RGB_ALPHA || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_strip_alpha(png_ptrRef);

        png_read_update_info(png_ptrRef, info_ptrRef);

        java::ArrayList<unsigned char> pixels;
        pixels.ensureCapacity((long int)width * (long int)height * 3);
        for (long int i = 0; i < (long int)width * (long int)height * 3; i++) pixels.add(0u);
        java::ArrayList<png_bytep> row_ptrs;
        row_ptrs.ensureCapacity((long int)height);
        for (long int i = 0; i < (long int)height; i++) row_ptrs.add(nullptr);
        for (int y = 0; y < height; y++) {
            row_ptrs.get((long int)y) = reinterpret_cast<png_bytep>(&pixels.get((long int)y * (long int)width * 3));
        }
        png_read_image(png_ptrRef, ArrayListStorage::data(row_ptrs));

        png_destroy_read_struct(&png_ptrRef, &info_ptrRef, nullptr);
        std::fclose(fpRef);

        retImage = new RGBImageUncompressed();
        if (!retImage->initNoFill(width, height)) {
            delete retImage;
            delete type;
            return new RGBImageUncompressed();
        }

        long int pos = 0;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                retImage->putPixel(x, y,
                    (char)pixels.get(pos + 0),
                    (char)pixels.get(pos + 1),
                    (char)pixels.get(pos + 2));
                pos += 3;
            }
        }

        delete type;
        return retImage;
    }
#endif

    if (type->equals("ppm")) {
        java::String ppmNameStr = inImageFd.getPath();
        if (inImageFd.isDirectory() || !inImageFd.canRead()) {
            delete type;
            return new RGBImageUncompressed();
        }
        java::FileInputStream fis(ppmNameStr.c_str());
        java::BufferedInputStream bis(&fis);

        bool exit = false;
        /// OWN: deleted in this function.
        char* lineStr = nullptr;
        int stage = 1;
        int xSize = 0, ySize = 0;
        int i = 0;

        do {
            if (lineStr != nullptr) {
                std::free(lineStr);
            }
            lineStr = FilePersistenceElement::readAsciiLine(bis);

            if (lineStr == nullptr) {
                break;
            }

            // The header ends before its last line: not a valid image
            if (lineStr[0] == '\0' && fis.available() == 0) {
                xSize = 0;
                break;
            }

            if (strcmp(lineStr, "255") == 0) {
                exit = true;
            }

            if (isTextComment(java::String(lineStr))) {
                continue;
            }

            switch (stage) {
                case 1:
                    if (strncmp(lineStr, "P6", 2) != 0) {
                        delete type;
                        std::free(lineStr);
                        fprintf(stderr, "Error reading internal PPM file subformat\n");
                        return new RGBImageUncompressed();
                    }
                    stage++;
                    break;

                case 2:
                    if (lineStr[0] == '#') {
                    } else {
                        char lineCopy[256];
                        strncpy(lineCopy, lineStr, sizeof(lineCopy) - 1);
                        lineCopy[sizeof(lineCopy) - 1] = '\0';

                        /// BORROW: result of `strtok`; valid in this function; never deleted here.
                        char* tokenRef = strtok(lineCopy, " \t");
                        if (tokenRef != nullptr) {
                            xSize = atoi(tokenRef);
                            tokenRef = strtok(nullptr, " \t");
                            if (tokenRef != nullptr) {
                                ySize = atoi(tokenRef);
                            }
                        }
                        stage++;
                    }
                    break;
            }
        } while (!exit);

        if (lineStr != nullptr) {
            std::free(lineStr);
        }

        if (xSize <= 0 || ySize <= 0) {
            fprintf(stderr, "Invalid image dimensions\n");
            delete type;
            return new RGBImageUncompressed();
        }

        retImage = new RGBImageUncompressed();
        if (!retImage->initNoFill(xSize, ySize)) {
            fprintf(stderr, "Failed to allocate image memory\n");
            delete retImage;
            delete type;
            return new RGBImageUncompressed();
        }

        // The rows of the file start at the top one (y = 0)
        /// OWN: deleted in this function.
        char* barr = new char[xSize * 3];
        for (i = 0; i < ySize; i++) {
            /// BORROW: the buffer of a row of this function, as unsigned bytes; valid in this loop;
            /// never deleted through it.
            unsigned char* ubarrRef = (unsigned char*)barr;
            FilePersistenceElement::readBytes(bis, ubarrRef, xSize * 3);
            for (int x = 0; x < xSize; x++) {
                retImage->putPixel(x, i, barr[x*3], barr[x*3+1], barr[x*3+2]);
            }
        }

        delete[] barr;

        delete type;
        return retImage;
    }

    delete type;
    return new RGBImageUncompressed();
}

IndexedColorImageUncompressed* ImagePersistence::importIndexedColor(const java::File& inImageFd)
{
    /// OWN: deleted in this function.
    java::String* type = extractExtensionFromFile(inImageFd);
    if (type->equals("bw") || type->equals("sgi")) {
        /// OWN: returned to the caller.
        IndexedColorImageUncompressed* sgi = importSgiIndexed(inImageFd);
        delete type;
        if (sgi != nullptr) {
            return sgi;
        }
        return new IndexedColorImageUncompressed(new GrayScalePalette());
    }
    delete type;

    /// OWN: deleted in this function.
    RGBImageUncompressed* rgb = importRGB(inImageFd);
    /// OWN: returned to the caller.
    IndexedColorImageUncompressed* indexed = new IndexedColorImageUncompressed();
    if (rgb == nullptr || rgb->getXSize() <= 0 || rgb->getYSize() <= 0) {
        if (rgb != nullptr) delete rgb;
        return indexed;
    }

    indexed->init(rgb->getXSize(), rgb->getYSize());
    for (int y = 0; y < rgb->getYSize(); y++) {
        for (int x = 0; x < rgb->getXSize(); x++) {
            /// OWN: deleted in this function.
            RGBPixel* p = rgb->getPixelRgb(x, y);
            if (p != nullptr) {
                int r = (unsigned char)p->getR();
                int g = (unsigned char)p->getG();
                int b = (unsigned char)p->getB();
                int luma = (299 * r + 587 * g + 114 * b) / 1000;
                indexed->putPixel(x, y, (char)luma);
                delete p;
            }
        }
    }

    delete rgb;
    return indexed;
}

RGBAImageUncompressed* ImagePersistence::importRGBA(const java::File& inImageFd) {
    {
        /// OWN: deleted in this function.
        java::String* type = extractExtensionFromFile(inImageFd);
        ImagePersistenceTarga targa;
        bool isTarga = targa.rgbaFormatSupported(*type);
        delete type;
        if (isTarga) {
            return targa.importRGBA(inImageFd);
        }
    }
    {
        /// OWN: deleted in this function.
        java::String* type = extractExtensionFromFile(inImageFd);
        ImagePersistenceGif gif;
        bool isGif = gif.rgbaFormatSupported(*type);
        delete type;
        if (isGif) {
            return gif.importRGBA(inImageFd);
        }
    }
#ifdef VITRAL_WITH_PNG
    /// OWN: deleted in this function.
    java::String* type = extractExtensionFromFile(inImageFd);
    bool isPng = type->equals("png");
    delete type;
    if (isPng) {
        java::String pngNameStr = inImageFd.getPath();
        /// BORROW: result of `fopen`; valid in this function; never deleted here.
        FILE* fpRef = std::fopen(pngNameStr.c_str(), "rb");
        if (!fpRef) {
            fprintf(stderr, "Cannot open PNG file: %s\n", pngNameStr.c_str());
            return nullptr;
        }
        /// BORROW: result of `png_create_read_struct`; valid in this function; never deleted here.
        png_structp png_ptrRef = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
        /// BORROW: result of `png_create_info_struct`; valid in this function; never deleted here.
        png_infop info_ptrRef = png_ptrRef ? png_create_info_struct(png_ptrRef) : nullptr;
        if (!png_ptrRef || !info_ptrRef) {
            png_destroy_read_struct(&png_ptrRef, nullptr, nullptr);
            std::fclose(fpRef);
            return nullptr;
        }
        if (setjmp(png_jmpbuf(png_ptrRef))) {
            png_destroy_read_struct(&png_ptrRef, &info_ptrRef, nullptr);
            std::fclose(fpRef);
            return nullptr;
        }
        png_init_io(png_ptrRef, fpRef);
        png_read_info(png_ptrRef, info_ptrRef);

        int width = (int)png_get_image_width(png_ptrRef, info_ptrRef);
        int height = (int)png_get_image_height(png_ptrRef, info_ptrRef);
        int color_type = png_get_color_type(png_ptrRef, info_ptrRef);
        int bit_depth = png_get_bit_depth(png_ptrRef, info_ptrRef);

        // Everything to 8 bits RGBA: files without alpha are opaque
        if (bit_depth == 16) png_set_strip_16(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png_ptrRef);
        if (png_get_valid(png_ptrRef, info_ptrRef, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_RGB || color_type == PNG_COLOR_TYPE_GRAY ||
            color_type == PNG_COLOR_TYPE_PALETTE) {
            png_set_filler(png_ptrRef, 0xFF, PNG_FILLER_AFTER);
        }
        png_read_update_info(png_ptrRef, info_ptrRef);

        java::ArrayList<unsigned char> pixels = java::Collections::nCopies<unsigned char>((size_t)width * (size_t)height * 4, (unsigned char)0);
        java::ArrayList<png_bytep> rows = java::Collections::nCopies<png_bytep>((size_t)height, nullptr);
        for (int y = 0; y < height; y++) {
            rows.get((size_t)y) = &pixels.get((size_t)y * (size_t)width * 4);
        }
        png_read_image(png_ptrRef, ArrayListStorage::data(rows));
        png_destroy_read_struct(&png_ptrRef, &info_ptrRef, nullptr);
        std::fclose(fpRef);

        /// OWN: deleted in this function, returned to the caller.
        RGBAImageUncompressed* retImage = new RGBAImageUncompressed();
        if (!retImage->init(width, height)) {
            delete retImage;
            return nullptr;
        }
        size_t pos = 0;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                retImage->putPixel(x, y, (char)pixels.get(pos), (char)pixels.get(pos + 1),
                                   (char)pixels.get(pos + 2), (char)pixels.get(pos + 3));
                pos += 4;
            }
        }
        return retImage;
    }
#endif

    // Formats without transparency: an opaque image
    /// OWN: deleted in this function.
    RGBImageUncompressed* rgb = importRGB(inImageFd);
    if (rgb == nullptr) {
        return nullptr;
    }
    /// OWN: returned to the caller.
    RGBAImageUncompressed* retImage = new RGBAImageUncompressed();
    retImage->init(rgb->getXSize(), rgb->getYSize());
    RGBPixel pixel;
    for (int y = 0; y < rgb->getYSize(); y++) {
        for (int x = 0; x < rgb->getXSize(); x++) {
            rgb->getPixelRgb(x, y, &pixel);
            retImage->putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB(), (char)255);
        }
    }
    delete rgb;
    return retImage;
}

Image* ImagePersistence::importImage(const java::File& inImageFd) {
    /// OWN: deleted in this function.
    java::String* type = extractExtensionFromFile(inImageFd);
    if (type->equals("dds")) {
        /// OWN: returned to the caller.
        RGBAImageCompressed* ddsImage = importDDSCompressed(inImageFd);
        delete type;
        return ddsImage;
    }
    ImagePersistenceTarga targa;
    const bool isTarga = targa.rgbFormatSupported(*type);
    delete type;
    return isTarga ? targa.importImage(inImageFd) : importRGB(inImageFd);
}

bool ImagePersistence::exportPPM(const java::File& fd, Image* imgRef) {
    if (imgRef == nullptr) {
        return false;
    }

    java::String ppmExportName = fd.getPath();
    try {
        java::FileOutputStream fos(ppmExportName.c_str());
        java::BufferedOutputStream writer(&fos);
        return exportPPM(writer, imgRef);
    }
    catch (const java::FileNotFoundException&) {
        return false;
    }
}

bool ImagePersistence::exportPPM(java::OutputStream& os, Image* imgRef) {
    if (imgRef == nullptr) {
        return false;
    }

    java::String line1("P6\n");
    java::String line2("# Image generated by VitralSDK (https://github.com/OscarChavarro/vitral)\n");

    char sizeStr[256];
    snprintf(sizeStr, sizeof(sizeStr), "%d %d\n", imgRef->getXSize(), imgRef->getYSize());
    java::String line3(sizeStr);

    java::String line4("255\n");

    // Use raw ASCII writes (without trailing NUL bytes) for valid PPM header text lines.
    FilePersistenceElement::writeBytes(
        os,
        reinterpret_cast<const unsigned char*>(line1.c_str()),
        static_cast<int>(std::strlen(line1.c_str())));
    FilePersistenceElement::writeBytes(
        os,
        reinterpret_cast<const unsigned char*>(line2.c_str()),
        static_cast<int>(std::strlen(line2.c_str())));
    FilePersistenceElement::writeBytes(
        os,
        reinterpret_cast<const unsigned char*>(line3.c_str()),
        static_cast<int>(std::strlen(line3.c_str())));
    FilePersistenceElement::writeBytes(
        os,
        reinterpret_cast<const unsigned char*>(line4.c_str()),
        static_cast<int>(std::strlen(line4.c_str())));

    // One row at a time, without allocating a pixel per sample
    const int xSize = imgRef->getXSize();
    /// OWN: deleted in this function.
    unsigned char* row = new unsigned char[xSize > 0 ? 3 * xSize : 1];
    RGBPixel pixel;
    for (int y = 0; y < imgRef->getYSize(); y++) {
        for (int x = 0; x < xSize; x++) {
            imgRef->getPixelRgb(x, y, &pixel);
            row[3 * x] = (unsigned char)pixel.getR();
            row[3 * x + 1] = (unsigned char)pixel.getG();
            row[3 * x + 2] = (unsigned char)pixel.getB();
        }
        FilePersistenceElement::writeBytes(os, row, 3 * xSize);
    }
    delete[] row;

    return true;
}

bool ImagePersistence::exportRGBE(const java::File& fd, const RGBImageFloatUncompressed* imgRef) {
    if (imgRef == nullptr) {
        return false;
    }

    java::String rgbeExportName = fd.getPath();
    try {
        java::FileOutputStream fos(rgbeExportName.c_str());
        java::BufferedOutputStream writer(&fos);
        return exportRGBE(writer, imgRef);
    }
    catch (const java::FileNotFoundException&) {
        return false;
    }
}

bool ImagePersistence::exportRGBE(java::OutputStream& os, const RGBImageFloatUncompressed* imgRef) {
    return ImagePersistenceRgbe::exportRgbe(os, imgRef);
}

RGBImageFloatUncompressed* ImagePersistence::importRGBE(const java::File& inImageFd) {
    java::String rgbeImportName = inImageFd.getPath();
    if (inImageFd.isDirectory() || !inImageFd.canRead()) {
        Logger::reportMessage("ImagePersistence", Logger::ERROR, "importRGBE",
            java::String("Cannot open RGBE file ") + rgbeImportName);
        return nullptr;
    }
    java::FileInputStream fis(rgbeImportName.c_str());
    java::BufferedInputStream reader(&fis);
    /// OWN: returned to the caller.
    RGBImageFloatUncompressed* image = ImagePersistenceRgbe::importRgbe(reader);
    if (image == nullptr) {
        Logger::reportMessage("ImagePersistence", Logger::ERROR, "importRGBE",
            java::String("Not a readable RGBE image: ") + rgbeImportName);
    }
    return image;
}

bool ImagePersistence::exportJPEG(const java::File& fd, Image* imgRef, int quality) {
#ifndef VITRAL_WITH_JPEG
    (void)fd;
    (void)imgRef;
    (void)quality;
    fprintf(stderr, "ERROR: ImagePersistence: JPEG support not compiled in.\n");
    fprintf(stderr, "       Recompile with -DWITH_JPEG=ON to enable JPEG support.\n");
    return false;
#else
    if (imgRef == nullptr) {
        return false;
    }

    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* outfileRef = nullptr;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);

    java::String jpegExportName = fd.getPath();
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* filenameRef = jpegExportName.c_str();
    if ((outfileRef = fopen(filenameRef, "wb")) == nullptr) {
        fprintf(stderr, "Cannot open file %s for writing\n", filenameRef);
        jpeg_destroy_compress(&cinfo);
        return false;
    }

    jpeg_stdio_dest(&cinfo, outfileRef);

    cinfo.image_width = imgRef->getXSize();
    cinfo.image_height = imgRef->getYSize();
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;

    jpeg_set_defaults(&cinfo);
    if (quality < 0) quality = 0;
    if (quality > 100) quality = 100;
    jpeg_set_quality(&cinfo, quality, TRUE);

    jpeg_start_compress(&cinfo, TRUE);

    /// BORROW: the buffer of a row of this function; valid in this loop; never deleted through it.
    JSAMPROW row_pointerRef;
    /// OWN: deleted in this function.
    unsigned char* row_buffer = new unsigned char[imgRef->getXSize() * 3];
    if (row_buffer == nullptr) {
        fprintf(stderr, "Failed to allocate row buffer\n");
        fclose(outfileRef);
        jpeg_destroy_compress(&cinfo);
        return false;
    }

    for (int y = 0; y < imgRef->getYSize(); y++) {
        for (int x = 0; x < imgRef->getXSize(); x++) {
            /// OWN: deleted in this function.
            RGBPixel* p = imgRef->getPixelRgb(x, y);
            if (p == nullptr) {
                fprintf(stderr, "Failed to get pixel at (%d, %d)\n", x, y);
                delete[] row_buffer;
                fclose(outfileRef);
                jpeg_destroy_compress(&cinfo);
                return false;
            }
            row_buffer[x * 3 + 0] = (unsigned char)p->getR();
            row_buffer[x * 3 + 1] = (unsigned char)p->getG();
            row_buffer[x * 3 + 2] = (unsigned char)p->getB();
            delete p;
        }
        row_pointerRef = row_buffer;
        jpeg_write_scanlines(&cinfo, &row_pointerRef, 1);
    }

    delete[] row_buffer;

    jpeg_finish_compress(&cinfo);
    fclose(outfileRef);
    jpeg_destroy_compress(&cinfo);

    return true;
#endif
}

bool ImagePersistence::isPngExportAvailable() {
#ifdef VITRAL_WITH_PNG
    return true;
#else
    return false;
#endif
}

#ifdef VITRAL_WITH_PNG
namespace {

const int PNG_MAXIMUM_COLORS = 256;

/// BORROW: `pngPtrRef`, `dataRef`: valid during the call; never deleted here.
void writePngData(png_structp pngPtrRef, png_bytep dataRef, png_size_t length) {
    /// BORROW: result of `png_get_io_ptr`; valid in this function; never deleted here.
    java::OutputStream* osRef = static_cast<java::OutputStream*>(png_get_io_ptr(pngPtrRef));
    FilePersistenceElement::writeBytes(*osRef, dataRef, static_cast<int>(length));
}

/// BORROW: `pngPtrRef`: valid during the call; never deleted here.
void flushPngData(png_structp pngPtrRef) {
    /// BORROW: result of `png_get_io_ptr`; valid in this function; never deleted here.
    java::OutputStream* osRef = static_cast<java::OutputStream*>(png_get_io_ptr(pngPtrRef));
    osRef->flush();
}

// The colors that an index of 8 bits can reach, and their count
/// BORROW: `colorTableRef`, `paletteRef`: valid during the call; never deleted here.
int readPngPalette(const RGBColorPalette* colorTableRef, png_color* paletteRef) {
    if (colorTableRef == nullptr) {
        return 0;
    }
    const int colors = colorTableRef->size() < PNG_MAXIMUM_COLORS ? colorTableRef->size() : PNG_MAXIMUM_COLORS;
    for (int i = 0; i < colors; i++) {
        /// OWN: deleted in this function.
        ColorRgb* color = colorTableRef->getColorAt(i);
        paletteRef[i].red = (png_byte)(int)(color->r() * 255.0 + 0.5);
        paletteRef[i].green = (png_byte)(int)(color->g() * 255.0 + 0.5);
        paletteRef[i].blue = (png_byte)(int)(color->b() * 255.0 + 0.5);
        delete color;
    }
    return colors;
}

// Writes img with 24 bits per pixel, or the indexes and the palette of
// indexed, which is then the same image, when it is not null
/// BORROW: `imgRef`, `indexedRef`: valid during the call; never deleted here.
bool writePng(java::OutputStream& os, Image* imgRef, IndexedColorImageUncompressed* indexedRef) {
    if (imgRef == nullptr || imgRef->getXSize() <= 0 || imgRef->getYSize() <= 0) {
        return false;
    }

    png_color palette[PNG_MAXIMUM_COLORS];
    const int colors = indexedRef != nullptr ? readPngPalette(indexedRef->getColorTable(), palette) : 0;
    if (indexedRef != nullptr && colors == 0) {
        return false;
    }

    /// BORROW: result of `png_create_write_struct`; valid in this function; never deleted here.
    png_structp png_ptrRef = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png_ptrRef) {
        return false;
    }

    /// BORROW: result of `png_create_info_struct`; valid in this function; never deleted here.
    png_infop info_ptrRef = png_create_info_struct(png_ptrRef);
    if (!info_ptrRef) {
        png_destroy_write_struct(&png_ptrRef, nullptr);
        return false;
    }

    // One row at a time, without allocating a pixel per sample
    const int xSize = imgRef->getXSize();
    /// OWN: deleted in this function.
    unsigned char* row = new unsigned char[(indexedRef != nullptr ? 1 : 3) * xSize];

    // libpng reports its errors by jumping back here
    if (setjmp(png_jmpbuf(png_ptrRef))) {
        delete[] row;
        png_destroy_write_struct(&png_ptrRef, &info_ptrRef);
        return false;
    }

    png_set_write_fn(png_ptrRef, &os, writePngData, flushPngData);

    png_set_IHDR(png_ptrRef, info_ptrRef,
                 imgRef->getXSize(), imgRef->getYSize(),
                 8, indexedRef != nullptr ? PNG_COLOR_TYPE_PALETTE : PNG_COLOR_TYPE_RGB,
                 PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);
    if (indexedRef != nullptr) {
        png_set_PLTE(png_ptrRef, info_ptrRef, palette, colors);
    }

    png_write_info(png_ptrRef, info_ptrRef);

    RGBPixel pixel;
    for (int y = 0; y < imgRef->getYSize(); y++) {
        for (int x = 0; x < xSize; x++) {
            if (indexedRef != nullptr) {
                // Indexes beyond the palette take its last color
                const int index = (unsigned char)indexedRef->getPixel(x, y);
                row[x] = (unsigned char)(index < colors ? index : colors - 1);
                continue;
            }
            imgRef->getPixelRgb(x, y, &pixel);
            row[x * 3 + 0] = (unsigned char)pixel.getR();
            row[x * 3 + 1] = (unsigned char)pixel.getG();
            row[x * 3 + 2] = (unsigned char)pixel.getB();
        }
        png_write_row(png_ptrRef, row);
    }

    png_write_end(png_ptrRef, nullptr);

    delete[] row;
    png_destroy_write_struct(&png_ptrRef, &info_ptrRef);

    return true;
}

/// BORROW: `imgRef`, `indexedRef`: valid during the call; never deleted here.
bool writePngFile(const java::File& fd, Image* imgRef, IndexedColorImageUncompressed* indexedRef) {
    if (imgRef == nullptr) {
        return false;
    }

    java::String pngExportName = fd.getPath();
    // As Java, a file that does not exist is created: only a directory or a
    // file that can not be opened are rejected
    try {
        java::FileOutputStream fos(pngExportName.c_str());
        java::BufferedOutputStream writer(&fos);
        return writePng(writer, imgRef, indexedRef);
    }
    catch (const java::FileNotFoundException&) {
        fprintf(stderr, "Cannot open file %s for writing\n", pngExportName.c_str());
        return false;
    }
}

}  // namespace
#else
namespace {

bool reportPngNotCompiled() {
    fprintf(stderr, "ERROR: ImagePersistence: PNG support not compiled in.\n");
    fprintf(stderr, "       Recompile with -DWITH_PNG=ON to enable PNG support.\n");
    return false;
}

}  // namespace
#endif

bool ImagePersistence::exportPNG(const java::File& fd, Image* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)fd;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePngFile(fd, imgRef, nullptr);
#endif
}

bool ImagePersistence::exportPNG(java::OutputStream& os, Image* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)os;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePng(os, imgRef, nullptr);
#endif
}

bool ImagePersistence::exportPNG_8bitIndexed(const java::File& fd, IndexedColorImageUncompressed* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)fd;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePngFile(fd, imgRef, imgRef);
#endif
}

bool ImagePersistence::exportPNG_8bitIndexed(java::OutputStream& os, IndexedColorImageUncompressed* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)os;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePng(os, imgRef, imgRef);
#endif
}
