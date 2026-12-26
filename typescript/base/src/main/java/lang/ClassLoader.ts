import { Class } from "./Class.js";
import { ClassNotFoundException } from "./ClassNotFoundException.js";

/**
 * `java.lang.ClassLoader`: gives the description of a class from its name.
 * There are no classes to load, so it knows the ones that the program registers.
 */
export class ClassLoader {
    /// OWN: made at its first use; it lives as long as the program
    private static systemClassLoader: ClassLoader | undefined = undefined;

    public constructor(private readonly registry = new Map<string, Class<unknown>>()) {}

    public register(name: string, type: Class<unknown>): void {
        this.registry.set(name, type);
    }

    /** @throws ClassNotFoundException when no class was registered with the name */
    public loadClass(name: string): Class<unknown> {
        const type = this.registry.get(name);
        if (type === undefined) throw new ClassNotFoundException(name);
        return type;
    }

    /** @returns the class loader of the program, always the same one */
    /// BORROW (return): object of this class
    public static getSystemClassLoader(): ClassLoader {
        ClassLoader.systemClassLoader ??= new ClassLoader();
        return ClassLoader.systemClassLoader;
    }
}
