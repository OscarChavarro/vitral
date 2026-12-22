#ifndef __GLSL_PROGRAM_COMPOSITION__
#define __GLSL_PROGRAM_COMPOSITION__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
A GLSL program as its vertex and fragment shader files plus the modules
bound to the slots that they declare (see `GlslSourcePreprocessor`). Two
compositions with the same key give the same program, so the key indexes
the programs that the renderers build on demand: only the combinations of
modules that are used are compiled.

Value.
*/
class GlslProgramComposition {
  private:
    java::String vertexShaderFile;
    java::String fragmentShaderFile;
    // One entry per bound module: its slot and its name, in binding order
    java::ArrayList<java::String> bindingSlots;
    java::ArrayList<java::String> bindingModules;

  public:
    GlslProgramComposition(const java::String& vertexShaderFile, const java::String& fragmentShaderFile);

    const java::String& getVertexShaderFile() const;
    const java::String& getFragmentShaderFile() const;

    /**
    Binds the module `module` (the file `<slot>/<module>.glsl` under the
    shader root) to `slot`, after the modules bound before
    */
    void addModule(const java::String& slot, const java::String& module);
    bool hasSlot(const java::String& slot) const;
    /** @return the modules bound to `slot`, in binding order */
    java::ArrayList<java::String> getModules(const java::String& slot) const;
    long int getBindingCount() const;
    const java::String& getBindingSlot(long int index) const;
    const java::String& getBindingModule(long int index) const;

    /** @return a text that names the program: its files and its bindings */
    java::String getKey() const;
};

#endif
