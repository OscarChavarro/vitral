import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
A GLSL program as its vertex and fragment shader files plus the modules
bound to the slots that they declare (see `GlslSourcePreprocessor`). Two
compositions with the same key give the same program, so the key indexes
the programs that the renderers build on demand: only the combinations of
modules that are used are compiled.

Value.
*/
export class GlslProgramComposition {
    private readonly vertexShaderFile: string;
    private readonly fragmentShaderFile: string;
    // One entry per bound module: its slot and its name, in binding order
    private readonly bindingSlots: ArrayList<string> = new ArrayList<string>();
    private readonly bindingModules: ArrayList<string> = new ArrayList<string>();

    public constructor(vertexShaderFile: string, fragmentShaderFile: string) {
        this.vertexShaderFile = vertexShaderFile;
        this.fragmentShaderFile = fragmentShaderFile;
    }

    public getVertexShaderFile(): string {
        return this.vertexShaderFile;
    }

    public getFragmentShaderFile(): string {
        return this.fragmentShaderFile;
    }

    /**
    Binds the module `module` (the file `<slot>/<module>.glsl` under the
    shader root) to `slot`, after the modules bound before
    */
    public addModule(slot: string, module: string): void {
        this.bindingSlots.add(slot);
        this.bindingModules.add(module);
    }

    public hasSlot(slot: string): boolean {
        for (let i = 0; i < this.bindingSlots.size(); i++) {
            if (this.bindingSlots.get(i) === slot) {
                return true;
            }
        }
        return false;
    }

    /** @return the modules bound to `slot`, in binding order */
    public getModules(slot: string): ArrayList<string> {
        const modules: ArrayList<string> = new ArrayList<string>();
        for (let i = 0; i < this.bindingSlots.size(); i++) {
            if (this.bindingSlots.get(i) === slot) {
                modules.add(this.bindingModules.get(i));
            }
        }
        return modules;
    }

    public getBindingCount(): number {
        return this.bindingSlots.size();
    }

    public getBindingSlot(index: number): string {
        return this.bindingSlots.get(index);
    }

    public getBindingModule(index: number): string {
        return this.bindingModules.get(index);
    }

    /** @return a text that names the program: its files and its bindings */
    public getKey(): string {
        let key: string = this.vertexShaderFile + "|" + this.fragmentShaderFile;
        for (let i = 0; i < this.bindingSlots.size(); i++) {
            key += "|" + this.bindingSlots.get(i) + "=" + this.bindingModules.get(i);
        }
        return key;
    }
}
