#include <cstdio>

#include "java/util/_CFormatter.h"

namespace java {

int
_CFormatter::vformat(char *bufferRef, int bufferSize, const char *formatRef, va_list arguments)
{
    if ( bufferRef == nullptr || bufferSize <= 0 || formatRef == nullptr ) {
        return -1;
    }
    const int written = std::vsnprintf(bufferRef, static_cast<std::size_t>(bufferSize), formatRef, arguments);
    if ( written < 0 ) {
        bufferRef[0] = '\0';
    }
    return written;
}

String
_CFormatter::toString(const char *formatRef, va_list arguments)
{
    if ( formatRef == nullptr ) {
        return String();
    }

    char localBuffer[256];
    va_list argumentsCopy;
    va_copy(argumentsCopy, arguments);
    const int required = vformat(localBuffer, static_cast<int>(sizeof(localBuffer)), formatRef, argumentsCopy);
    va_end(argumentsCopy);

    if ( required < 0 ) {
        return String();
    }
    if ( required < static_cast<int>(sizeof(localBuffer)) ) {
        return String(localBuffer);
    }

    /// OWN: deleted in this function.
    char *dynamicBuffer = new char[required + 1];
    va_copy(argumentsCopy, arguments);
    vformat(dynamicBuffer, required + 1, formatRef, argumentsCopy);
    va_end(argumentsCopy);

    String result(dynamicBuffer);
    delete[] dynamicBuffer;
    return result;
}

}
