#include <cstring>

#include "java/util/NoSuchElementException.h"
#include "java/util/StringTokenizer.h"
namespace java {

StringTokenizer::StringTokenizer(const java::String &text, const char *delimitersRef):
    text(nullptr),
    delimiters(nullptr),
    cursor(0)
{
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char *sourceTextRef = text.c_str();
    /// BORROW: parameter `delimitersRef`, string constant; valid in this function; never deleted
    /// here.
    const char *sourceDelimitersRef = delimitersRef == nullptr ? " \t\n\r\f" : delimitersRef;

    this->text = new char[std::strlen(sourceTextRef) + 1];
    std::strcpy(this->text, sourceTextRef);

    this->delimiters = new char[std::strlen(sourceDelimitersRef) + 1];
    std::strcpy(this->delimiters, sourceDelimitersRef);
}

StringTokenizer::~StringTokenizer() {
    dispose();
}

void
StringTokenizer::dispose() {
    if ( text != nullptr ) {
        delete[] text;
        text = nullptr;
    }
    if ( delimiters != nullptr ) {
        delete[] delimiters;
        delimiters = nullptr;
    }
}

bool
StringTokenizer::isDelimiter(char ch) const {
    if ( delimiters == nullptr ) {
        return false;
    }
    return std::strchr(delimiters, ch) != nullptr;
}

int
StringTokenizer::findTokenStart(int from) const {
    if ( text == nullptr ) {
        return -1;
    }
    int index = from < 0 ? 0 : from;
    while ( text[index] != '\0' && isDelimiter(text[index]) ) {
        index++;
    }
    if ( text[index] == '\0' ) {
        return -1;
    }
    return index;
}

int
StringTokenizer::findTokenEnd(int from) const {
    if ( text == nullptr ) {
        return -1;
    }
    int index = from < 0 ? 0 : from;
    while ( text[index] != '\0' && !isDelimiter(text[index]) ) {
        index++;
    }
    if ( text[index] == '\0' ) {
        return -1;
    }
    return index;
}

bool
StringTokenizer::hasMoreTokens() const {
    return findTokenStart(cursor) >= 0;
}

java::String
StringTokenizer::nextToken() {
    const int tokenStart = findTokenStart(cursor);
    if ( tokenStart < 0 ) {
        throw NoSuchElementException();
    }
    const int tokenEnd = findTokenEnd(tokenStart);
    const int sourceLength = static_cast<int>(std::strlen(text));
    const int effectiveTokenEnd = (tokenEnd < 0) ? sourceLength : tokenEnd;
    const int tokenLength = effectiveTokenEnd - tokenStart;
    /// OWN: deleted in this function.
    char *token = new char[static_cast<std::size_t>(tokenLength) + 1];
    for ( int i = 0; i < tokenLength; i++ ) {
        token[i] = text[tokenStart + i];
    }
    token[tokenLength] = '\0';
    cursor = (tokenEnd < 0) ? sourceLength : tokenEnd + 1;
    java::String result(token);
    delete[] token;
    return result;
}

}
