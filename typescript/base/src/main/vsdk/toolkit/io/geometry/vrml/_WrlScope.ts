import type { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import type { WrlNode } from "./WrlNode.js";
import type { WrlNodeType } from "./WrlNodeType.js";

//= _WrlScope ================================================================
//= Helpers ===================================================================
//= _WrlParser ================================================================
//= Statements ================================================================
//= Values ====================================================================

/**
A name scope of VRML 97 (4.4.3): the file, or one PROTO body. It holds the
DEF names and the PROTO types declared in it, and inside a PROTO body the
interface that IS refers to.
*/
export class _WrlScope {
    /// ARENA: node of the `nodesRef` list of the parser; released with the document
    private names: Map<string, WrlNode>;

    /// BORROW: elements are attributes of the prototypes of the parser; valid while the parser works
    private types: Map<string, WrlNodeType>;

    /// BORROW: interface of the PROTO being parsed, a list of `parseProto`; null outside a PROTO body
    private interfaceDeclarationsRef: ArrayList<WrlFieldDeclaration> | null;

    /// BORROW: `inInterfaceDeclarationsRef`: interface of the PROTO being parsed, or null; must outlive this scope
    public constructor(inInterfaceDeclarationsRef: ArrayList<WrlFieldDeclaration> | null) {
        this.names = new Map<string, WrlNode>();
        this.types = new Map<string, WrlNodeType>();
        this.interfaceDeclarationsRef = inInterfaceDeclarationsRef;
    }

    /// ARENA: `nodeRef`: node of the `nodesRef` list of the parser; released with the document
    public define(name: string, nodeRef: WrlNode): void {
        this.names.set(name, nodeRef);
    }

    /// ARENA (return): node of the `nodesRef` list of the parser, or null; released with the document
    public findName(name: string): WrlNode | null {
        /// BORROW: element of `names`; valid in this function
        let nodeRef: WrlNode | null = this.names.get(name) ?? null;
        return nodeRef === null ? null : nodeRef;
    }

    /// BORROW: `typeRef`: type inside a prototype of the parser; must outlive this scope
    public declareType(typeRef: WrlNodeType): void {
        this.types.set(typeRef.getName(), typeRef);
    }

    /// BORROW (return): type inside a prototype of the parser, or null
    public findType(name: string): WrlNodeType | null {
        /// BORROW: element of `types`; valid in this function
        let typeRef: WrlNodeType | null = this.types.get(name) ?? null;
        return typeRef === null ? null : typeRef;
    }

    /// BORROW (return): interface of the PROTO being parsed, or null; valid during its parse
    public getInterfaceDeclarations(): ArrayList<WrlFieldDeclaration> | null {
        return this.interfaceDeclarationsRef;
    }
}
