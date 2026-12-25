#ifndef __GLSL_FOLDER_SOURCE_READER__
#define __GLSL_FOLDER_SOURCE_READER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/glsl/GlslSourceReader.h"

/**
Reads the GLSL files from the first of its folders that has them.
*/
class GlslFolderSourceReader : public GlslSourceReader {
  private:
    java::ArrayList<java::String> folders;

  public:
    /**
    A reader of `etc/glslShaders`, looked for from the usual working
    directories of the examples and applications (the folder itself, its
    parent and up to four levels above)
    */
    GlslFolderSourceReader();
    /** A reader of `folder` alone */
    explicit GlslFolderSourceReader(const java::String& folder);
    virtual ~GlslFolderSourceReader() {}

    /// BORROW: `outSourceRef`: valid during the call; never deleted here.
    virtual bool read(const java::String& name, java::String* outSourceRef) const override;
};

#endif
