#include "java/io/BufferedReader.h"
#include "java/io/File.h"
#include "java/io/FileReader.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjLines.h"
#include "vsdk/toolkit/io/geometry/obj/_ReaderObjMaterialLibrary.h"

static SimpleMaterial newMaterial(const String& name)
{
    return SimpleMaterial().withDoubleSided(FALSE).withName(name);
}

// The float at the place of the line.
/// BORROW: `valueRef`, `problemRef`: valid during the call; never deleted here.
static BOOLEAN number(const ArrayList<String>& tokens, int at, const String& line, double* valueRef,
                      String* problemRef)
{
    String text;
    if ( !_ReaderObjLines::token(tokens, at, line, &text, problemRef) ) {
        return FALSE;
    }
    if ( !_ReaderObjLines::parseDouble(text, valueRef) ) {
        return _ReaderObjLines::malformed(line, problemRef);
    }
    *valueRef = (float)*valueRef;
    return TRUE;
}

/// BORROW: `valueRef`, `problemRef`: valid during the call; never deleted here.
static BOOLEAN color(const ArrayList<String>& tokens, const String& line, ColorRgb* valueRef,
                     String* problemRef)
{
    double r = 0;
    double g = 0;
    double b = 0;
    if ( !number(tokens, 1, line, &r, problemRef) || !number(tokens, 2, line, &g, problemRef) ||
         !number(tokens, 3, line, &b, problemRef) ) {
        return FALSE;
    }
    *valueRef = ColorRgb(r, g, b);
    return TRUE;
}

// The material with the property of the line, when it is one.
/// BORROW: `materialRef`, `problemRef`: valid during the call; never deleted here.
static BOOLEAN withProperty(SimpleMaterial* materialRef, const ArrayList<String>& tokens,
                            const String& line, String* problemRef)
{
    const String& keyword = tokens.get(0);
    double value = 0;
    ColorRgb rgb;
    if ( keyword.equals("Ns") || keyword.equals("d") || keyword.equals("Tr") ||
         keyword.equals("Ni") ) {
        if ( !number(tokens, 1, line, &value, problemRef) ) {
            return FALSE;
        }
    }
    else if ( keyword.equals("Kd") || keyword.equals("Ka") || keyword.equals("Ks") ||
              keyword.equals("Ke") || keyword.equals("Kt") || keyword.equals("Tf") ) {
        if ( !color(tokens, line, &rgb, problemRef) ) {
            return FALSE;
        }
    }

    if ( keyword.equals("Ns") ) {
        *materialRef = materialRef->withPhongExponent(value);
    }
    else if ( keyword.equals("d") ) {
        *materialRef = materialRef->withOpacity(value);
    }
    else if ( keyword.equals("Tr") ) {
        *materialRef = materialRef->withOpacity(1.0 - value);
    }
    else if ( keyword.equals("Kd") ) {
        *materialRef = materialRef->withDiffuse(rgb);
    }
    else if ( keyword.equals("Ka") ) {
        *materialRef = materialRef->withAmbient(rgb);
    }
    else if ( keyword.equals("Ks") ) {
        *materialRef = materialRef->withSpecular(rgb);
    }
    else if ( keyword.equals("Ke") ) {
        *materialRef = materialRef->withEmission(rgb);
    }
    else if ( keyword.equals("Kt") || keyword.equals("Tf") ) {
        *materialRef = materialRef->withTransmittance(rgb);
    }
    else if ( keyword.equals("Ni") ) {
        *materialRef = materialRef->withIndexOfRefraction(value);
    }
    // illum, texture maps and comments are not used
    return TRUE;
}

BOOLEAN _ReaderObjMaterialLibrary::read(const String& path, _ReaderObjMaterialLibrary* libraryRef,
                                        String* problemRef)
{
    File file(path);
    if ( !file.isFile() || !file.canRead() ) {
        return TRUE;
    }
    FileReader fileReader(file);
    BufferedReader input(&fileReader);
    SimpleMaterial material = newMaterial("default");
    // The default material is defined by its lines, a named one by its
    // newmtl line
    BOOLEAN defined = FALSE;
    String line;
    BOOLEAN read = TRUE;
    while ( read && input.readLine(line) ) {
        ArrayList<String> tokens = _ReaderObjLines::tokens(line);
        if ( tokens.size() == 0 ) {
            continue;
        }
        if ( tokens.get(0).equals("newmtl") ) {
            String name;
            if ( defined ) {
                libraryRef->put(material);
            }
            read = _ReaderObjLines::token(tokens, 1, line, &name, problemRef);
            material = newMaterial(name);
            defined = TRUE;
        }
        else {
            read = withProperty(&material, tokens, line, problemRef);
            if ( !tokens.get(0).startsWith("#") ) {
                defined = TRUE;
            }
        }
    }
    if ( defined ) {
        libraryRef->put(material);
    }
    input.close();
    return read;
}

void _ReaderObjMaterialLibrary::put(const SimpleMaterial& material)
{
    long int at = names.indexOf(material.getName());
    if ( at >= 0 ) {
        materials.set(at, material);
        return;
    }
    names.add(material.getName());
    materials.add(material);
}

BOOLEAN _ReaderObjMaterialLibrary::isEmpty() const
{
    return materials.size() == 0;
}

const SimpleMaterial* _ReaderObjMaterialLibrary::get(const String& name) const
{
    long int at = names.indexOf(name);
    if ( at < 0 ) {
        return 0;
    }
    return &materials.get(at);
}

const SimpleMaterial& _ReaderObjMaterialLibrary::first() const
{
    return materials.get(0);
}
