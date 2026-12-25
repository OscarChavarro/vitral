#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/BufferedReader.h"
#include "java/lang/StringBuilder.h"


BufferedReader::BufferedReader(Reader *inRef) :
    inRef(inRef), position(0), count(0), skipLF(FALSE)
{
}

/**
Leaves at least one character in the buffer, without the "\n" of a "\r\n"
whose "\r" ended the last line.
@return false at the end of the stream
*/
BOOLEAN
BufferedReader::fill()
{
    for ( ;; ) {
        if ( position >= count ) {
            count = inRef->read(buffer, 0, ((int)(sizeof(buffer))));
            position = 0;
            if ( count <= 0 ) {
                count = 0;
                return FALSE;
            }
        }
        if ( !skipLF ) {
            return TRUE;
        }
        skipLF = FALSE;
        if ( buffer[position] != '\n' ) {
            return TRUE;
        }
        position++;
    }
}

int
BufferedReader::read()
{
    return fill() ? ((int)((unsigned char)(buffer[position++]))) : -1;
}

int
BufferedReader::read(char *outBufferRef, int offset, int length)
{
    if ( length == 0 ) {
        return 0;
    }
    if ( !fill() ) {
        return -1;
    }
    const int available = count - position;
    const int copied = length < available ? length : available;
    memcpy(outBufferRef + offset, buffer + position, ((size_t)(copied)));
    position += copied;
    return copied;
}

BOOLEAN
BufferedReader::readLine(String &outLine)
{
    StringBuilder line;
    int c = read();

    if ( c < 0 ) {
        return FALSE;
    }
    while ( c >= 0 && c != '\n' && c != '\r' ) {
        line.append((char)c);
        c = read();
    }
    // As Java, the "\n" of a "\r\n" is skipped in the next read, so this
    // one does not block waiting for it
    skipLF = c == '\r';
    outLine = line.toString();
    return TRUE;
}

void
BufferedReader::close()
{
    inRef->close();
}
