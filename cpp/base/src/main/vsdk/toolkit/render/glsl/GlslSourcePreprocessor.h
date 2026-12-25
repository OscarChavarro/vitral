#ifndef __GLSL_SOURCE_PREPROCESSOR__
#define __GLSL_SOURCE_PREPROCESSOR__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class GlslProgramComposition;
class GlslSourceReader;

/**
Composes a GLSL shader from the partial shaders of the shader root
(`etc/glslShaders`) before it reaches the GLSL compiler, the same way in
every Vitral port (doc/commonMaterialPlan.md, section 2). Two directives
are added to GLSL:

- `#include "path/file.glsl"` inserts that file of the shader root. A file
  is inserted once per shader: a second inclusion is ignored, and a file
  that includes itself (directly or not) is an error. An included file has
  no `#version`.
- `#slot NAME TYPE FUNCTION(PARAMETERS)` declares an additive slot: the
  shader calls `FUNCTION`, whose value is the sum of the modules that the
  program binds to `NAME` (`GlslProgramComposition::addModule`). Each
  module is the file `NAME/MODULE.glsl`, inserted as an `#include`, that
  defines `TYPE FUNCTION_MODULE(PARAMETERS)`; the directive becomes those
  files followed by `FUNCTION`, which adds their values in binding order.
  A slot without a binding is an error.

So a shader names its algorithms by slot and the program chooses them:
the modules of a slot are independent files, and only the combinations
that a renderer asks for are composed, never all of them.

Each inserted file is preceded by `#line 1 N`, and the text after it by the
line where its parent continues, so the messages of the compiler name the
source string N, the N-th file of `outSourceNames`.
*/
class GlslSourcePreprocessor {
  private:
    /// BORROW: reader of the caller; must outlive this preprocessor; never deleted here.
    const GlslSourceReader* readerRef;

  public:
    /** @param reader gives the files (not copied: it must outlive the preprocessor) */
    explicit GlslSourcePreprocessor(const GlslSourceReader& reader);

    /**
    @param fileName the shader, a path under the shader root
    @param composition the modules bound to the slots
    @param outProblemRef receives the reason when the shader cannot be composed
    @param outSourceNamesRef receives the files, by source string number (may be null)
    @return the composed shader, or an empty string when it cannot be composed
    */
    /// BORROW: `outProblemRef`, `outSourceNamesRef`: valid during the call; never deleted here.
    java::String preprocess(const java::String& fileName, const GlslProgramComposition& composition,
        java::String* outProblemRef, java::ArrayList<java::String>* outSourceNamesRef) const;
};

#endif
