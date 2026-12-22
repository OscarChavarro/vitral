package vsdk.toolkit.render.glsl;

import java.util.ArrayList;
import java.util.List;

/**
A GLSL program as its vertex and fragment shader files plus the modules
bound to the slots that they declare (see `GlslSourcePreprocessor`). Two
compositions with the same key give the same program, so the key indexes
the programs that the renderers build on demand: only the combinations of
modules that are used are compiled.

Value.
*/
public class GlslProgramComposition {
    private final String vertexShaderFile;
    private final String fragmentShaderFile;
    // One entry per bound module: its slot and its name, in binding order
    private final ArrayList<String> bindingSlots;
    private final ArrayList<String> bindingModules;

    public GlslProgramComposition(String vertexShaderFile, String fragmentShaderFile)
    {
        this.vertexShaderFile = vertexShaderFile;
        this.fragmentShaderFile = fragmentShaderFile;
        bindingSlots = new ArrayList<>();
        bindingModules = new ArrayList<>();
    }

    public String getVertexShaderFile()
    {
        return vertexShaderFile;
    }

    public String getFragmentShaderFile()
    {
        return fragmentShaderFile;
    }

    /**
    Binds the module `module` (the file `<slot>/<module>.glsl` under the
    shader root) to `slot`, after the modules bound before
    @param slot name of the slot
    @param module name of the module
    */
    public void addModule(String slot, String module)
    {
        bindingSlots.add(slot);
        bindingModules.add(module);
    }

    public boolean hasSlot(String slot)
    {
        for ( int i = 0; i < bindingSlots.size(); i++ ) {
            if ( bindingSlots.get(i).equals(slot) ) {
                return true;
            }
        }
        return false;
    }

    /**
    @param slot name of the slot
    @return the modules bound to `slot`, in binding order
    */
    public List<String> getModules(String slot)
    {
        ArrayList<String> modules = new ArrayList<>();
        for ( int i = 0; i < bindingSlots.size(); i++ ) {
            if ( bindingSlots.get(i).equals(slot) ) {
                modules.add(bindingModules.get(i));
            }
        }
        return modules;
    }

    public int getBindingCount()
    {
        return bindingSlots.size();
    }

    public String getBindingSlot(int index)
    {
        return bindingSlots.get(index);
    }

    public String getBindingModule(int index)
    {
        return bindingModules.get(index);
    }

    /**
    @return a text that names the program: its files and its bindings
    */
    public String getKey()
    {
        String key = vertexShaderFile + "|" + fragmentShaderFile;
        for ( int i = 0; i < bindingSlots.size(); i++ ) {
            key += "|" + bindingSlots.get(i) + "=" + bindingModules.get(i);
        }
        return key;
    }
}
