#include <cstdio>

#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/glsl/GlslFolderSourceReader.h"

GlslFolderSourceReader::GlslFolderSourceReader()
{
    folders.add("../../../../etc/glslShaders/");
    folders.add("../../../etc/glslShaders/");
    folders.add("../../etc/glslShaders/");
    folders.add("../etc/glslShaders/");
    folders.add("etc/glslShaders/");
}

GlslFolderSourceReader::GlslFolderSourceReader(const java::String& folder)
{
    if ( folder.endsWith("/") ) {
        folders.add(folder);
    }
    else {
        folders.add(folder + "/");
    }
}

bool GlslFolderSourceReader::read(const java::String& name, java::String* outSource) const
{
    for ( long int i = 0; i < folders.size(); i++ ) {
        java::String path = folders.get(i) + name;
        FILE* file = fopen(path.c_str(), "rb");
        if ( file == 0 ) {
            continue;
        }
        java::StringBuilder text;
        char buffer[4096];
        size_t count;
        while ( (count = fread(buffer, 1, sizeof(buffer), file)) > 0 ) {
            text.append(buffer, 0, (int)count);
        }
        fclose(file);
        *outSource = text.toString();
        return true;
    }
    return false;
}
