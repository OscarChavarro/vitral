import { BufferedReader } from "../../../../../java/io/BufferedReader.js";
import type { Reader } from "../../../../../java/io/Reader.js";
import { Float } from "../../../../../java/lang/Float.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { SimpleMaterial } from "../../../environment/material/SimpleMaterial.js";
import type { ObjResourceProvider } from "./ObjResourceProvider.js";
import { _ReaderObjLines } from "./_ReaderObjLines.js";

/**
The materials of an OBJ material library (`.mtl`), in the order of the file.
The lines before the first `newmtl` define a material named `default`, which
is only in the library when there is such a line (comments aside). The
numbers are read as floats.
*/
export class _ReaderObjMaterialLibrary {
    private readonly materials = new Map<string, SimpleMaterial>();

    /**
    Reads the library; a resource that cannot be opened gives an empty
    library.
    @throws IOException when a line has fewer numbers than its keyword needs,
    or a number is malformed
    */
    /// BORROW: `providerRef`: valid during the call
    public static read(providerRef: ObjResourceProvider, name: string): _ReaderObjMaterialLibrary {
        const library = new _ReaderObjMaterialLibrary();
        let reader: Reader;
        try {
            reader = providerRef.openReader(name);
        } catch {
            return library;
        }
        const input = new BufferedReader(reader);
        try {
            let material = _ReaderObjMaterialLibrary.newMaterial("default");
            // The default material is defined by its lines, a named one by its newmtl line
            let defined = false;
            for (let line = input.readLine(); line !== null; line = input.readLine()) {
                const tokens = _ReaderObjLines.tokens(line);
                if (tokens.length === 0) {
                    continue;
                }
                if (tokens[0] === "newmtl") {
                    if (defined) {
                        library.materials.set(material.getName(), material);
                    }
                    material = _ReaderObjMaterialLibrary.newMaterial(_ReaderObjLines.token(tokens, 1, line));
                    defined = true;
                } else {
                    material = _ReaderObjMaterialLibrary.withProperty(material, tokens, line);
                    defined = defined || !tokens[0]!.startsWith("#");
                }
            }
            if (defined) {
                library.materials.set(material.getName(), material);
            }
        } finally {
            input.close();
        }
        return library;
    }

    private static newMaterial(name: string): SimpleMaterial {
        return new SimpleMaterial().withDoubleSided(false).withName(name);
    }

    /** The material with the property of the line, when it is one. */
    private static withProperty(material: SimpleMaterial, tokens: readonly string[], line: string): SimpleMaterial {
        const number = (at: number): number => _ReaderObjMaterialLibrary.number(tokens, at, line);
        const color = (): ColorRgb => new ColorRgb(number(1), number(2), number(3));
        switch (tokens[0]) {
            case "Ns":
                return material.withPhongExponent(number(1));
            case "d":
                return material.withOpacity(number(1));
            case "Tr":
                return material.withOpacity(1.0 - number(1));
            case "Kd":
                return material.withDiffuse(color());
            case "Ka":
                return material.withAmbient(color());
            case "Ks":
                return material.withSpecular(color());
            case "Ke":
                return material.withEmission(color());
            case "Kt":
            case "Tf":
                return material.withTransmittance(color());
            case "Ni":
                return material.withIndexOfRefraction(number(1));
            default:
                // illum, texture maps and comments are not used
                return material;
        }
    }

    private static number(tokens: readonly string[], at: number, line: string): number {
        const text = _ReaderObjLines.token(tokens, at, line);
        try {
            return Float.parseFloat(text);
        } catch {
            throw _ReaderObjLines.malformed(line);
        }
    }

    public isEmpty(): boolean {
        return this.materials.size === 0;
    }

    /** The material with the name, or null. */
    /// BORROW (return): material part of this library; valid while it lives and does not change; null if absent
    public get(name: string): SimpleMaterial | null {
        return this.materials.get(name) ?? null;
    }

    /** The first material of the file. */
    public first(): SimpleMaterial {
        return this.materials.values().next().value as SimpleMaterial;
    }
}
