import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import type { WrlNodeField } from "./WrlNodeField.js";
import { WrlNodeType } from "./WrlNodeType.js";
import type { WrlStatement } from "./WrlStatement.js";

/**
A node of a VRML document: its type, the name `DEF` gave it (if any), and
the fields written in its body, in order. Fields not written take the
default of the declaration (`getValue`). A Script node also has its own
interface declarations; any node body may hold PROTO and ROUTE statements
(VRML 97, A.3), kept in order. A node can be the child of several parents
(`USE`): it belongs to the `WrlDocument`, which deletes it.
*/
export class WrlNode {
    /// BORROW: built-in type,, or the type inside a `WrlPrototype`, which must outlive this node
    private typeRef: WrlNodeType;

    private defName: string;

    private fields: ArrayList<WrlNodeField>;

    private interfaceDeclarations: ArrayList<WrlFieldDeclaration>;

    private statements: ArrayList<WrlStatement>;

    private line: number;

    /// BORROW: `inTypeRef`: built-in type, or the type inside a `WrlPrototype`; must outlive this node
    public constructor(
        inTypeRef: WrlNodeType,
        inDefName: string,
        inFields: ArrayList<WrlNodeField>,
        inInterfaceDeclarations: ArrayList<WrlFieldDeclaration>,
        inStatements: ArrayList<WrlStatement>,
        inLine: number,
    ) {
        this.typeRef = inTypeRef;
        this.defName = inDefName;
        this.fields = new ArrayList<WrlNodeField>(inFields);
        this.interfaceDeclarations = new ArrayList<WrlFieldDeclaration>(inInterfaceDeclarations);
        this.statements = new ArrayList<WrlStatement>(inStatements);
        this.line = inLine;
    }

    /// BORROW (return): built-in type, or the type inside a `WrlPrototype`
    public getType(): WrlNodeType {
        return this.typeRef;
    }

    public getTypeName(): string {
        return this.typeRef.getName();
    }

    public hasDefName(): boolean {
        return !(this.defName.length === 0);
    }

    public getDefName(): string {
        return this.defName;
    }

    /**
    Line of the type name in the file, 0 for a node not read from text
    */
    public getLine(): number {
        return this.line;
    }

    public getFieldCount(): number {
        return Math.trunc(this.fields.size());
    }

    public getField(index: number): WrlNodeField {
        return this.fields.get(index);
    }

    /**
    The field written with that name (the last one, if written twice), or nullptr
    */
    /// BORROW (return): field part of this node; valid while it lives; null when not found
    public findField(fieldName: string): WrlNodeField | null {
        for (let i: number = this.fields.size() - 1; i >= 0; i--) {
            if (this.fields.get(i).getName() === fieldName) {
                return this.fields.get(i);
            }
        }
        return null;
    }

    public getInterfaceDeclarationCount(): number {
        return Math.trunc(this.interfaceDeclarations.size());
    }

    public getInterfaceDeclaration(index: number): WrlFieldDeclaration {
        return this.interfaceDeclarations.get(index);
    }

    public getStatementCount(): number {
        return Math.trunc(this.statements.size());
    }

    public getStatement(index: number): WrlStatement {
        return this.statements.get(index);
    }

    /**
    The declaration of a field of the type or of the node's own interface
    */
    /// BORROW (return): declaration part of the node or its type; valid while they live; null when not found
    public findDeclaration(fieldName: string): WrlFieldDeclaration | null {
        /// BORROW: result of `WrlNodeType.findDeclaration`, result of `WrlNodeType.findIn`; valid in this function
        let declarationRef: WrlFieldDeclaration | null = this.typeRef.findDeclaration(fieldName);
        if (declarationRef === null) {
            declarationRef = WrlNodeType.findIn(this.interfaceDeclarations, fieldName);
        }
        return declarationRef;
    }

    /// BORROW (return): declaration part of the node or its type; valid while they live; null when not found
    public findEventIn(eventName: string): WrlFieldDeclaration | null {
        /// BORROW: result of `WrlNodeType.findEventIn`, result of `WrlNodeType.findEventInIn`; valid in this function
        let declarationRef: WrlFieldDeclaration | null = this.typeRef.findEventIn(eventName);
        if (declarationRef === null) {
            declarationRef = WrlNodeType.findEventInIn(this.interfaceDeclarations, eventName);
        }
        return declarationRef;
    }

    /// BORROW (return): declaration part of the node or its type; valid while they live; null when not found
    public findEventOut(eventName: string): WrlFieldDeclaration | null {
        /// BORROW: result of `WrlNodeType.findEventOut`, result of `WrlNodeType.findEventOutIn`; valid in this function
        let declarationRef: WrlFieldDeclaration | null = this.typeRef.findEventOut(eventName);
        if (declarationRef === null) {
            declarationRef = WrlNodeType.findEventOutIn(this.interfaceDeclarations, eventName);
        }
        return declarationRef;
    }

    /**
    The value of a field: the one written, or the default of its
    declaration. An unknown value (`isKnown` false) when the field does not
    exist, is `IS`-mapped, or is declared without a value.
    */
    public getValue(fieldName: string): WrlFieldValue {
        /// BORROW: result of `WrlNode.findField`; valid in this function
        let fieldRef: WrlNodeField | null = this.findField(fieldName);
        if (fieldRef !== null) {
            return fieldRef.getValue();
        }
        /// BORROW: result of `WrlNode.findDeclaration`; valid in this function
        let declarationRef: WrlFieldDeclaration | null = this.findDeclaration(fieldName);
        if (declarationRef !== null && declarationRef.hasValue() && !declarationRef.isMapped()) {
            return declarationRef.getValue();
        }
        return new WrlFieldValue();
    }
}
