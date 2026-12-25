package vsdk.toolkit.io.geometry.obj;

/**
The indexes of a face corner of an OBJ file, as the file writes them: from
1, or negative to count back from the last element read, or 0 when the
corner does not give the element. Two corners with the same indexes become
one vertex of the mesh.
*/
final class _ReaderObjVertex
{
    private final int position;
    private final int textureCoordinate;
    private final int normal;

    _ReaderObjVertex(int position, int textureCoordinate, int normal)
    {
        this.position = position;
        this.textureCoordinate = textureCoordinate;
        this.normal = normal;
    }

    /**
    The corner of a face token: `v`, `v/vt`, `v/vt/vn` or `v//vn`. A
    missing or malformed index is 0.
    */
    static _ReaderObjVertex parse(String token)
    {
        String[] parts = token.split("/", -1);
        return new _ReaderObjVertex(index(parts, 0), index(parts, 1),
            index(parts, 2));
    }

    private static int index(String[] parts, int at)
    {
        if ( at >= parts.length ) {
            return 0;
        }
        try {
            return Integer.parseInt(parts[at]);
        }
        catch ( NumberFormatException e ) {
            return 0;
        }
    }

    /**
    The place in a list of `count` elements of a file index, or -1 when it
    is 0 or out of the list.
    */
    static int resolve(int index, int count)
    {
        int at = index > 0 ? index - 1 : count + index;
        return index == 0 || at < 0 || at >= count ? -1 : at;
    }

    @Override
    public boolean equals(Object other)
    {
        if ( !(other instanceof _ReaderObjVertex) ) {
            return false;
        }
        _ReaderObjVertex corner = (_ReaderObjVertex)other;
        return position == corner.position &&
            textureCoordinate == corner.textureCoordinate &&
            normal == corner.normal;
    }

    @Override
    public int hashCode()
    {
        return (position * 31 + textureCoordinate) * 31 + normal;
    }

    public int getPosition()
    {
        return position;
    }

    public int getTextureCoordinate()
    {
        return textureCoordinate;
    }

    public int getNormal()
    {
        return normal;
    }
}
