import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { WrlFieldAccess } from "./WrlFieldDeclaration.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import type { WrlPrototype } from "./WrlPrototype.js";

/**
A node type: its name and the declarations of its interface. The 54
built-in types come from `WrlBuiltInNodeTypes`; each PROTO and EXTERNPROTO
defines one more, which knows its prototype. The Script type also accepts
interface declarations inside each node (VRML 97, 6.40).
*/
export class WrlNodeType {
    private name: string;

    private declarations: ArrayList<WrlFieldDeclaration>;

    /// BORROW: the prototype that holds this type as an attribute; null for a built-in type
    private prototypeRef: WrlPrototype | null;

    private script: boolean;

    /// BORROW: `inPrototypeRef`: the prototype that holds this type as an attribute; null for a built-in type
    public constructor(
        inName: string,
        inDeclarations: ArrayList<WrlFieldDeclaration>,
        inPrototypeRef: WrlPrototype | null,
        inScript: boolean,
    ) {
        this.name = inName;
        this.declarations = new ArrayList<WrlFieldDeclaration>(inDeclarations);
        this.prototypeRef = inPrototypeRef;
        this.script = inScript;
    }

    public getName(): string {
        return this.name;
    }

    public getDeclarationCount(): number {
        return Math.trunc(this.declarations.size());
    }

    public getDeclaration(index: number): WrlFieldDeclaration {
        return this.declarations.get(index);
    }

    /**
    The declaration of that exact name, or nullptr
    */
    /// BORROW (return): declaration part of this type; valid while it lives; null when not found
    public findDeclaration(fieldName: string): WrlFieldDeclaration | null {
        return WrlNodeType.findIn(this.declarations, fieldName);
    }

    /**
    The declaration that receives the event of that name: an eventIn, or
    an exposedField named `name` or `set_name`; nullptr if there is none
    */
    /// BORROW (return): declaration part of this type; valid while it lives; null when not found
    public findEventIn(eventName: string): WrlFieldDeclaration | null {
        return WrlNodeType.findEventInIn(this.declarations, eventName);
    }

    /**
    The declaration that sends the event of that name: an eventOut, or an
    exposedField named `name` or `name_changed`; nullptr if there is none
    */
    /// BORROW (return): declaration part of this type; valid while it lives; null when not found
    public findEventOut(eventName: string): WrlFieldDeclaration | null {
        return WrlNodeType.findEventOutIn(this.declarations, eventName);
    }

    /**
    The PROTO or EXTERNPROTO of a user type; nullptr for a built-in type
    */
    /// BORROW (return): the prototype that holds this type; null for a built-in type
    public getPrototype(): WrlPrototype | null {
        return this.prototypeRef;
    }

    public isBuiltIn(): boolean {
        return this.prototypeRef === null;
    }

    public isScript(): boolean {
        return this.script;
    }

    /**
    The same lookups over any list of declarations
    */
    /// BORROW (return): declaration part of the list; valid while it lives; null when not found
    public static findIn(list: ArrayList<WrlFieldDeclaration>, fieldName: string): WrlFieldDeclaration | null {
        for (let i: number = 0; i < list.size(); i++) {
            if (list.get(i).getName() === fieldName) {
                return list.get(i);
            }
        }
        return null;
    }

    /// BORROW (return): declaration part of the list; valid while it lives; null when not found
    public static findEventInIn(list: ArrayList<WrlFieldDeclaration>, eventName: string): WrlFieldDeclaration | null {
        /// BORROW: result of `WrlNodeType.findIn`; valid in this function
        let declarationRef: WrlFieldDeclaration | null | null = WrlNodeType.findIn(list, eventName);
        if (declarationRef !== null && declarationRef.receivesEvents()) {
            return declarationRef;
        }
        if (eventName.startsWith("set_")) {
            declarationRef = WrlNodeType.findIn(list, eventName.substring(4));
            if (declarationRef !== null && declarationRef.getAccess() === WrlFieldAccess.WRL_EXPOSED_FIELD) {
                return declarationRef;
            }
        }
        return null;
    }

    /// BORROW (return): declaration part of the list; valid while it lives; null when not found
    public static findEventOutIn(list: ArrayList<WrlFieldDeclaration>, eventName: string): WrlFieldDeclaration | null {
        /// BORROW: result of `WrlNodeType.findIn`; valid in this function
        let declarationRef: WrlFieldDeclaration | null | null = WrlNodeType.findIn(list, eventName);
        if (declarationRef !== null && declarationRef.sendsEvents()) {
            return declarationRef;
        }
        let suffix: string = String("_changed");
        if (eventName.endsWith(suffix) && eventName.length > suffix.length) {
            declarationRef = WrlNodeType.findIn(list, eventName.substring(0, eventName.length - suffix.length));
            if (declarationRef !== null && declarationRef.getAccess() === WrlFieldAccess.WRL_EXPOSED_FIELD) {
                return declarationRef;
            }
        }
        return null;
    }
}
