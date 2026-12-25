#ifndef __GLSL_SOURCE_READER__
#define __GLSL_SOURCE_READER__

#include "java/lang/String.h"

/**
Gives the text of the GLSL files that `GlslSourcePreprocessor` composes,
named by their path under the shader root (i.e. `etc/glslShaders`), such as
"illumination/sceneLights.glsl".
*/
class GlslSourceReader {
  public:
    virtual ~GlslSourceReader() {}

    /**
    @param name path of the file under the shader root
    @param outSourceRef receives the text of the file
    @return false when the file does not exist or cannot be read
    */
    /// BORROW: `outSourceRef`: valid during the call; never deleted here.
    virtual bool read(const java::String& name, java::String* outSourceRef) const = 0;
};

#endif
