#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/glsl/GlslProgramComposition.h"

GlslProgramComposition::GlslProgramComposition(const java::String& vertexShaderFileIn,
    const java::String& fragmentShaderFileIn) :
    vertexShaderFile(vertexShaderFileIn),
    fragmentShaderFile(fragmentShaderFileIn)
{
}

const java::String& GlslProgramComposition::getVertexShaderFile() const
{
    return vertexShaderFile;
}

const java::String& GlslProgramComposition::getFragmentShaderFile() const
{
    return fragmentShaderFile;
}

void GlslProgramComposition::addModule(const java::String& slot, const java::String& module)
{
    bindingSlots.add(slot);
    bindingModules.add(module);
}

bool GlslProgramComposition::hasSlot(const java::String& slot) const
{
    for ( long int i = 0; i < bindingSlots.size(); i++ ) {
        if ( bindingSlots.get(i).equals(slot) ) {
            return true;
        }
    }
    return false;
}

java::ArrayList<java::String> GlslProgramComposition::getModules(const java::String& slot) const
{
    java::ArrayList<java::String> modules;
    for ( long int i = 0; i < bindingSlots.size(); i++ ) {
        if ( bindingSlots.get(i).equals(slot) ) {
            modules.add(bindingModules.get(i));
        }
    }
    return modules;
}

long int GlslProgramComposition::getBindingCount() const
{
    return bindingSlots.size();
}

const java::String& GlslProgramComposition::getBindingSlot(long int index) const
{
    return bindingSlots.get(index);
}

const java::String& GlslProgramComposition::getBindingModule(long int index) const
{
    return bindingModules.get(index);
}

java::String GlslProgramComposition::getKey() const
{
    java::String key = vertexShaderFile + "|" + fragmentShaderFile;
    for ( long int i = 0; i < bindingSlots.size(); i++ ) {
        key += java::String("|") + bindingSlots.get(i) + "=" + bindingModules.get(i);
    }
    return key;
}
