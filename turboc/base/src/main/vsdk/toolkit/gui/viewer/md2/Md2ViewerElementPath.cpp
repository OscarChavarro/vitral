#include <limits.h>

#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"

const char *Md2ViewerElementPath::ROOT = "md2";

/// The arrays below a triangle whose elements are its corners
static const char *CORNER_ARRAYS[] = {"vertexIndices", "texCoordIndices"};
enum { CORNER_ARRAY_COUNT = 2 };

static BOOLEAN
isLetter(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

static BOOLEAN
isDigit(char c)
{
    return c >= '0' && c <= '9';
}

BOOLEAN
Md2ViewerElementPath::isRoot(const String &elementName)
{
    return elementName.equals(ROOT);
}

Md2ViewerSelection *
Md2ViewerElementPath::parse(const String &elementName, const String &type, const Md2Mesh *mesh)
{
    ArrayList<String> names;
    ArrayList<int> indices;
    int index = -1;
    int rest = 0;

    if ( mesh == NULL || !segments(elementName, &names, &indices) || names.size() < 2 ||
         !names.get(0).equals(ROOT) ) {
        return NULL;
    }
    if ( element(names, indices, "triangles", "triangle", &index, &rest) ) {
        if ( index >= mesh->getNumTriangles() || 2L * index + 1 >= mesh->getTriangles().size() ) {
            return NULL;
        }
        return new Md2ViewerSelection(Md2ViewerSelectionKind::TRIANGLE, index,
                                      corner(names, indices, rest), elementName, type);
    }
    if ( element(names, indices, "glCommands", "glCommand", &index, &rest) &&
         index < mesh->getGlCmdIsStrip().size() ) {
        return new Md2ViewerSelection(Md2ViewerSelectionKind::GL_COMMAND, index, -1,
                                      elementName, type);
    }
    return NULL;
}

BOOLEAN
Md2ViewerElementPath::segments(const String &elementName, ArrayList<String> *outNames,
                               ArrayList<int> *outIndices)
{
    int length = elementName.length();
    int start = 0;
    int i;
    int nameEnd;
    int index;
    BOOLEAN more = TRUE;

    // Each pass reads the segment that starts at `start`, up to its dot
    while ( more ) {
        i = start;
        if ( i >= length || !isLetter(elementName.charAt(i)) ) {
            return FALSE;
        }
        while ( i < length && (isLetter(elementName.charAt(i)) || isDigit(elementName.charAt(i))) ) {
            i++;
        }
        nameEnd = i;
        index = -1;
        if ( i < length && elementName.charAt(i) == '[' ) {
            i++;
            if ( i >= length || !isDigit(elementName.charAt(i)) ) {
                return FALSE;
            }
            while ( i < length && isDigit(elementName.charAt(i)) ) {
                i++;
            }
            if ( i >= length || elementName.charAt(i) != ']' ) {
                return FALSE;
            }
            index = indexOf(elementName.substring(nameEnd + 1, i));
            i++;
        }
        outNames->add(elementName.substring(start, nameEnd));
        outIndices->add(index);
        if ( i >= length ) {
            more = FALSE;
        }
        else if ( elementName.charAt(i) != '.' ) {
            return FALSE;
        }
        else {
            start = i + 1;
        }
    }
    return TRUE;
}

int
Md2ViewerElementPath::indexOf(const String &digits)
{
    long value = 0;
    int i;

    int digit;

    for ( i = 0; i < digits.length(); i++ ) {
        digit = digits.charAt(i) - '0';
        if ( value > (INT_MAX - digit) / 10 ) {
            return INT_MAX;
        }
        value = 10 * value + digit;
    }
    return (int)value;
}

BOOLEAN
Md2ViewerElementPath::element(const ArrayList<String> &names, const ArrayList<int> &indices,
                              const char *list, const char *element, int *outIndex, int *outRest)
{
    if ( !names.get(1).equals(list) ) {
        return FALSE;
    }
    if ( indices.get(1) >= 0 ) {
        *outIndex = indices.get(1);
        *outRest = 2;
        return TRUE;
    }
    if ( names.size() <= 2 || !names.get(2).equals(element) || indices.get(2) < 0 ) {
        return FALSE;
    }
    *outIndex = indices.get(2);
    *outRest = 3;
    return TRUE;
}

int
Md2ViewerElementPath::corner(const ArrayList<String> &names, const ArrayList<int> &indices, int rest)
{
    BOOLEAN cornerArray = FALSE;
    int index;
    int i;

    if ( rest >= names.size() ) {
        return -1;
    }
    for ( i = 0; i < CORNER_ARRAY_COUNT; i++ ) {
        if ( names.get(rest).equals(CORNER_ARRAYS[i]) ) {
            cornerArray = TRUE;
        }
    }
    if ( !cornerArray ) {
        return -1;
    }
    if ( indices.get(rest) >= 0 ) {
        index = indices.get(rest);
    }
    else {
        index = rest + 1 < names.size() ? indices.get(rest + 1) : -1;
    }
    return index >= 0 && index < 3 ? index : -1;
}
