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
static BOOLEAN number(const ArrayList<String>& tokens, int at, const String& line, double* value,
                      String* problem)
{
    String text;
    if ( !_ReaderObjLines::token(tokens, at, line, &text, problem) ) {
        return FALSE;
    }
    if ( !_ReaderObjLines::parseDouble(text, value) ) {
        return _ReaderObjLines::malformed(line, problem);
    }
    *value = (float)*value;
    return TRUE;
}

static BOOLEAN color(const ArrayList<String>& tokens, const String& line, ColorRgb* value,
                     String* problem)
{
    double r = 0;
    double g = 0;
    double b = 0;
    if ( !number(tokens, 1, line, &r, problem) || !number(tokens, 2, line, &g, problem) ||
         !number(tokens, 3, line, &b, problem) ) {
        return FALSE;
    }
    *value = ColorRgb(r, g, b);
    return TRUE;
}

// The material with the property of the line, when it is one.
static BOOLEAN withProperty(SimpleMaterial* material, const ArrayList<String>& tokens,
                            const String& line, String* problem)
{
    const String& keyword = tokens.get(0);
    double value = 0;
    ColorRgb rgb;
    if ( keyword.equals("Ns") || keyword.equals("d") || keyword.equals("Tr") ||
         keyword.equals("Ni") ) {
        if ( !number(tokens, 1, line, &value, problem) ) {
            return FALSE;
        }
    }
    else if ( keyword.equals("Kd") || keyword.equals("Ka") || keyword.equals("Ks") ||
              keyword.equals("Ke") || keyword.equals("Kt") || keyword.equals("Tf") ) {
        if ( !color(tokens, line, &rgb, problem) ) {
            return FALSE;
        }
    }

    if ( keyword.equals("Ns") ) {
        *material = material->withPhongExponent(value);
    }
    else if ( keyword.equals("d") ) {
        *material = material->withOpacity(value);
    }
    else if ( keyword.equals("Tr") ) {
        *material = material->withOpacity(1.0 - value);
    }
    else if ( keyword.equals("Kd") ) {
        *material = material->withDiffuse(rgb);
    }
    else if ( keyword.equals("Ka") ) {
        *material = material->withAmbient(rgb);
    }
    else if ( keyword.equals("Ks") ) {
        *material = material->withSpecular(rgb);
    }
    else if ( keyword.equals("Ke") ) {
        *material = material->withEmission(rgb);
    }
    else if ( keyword.equals("Kt") || keyword.equals("Tf") ) {
        *material = material->withTransmittance(rgb);
    }
    else if ( keyword.equals("Ni") ) {
        *material = material->withIndexOfRefraction(value);
    }
    // illum, texture maps and comments are not used
    return TRUE;
}

BOOLEAN _ReaderObjMaterialLibrary::read(const String& path, _ReaderObjMaterialLibrary* library,
                                        String* problem)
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
                library->put(material);
            }
            read = _ReaderObjLines::token(tokens, 1, line, &name, problem);
            material = newMaterial(name);
            defined = TRUE;
        }
        else {
            read = withProperty(&material, tokens, line, problem);
            if ( !tokens.get(0).startsWith("#") ) {
                defined = TRUE;
            }
        }
    }
    if ( defined ) {
        library->put(material);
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
