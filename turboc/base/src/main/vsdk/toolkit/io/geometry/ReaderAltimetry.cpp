#include "vsdk/toolkit/common/VSDK.h"
#include <stdio.h>
#include <stdlib.h>

#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.h"
#include "vsdk/toolkit/io/geometry/ReaderAltimetry.h"

// Next whitespace separated token, skipping comments; false at end of file.
/// BORROW: `fileRef`, `tokenRef`: valid during the call; never deleted here.
static BOOLEAN readToken(FILE* fileRef, char* tokenRef, int capacity)
{
    int c = fgetc(fileRef);
    while ( c != EOF ) {
        if ( c == '#' ) {
            while ( c != EOF && c != '\n' ) c = fgetc(fileRef);
        }
        else if ( c == ' ' || c == '\t' || c == '\r' || c == '\n' ) {
            c = fgetc(fileRef);
        }
        else {
            break;
        }
    }
    if ( c == EOF ) return FALSE;
    int length = 0;
    while ( c != EOF && c != ' ' && c != '\t' && c != '\r' && c != '\n' && c != '#' ) {
        if ( length + 1 >= capacity ) return FALSE;
        tokenRef[length++] = (char)c;
        c = fgetc(fileRef);
    }
    tokenRef[length] = '\0';
    if ( c == '#' ) ungetc(c, fileRef);
    return TRUE;
}

/// BORROW: `tokenRef`: valid during the call; never deleted here.
static BOOLEAN parseNumber(const char* tokenRef, double& value)
{
    /// BORROW: position inside the parsed text; valid during this call.
    char* endRef = NULL;
    value = strtod(tokenRef, &endRef);
    return endRef != tokenRef && *endRef == '\0' && Double::isFinite(value);
}

HeightFieldSolid* ReaderAltimetry::importHeightField(const char* fileNameRef)
{
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fileRef = fopen(fileNameRef, "r");
    if ( !fileRef ) {
        throw VSDKFatalException("ReaderAltimetry: could not open file");
    }
    char token[128];
    double columns = 0;
    double rows = 0;
    if ( !readToken(fileRef, token, sizeof(token)) || !String(token).equals("altimetry") ||
         !readToken(fileRef, token, sizeof(token)) || !parseNumber(token, columns) ||
         !readToken(fileRef, token, sizeof(token)) || !parseNumber(token, rows) ||
         columns != (double)(long)columns || rows != (double)(long)rows ||
         columns < 2 || rows < 2 || columns*rows > 1.0e8 ) {
        fclose(fileRef);
        throw VSDKFatalException("ReaderAltimetry: header must be \"altimetry <columns> <rows>\" with counts of at least 2");
    }
    const long columnCount = (long)columns;
    const long rowCount = (long)rows;
    /// OWN: deleted in this function, returned to the caller.
    HeightFieldSolid* solid = new HeightFieldSolid(columnCount, rowCount,
        Vector3Dd(0, 0, 0), Vector3Dd((double)(columnCount - 1), 1, (double)(rowCount - 1)));
    double lowest = Double::POSITIVE_INFINITY;
    double highest = Double::NEGATIVE_INFINITY;
    for ( long z = 0; z < rowCount; z++ ) {
        for ( long x = 0; x < columnCount; x++ ) {
            double height;
            if ( !readToken(fileRef, token, sizeof(token)) || !parseNumber(token, height) ) {
                fclose(fileRef);
                delete solid;
                throw VSDKFatalException("ReaderAltimetry: missing or invalid height");
            }
            solid->setHeight(x, z, height);
            if ( height < lowest ) lowest = height;
            if ( height > highest ) highest = height;
        }
    }
    const BOOLEAN extra = readToken(fileRef, token, sizeof(token));
    fclose(fileRef);
    if ( extra ) {
        delete solid;
        throw VSDKFatalException("ReaderAltimetry: more heights than columns*rows");
    }
    if ( !(highest > lowest) ) highest = lowest + 1.0;
    solid->setBounds(Vector3Dd(0, lowest, 0),
        Vector3Dd((double)(columnCount - 1), highest, (double)(rowCount - 1)));
    solid->updateBlocks();
    return solid;
}
