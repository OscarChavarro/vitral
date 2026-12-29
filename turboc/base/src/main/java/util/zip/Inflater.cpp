#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/NullPointerException.h"
#include "java/util/zip/Inflater.h"

#ifdef VITRAL_WITH_ZLIB

#include <zlib.h>

#include "java/lang/Error.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/OutOfMemoryError.h"
#include "java/util/zip/DataFormatException.h"

static String
messageOf(const z_stream &stream) {
    return String(stream.msg != Z_NULL ? stream.msg : "");
}

/// OWN (return): new object; the caller deletes it, after `inflateEnd`.
static z_stream *
createStream(BOOLEAN nowrap) {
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
    stream(createStream(FALSE)), inputArrayRef(NULL), inputBufferRef(NULL), inputPosition(0), inputLimit(0),
    ended(FALSE), dictionaryNeeded(FALSE), bytesRead(0), bytesWritten(0)
{
}

Inflater::Inflater(BOOLEAN nowrap) :
    stream(createStream(nowrap)), inputArrayRef(NULL), inputBufferRef(NULL), inputPosition(0), inputLimit(0),
    ended(FALSE), dictionaryNeeded(FALSE), bytesRead(0), bytesWritten(0)
{
}

void
Inflater::setDictionary(const unsigned char *dictionaryRef, int offset, int length) {
    if ( dictionaryRef == NULL ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw ArrayIndexOutOfBoundsException();
    }
    ensureOpen();
    const int status = inflateSetDictionary(stream, dictionaryRef + offset, ((uInt)(length)));
    if ( status == Z_MEM_ERROR ) {
        throw OutOfMemoryError();
    }
    if ( status != Z_OK ) {
        throw IllegalArgumentException(messageOf(*stream));
    }
    dictionaryNeeded = FALSE;
}

int
Inflater::inflate(unsigned char *outputRef, int offset, int length) {
    if ( outputRef == NULL ) {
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
        nextRef = inputBufferRef != NULL ? inputBufferRef->array() + inputBufferRef->position()
                                            : inputArrayRef + inputPosition;
    }
    stream->next_in = ((Bytef *)(nextRef));
    stream->avail_in = ((uInt)(available));
    stream->next_out = outputRef + offset;
    stream->avail_out = ((uInt)(length));
    const int status = ::inflate(stream, Z_NO_FLUSH);
    const int written = length - ((int)(stream->avail_out));
    // Also of damaged data, as in Java
    advanceInput(available - ((int)(stream->avail_in)));
    bytesWritten += written;
    stream->next_in = Z_NULL;
    stream->avail_in = 0;
    switch ( status ) {
      case Z_STREAM_END:
        ended = TRUE;
        break;
      case Z_NEED_DICT:
        dictionaryNeeded = TRUE;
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

long
Inflater::getAdler() const {
    ensureOpen();
    const unsigned long value = ((unsigned long)(stream->adler)) & 0xFFFFFFFFUL;
    if ( (value & 0x80000000UL) == 0 ) {
        return ((long)(value));
    }
    return -((long)(value ^ 0xFFFFFFFFUL)) - 1L;
}

void
Inflater::reset() {
    ensureOpen();
    if ( inflateReset(stream) != Z_OK ) {
        throw Error("zlib can not start again");
    }
    inputArrayRef = NULL;
    inputBufferRef = NULL;
    inputPosition = 0;
    inputLimit = 0;
    ended = FALSE;
    dictionaryNeeded = FALSE;
    bytesRead = 0;
    bytesWritten = 0;
}

void
Inflater::end() {
    if ( stream != NULL ) {
        inflateEnd(stream);
        delete stream;
        stream = NULL;
    }
    inputArrayRef = NULL;
    inputBufferRef = NULL;
    inputPosition = 0;
    inputLimit = 0;
}

#else

#include "java/lang/UnsupportedOperationException.h"

static const char *const WITHOUT_ZLIB = "Vitral was built without zlib";

Inflater::Inflater() :
    stream(NULL), inputArrayRef(NULL), inputBufferRef(NULL), inputPosition(0), inputLimit(0), ended(FALSE),
    dictionaryNeeded(FALSE), bytesRead(0), bytesWritten(0)
{
    throw UnsupportedOperationException(WITHOUT_ZLIB);
}

Inflater::Inflater(BOOLEAN) :
    stream(NULL), inputArrayRef(NULL), inputBufferRef(NULL), inputPosition(0), inputLimit(0), ended(FALSE),
    dictionaryNeeded(FALSE), bytesRead(0), bytesWritten(0)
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

long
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
    if ( stream == NULL ) {
        throw NullPointerException("Inflater has been closed");
    }
}

void
Inflater::advanceInput(int count) {
    if ( inputBufferRef != NULL ) {
        inputBufferRef->position(inputBufferRef->position() + count);
    }
    else {
        inputPosition += count;
    }
    bytesRead += count;
}

void
Inflater::setInput(const unsigned char *inputRef, int offset, int length) {
    if ( inputRef == NULL ) {
        throw NullPointerException();
    }
    if ( offset < 0 || length < 0 ) {
        throw ArrayIndexOutOfBoundsException();
    }
    inputBufferRef = NULL;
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
    if ( inputRef == NULL ) {
        throw NullPointerException();
    }
    inputBufferRef = inputRef;
    inputArrayRef = NULL;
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
    return inputBufferRef != NULL ? inputBufferRef->remaining() : inputLimit - inputPosition;
}

BOOLEAN
Inflater::needsInput() const {
    return getRemaining() == 0;
}

BOOLEAN
Inflater::needsDictionary() const {
    return dictionaryNeeded;
}

BOOLEAN
Inflater::finished() const {
    return ended;
}

int
Inflater::inflate(unsigned char *outputRef, int length) {
    return inflate(outputRef, 0, length);
}

int
Inflater::inflate(ByteBuffer &output) {
    const long before = bytesWritten;
    const int start = output.position();
    try {
        inflate(output.array(), start, output.remaining());
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        // The bytes before the damaged ones are given
        output.position(start + ((int)(bytesWritten - before)));
        throw;
    }
#endif
    const int written = ((int)(bytesWritten - before));
    output.position(start + written);
    return written;
}

int
Inflater::getTotalIn() const {
    return ((int)(getBytesRead()));
}

long
Inflater::getBytesRead() const {
    ensureOpen();
    return bytesRead;
}

int
Inflater::getTotalOut() const {
    return ((int)(getBytesWritten()));
}

long
Inflater::getBytesWritten() const {
    ensureOpen();
    return bytesWritten;
}
