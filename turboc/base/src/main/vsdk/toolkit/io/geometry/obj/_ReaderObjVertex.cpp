#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjLines.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjVertex.h"

_ReaderObjVertex::_ReaderObjVertex() : position(0), textureCoordinate(0), normal(0)
{
}

_ReaderObjVertex::_ReaderObjVertex(int inPosition, int inTextureCoordinate, int inNormal)
    : position(inPosition), textureCoordinate(inTextureCoordinate), normal(inNormal)
{
}

// The index at the place of the parts, or 0.
static int partIndex(const ArrayList<String>& parts, int at)
{
    int value = 0;
    if ( at >= parts.size() || !_ReaderObjLines::parseInt(parts.get(at), &value) ) {
        return 0;
    }
    return value;
}

_ReaderObjVertex _ReaderObjVertex::parse(const String& token)
{
    ArrayList<String> parts;
    int start = 0;
    int end;
    for ( end = token.indexOf('/'); end >= 0; end = token.indexOf('/', start) ) {
        parts.add(token.substring(start, end));
        start = end + 1;
    }
    parts.add(token.substring(start));
    return _ReaderObjVertex(partIndex(parts, 0), partIndex(parts, 1), partIndex(parts, 2));
}

int _ReaderObjVertex::resolve(int index, int count)
{
    int at = index > 0 ? index - 1 : count + index;
    return index == 0 || at < 0 || at >= count ? -1 : at;
}

String _ReaderObjVertex::key() const
{
    return String::valueOf(position) + "/" + String::valueOf(textureCoordinate) + "/" +
           String::valueOf(normal);
}

BOOLEAN _ReaderObjVertex::operator==(const _ReaderObjVertex& other) const
{
    return position == other.position && textureCoordinate == other.textureCoordinate &&
           normal == other.normal;
}
