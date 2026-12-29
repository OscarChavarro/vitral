#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/util/zip/Inflater.h"

#ifdef VITRAL_WITH_ZLIB

#include <zlib.h>

#include "java/lang/Error.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/util/zip/DataFormatException.h"

namespace java {

static String
messageOf(const z_stream &stream) {
    return stream.msg != Z_NULL ? String(stream.msg) : String();
}

/// OWN (return): new object; the caller deletes it, after `inflateEnd`.
static z_stream *
createStream(bool nowrap) {
    z_stream *stream = new z_stream;
    stream->zalloc = Z_NULL;
    stream->zfree = Z_NULL;
    stream->opaque = Z_NULL;
    stream->next_in = Z_NULL;
    stream->avail_in = 0;
    stream->msg = Z_NULL;
    // zlib does not change it without its header
    stream->adler = 0;
    // Negative window bits: the data alone
    const int status = inflateInit2(stream, nowrap ? -MAX_WBITS : MAX_WBITS);
    if ( status != Z_OK ) {
        delete stream;
        if ( status == Z_MEM_ERROR ) {
            throw OutOfMemoryError();
        }
        throw Error("zlib can not start");
    }
    return stream;
}

Inflater::Inflater() :
    stream(createStream(false)), inputArrayRef(nullptr), inputBufferRef(nullptr), inputPosition(0), inputLimit(0),
    ended(false), dictionaryNeeded(false), bytesRead(0), bytesWritten(0)
{
}

Inflater::Inflater(bool nowrap) :
    stream(createStream(nowrap)), inputArrayRef(nullptr), inputBufferRef(nullptr), inputPosition(0), inputLimit(0),
    ended(false), dictionaryNeeded(false), bytesRead(0), bytesWritten(0)
{
}

void
Inflater::setDictionary(const unsigned char *dictionaryRef, int offset, int length) {
    if ( dictionaryRef == nullptr ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw ArrayIndexOutOfBoundsException();
    }
    ensureOpen();
    const int status = inflateSetDictionary(stream, dictionaryRef + offset, static_cast<uInt>(length));
    if ( status == Z_MEM_ERROR ) {
        throw OutOfMemoryError();
    }
    if ( status != Z_OK ) {
        throw IllegalArgumentException(messageOf(*stream));
    }
    dictionaryNeeded = false;
}

int
Inflater::inflate(unsigned char *outputRef, int offset, int length) {
    if ( outputRef == nullptr ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw ArrayIndexOutOfBoundsException();
    }
    ensureOpen();
    // zlib only reads the input, but its type does not always say so
    unsigned char none = 0;
    const int available = getRemaining();
    const unsigned char *nextRef = &none;
    if ( available > 0 ) {
        nextRef = inputBufferRef != nullptr ? inputBufferRef->array() + inputBufferRef->position()
                                            : inputArrayRef + inputPosition;
    }
    stream->next_in = const_cast<Bytef *>(nextRef);
    stream->avail_in = static_cast<uInt>(available);
    stream->next_out = outputRef + offset;
    stream->avail_out = static_cast<uInt>(length);
    const int status = ::inflate(stream, Z_NO_FLUSH);
    const int written = length - static_cast<int>(stream->avail_out);
    // Also of damaged data, as in Java
    advanceInput(available - static_cast<int>(stream->avail_in));
    bytesWritten += written;
    stream->next_in = Z_NULL;
    stream->avail_in = 0;
    switch ( status ) {
      case Z_STREAM_END:
        ended = true;
        break;
      case Z_NEED_DICT:
        dictionaryNeeded = true;
        break;
      case Z_OK:
      case Z_BUF_ERROR:
        break;
      case Z_DATA_ERROR:
        throw DataFormatException(messageOf(*stream));
      case Z_MEM_ERROR:
        throw OutOfMemoryError();
      default:
        throw Error(messageOf(*stream));
    }
    return written;
}

int
Inflater::getAdler() const {
    ensureOpen();
    return static_cast<int>(static_cast<unsigned int>(stream->adler));
}

void
Inflater::reset() {
    ensureOpen();
    if ( inflateReset(stream) != Z_OK ) {
        throw Error("zlib can not start again");
    }
    inputArrayRef = nullptr;
    inputBufferRef = nullptr;
    inputPosition = 0;
    inputLimit = 0;
    ended = false;
    dictionaryNeeded = false;
    bytesRead = 0;
    bytesWritten = 0;
}

void
Inflater::end() {
    if ( stream != nullptr ) {
        inflateEnd(stream);
        delete stream;
        stream = nullptr;
    }
    inputArrayRef = nullptr;
    inputBufferRef = nullptr;
    inputPosition = 0;
    inputLimit = 0;
}

#else

#include "java/lang/UnsupportedOperationException.h"

namespace java {

static const char *const WITHOUT_ZLIB = "Vitral was built without zlib";

Inflater::Inflater() :
    stream(nullptr), inputArrayRef(nullptr), inputBufferRef(nullptr), inputPosition(0), inputLimit(0), ended(false),
    dictionaryNeeded(false), bytesRead(0), bytesWritten(0)
{
    throw UnsupportedOperationException(WITHOUT_ZLIB);
}

Inflater::Inflater(bool) :
    stream(nullptr), inputArrayRef(nullptr), inputBufferRef(nullptr), inputPosition(0), inputLimit(0), ended(false),
    dictionaryNeeded(false), bytesRead(0), bytesWritten(0)
{
    throw UnsupportedOperationException(WITHOUT_ZLIB);
}

void
Inflater::setDictionary(const unsigned char *, int, int) {
}

int
Inflater::inflate(unsigned char *, int, int) {
    return 0;
}

int
Inflater::getAdler() const {
    return 0;
}

void
Inflater::reset() {
}

void
Inflater::end() {
}

#endif

Inflater::~Inflater() {
    end();
}

void
Inflater::ensureOpen() const {
    if ( stream == nullptr ) {
        throw NullPointerException("Inflater has been closed");
    }
}

void
Inflater::advanceInput(int count) {
    if ( inputBufferRef != nullptr ) {
        inputBufferRef->position(inputBufferRef->position() + count);
    }
    else {
        inputPosition += count;
    }
    bytesRead += count;
}

void
Inflater::setInput(const unsigned char *inputRef, int offset, int length) {
    if ( inputRef == nullptr ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw ArrayIndexOutOfBoundsException();
    }
    inputBufferRef = nullptr;
    inputArrayRef = inputRef;
    inputPosition = offset;
    inputLimit = offset + length;
}

void
Inflater::setInput(const unsigned char *inputRef, int length) {
    setInput(inputRef, 0, length);
}

void
Inflater::setInput(ByteBuffer *inputRef) {
    if ( inputRef == nullptr ) {
        throw NullPointerException();
    }
    inputBufferRef = inputRef;
    inputArrayRef = nullptr;
}

void
Inflater::setDictionary(const unsigned char *dictionaryRef, int length) {
    setDictionary(dictionaryRef, 0, length);
}

void
Inflater::setDictionary(ByteBuffer &dictionary) {
    setDictionary(dictionary.array(), dictionary.position(), dictionary.remaining());
    dictionary.position(dictionary.limit());
}

int
Inflater::getRemaining() const {
    return inputBufferRef != nullptr ? inputBufferRef->remaining() : inputLimit - inputPosition;
}

bool
Inflater::needsInput() const {
    return getRemaining() == 0;
}

bool
Inflater::needsDictionary() const {
    return dictionaryNeeded;
}

bool
Inflater::finished() const {
    return ended;
}

int
Inflater::inflate(unsigned char *outputRef, int length) {
    return inflate(outputRef, 0, length);
}

int
Inflater::inflate(ByteBuffer &output) {
    const long long before = bytesWritten;
    const int start = output.position();
    try {
        inflate(output.array(), start, output.remaining());
    }
    catch ( ... ) {
        // The bytes before the damaged ones are given
        output.position(start + static_cast<int>(bytesWritten - before));
        throw;
    }
    const int written = static_cast<int>(bytesWritten - before);
    output.position(start + written);
    return written;
}

int
Inflater::getTotalIn() const {
    return static_cast<int>(getBytesRead());
}

long long
Inflater::getBytesRead() const {
    ensureOpen();
    return bytesRead;
}

int
Inflater::getTotalOut() const {
    return static_cast<int>(getBytesWritten());
}

long long
Inflater::getBytesWritten() const {
    ensureOpen();
    return bytesWritten;
}

}
