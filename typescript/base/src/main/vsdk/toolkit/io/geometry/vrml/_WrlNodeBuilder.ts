import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { Vector3Dd } from "../../../common/linealAlgebra/Vector3Dd.js";
import { WrlBuiltInNodeTypes } from "./WrlBuiltInNodeTypes.js";
import type { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import { WrlFieldTypeId } from "./WrlFieldTypeId.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import { WrlNode } from "./WrlNode.js";
import { WrlNodeField } from "./WrlNodeField.js";
import type { WrlNodeType } from "./WrlNodeType.js";
import type { WrlStatement } from "./WrlStatement.js";

/**
Collects the fields of one built-in node, each with the type its
declaration gives, and builds the immutable `WrlNode` at once. Fields
equal to their default are left out when asked. Private to the package:
the exporters use it.
*/
export class _WrlNodeBuilder {
    private type: WrlNodeType | null;

    private defName: string;

    private fields: ArrayList<WrlNodeField>;

    private omittingDefaults: boolean;

    private declarationOf(field: string): WrlFieldDeclaration | null {
        return this.type === null ? null : this.type.findDeclaration(field);
    }

    /**
    @param typeName a built-in node type
    */
    public constructor(typeName: string, inOmittingDefaults: boolean) {
        this.type = WrlBuiltInNodeTypes.find(typeName);
        this.defName = "";
        this.fields = new ArrayList<WrlNodeField>();
        this.omittingDefaults = inOmittingDefaults;
    }

    public setDefName(name: string): void {
        this.defName = name;
    }

    /**
    The numbers, strings or nodes of the value, with the declared type of the field
    */
    public addValue(field: string, value: WrlFieldValue): void {
        let declaration: WrlFieldDeclaration | null = this.declarationOf(field);
        if (declaration === null) {
            return;
        }
        let typed: WrlFieldValue = new WrlFieldValue();
        if (value.getNodeCount() > 0) {
            let nodes: ArrayList<WrlNode> = new ArrayList<WrlNode>();
            for (let i: number = 0; i < value.getNodeCount(); i++) {
                nodes.add(value.getNode(i));
            }
            typed = WrlFieldValue.ofNodes(declaration.getType(), nodes);
        } else if (value.getStringCount() > 0) {
            let strings: ArrayList<string> = new ArrayList<string>();
            for (let i: number = 0; i < value.getStringCount(); i++) {
                strings.add(value.getString(i));
            }
            typed = WrlFieldValue.ofStrings(declaration.getType(), strings);
        } else {
            let numbers: ArrayList<number> = new ArrayList<number>();
            for (let i: number = 0; i < value.getNumberCount(); i++) {
                numbers.add(value.getNumber(i));
            }
            typed = WrlFieldValue.ofNumbers(declaration.getType(), numbers);
        }
        if (this.omittingDefaults && declaration.hasValue() && declaration.getValue().equals(typed)) {
            return;
        }
        this.fields.add(new WrlNodeField(String(field), typed));
    }

    public addBoolean(field: string, value: boolean): void {
        this.addValue(field, WrlFieldValue.ofBoolean(value));
    }

    public addNumber(field: string, value: number): void {
        this.addValue(field, WrlFieldValue.ofNumber(WrlFieldTypeId.WRL_SFFLOAT, value));
    }

    public addNumbers(field: string, numbers: ArrayList<number>): void {
        this.addValue(field, WrlFieldValue.ofNumbers(WrlFieldTypeId.WRL_MFFLOAT, numbers));
    }

    /**
    An SFVec3f or an SFColor
    */
    public addVector(field: string, value: Vector3Dd): void {
        let numbers: ArrayList<number> = new ArrayList<number>();
        numbers.add(value.x());
        numbers.add(value.y());
        numbers.add(value.z());
        this.addNumbers(field, numbers);
    }

    public addRotation(field: string, axis: Vector3Dd, angle: number): void {
        let numbers: ArrayList<number> = new ArrayList<number>();
        numbers.add(axis.x());
        numbers.add(axis.y());
        numbers.add(axis.z());
        numbers.add(angle);
        this.addNumbers(field, numbers);
    }

    /**
    An SFString, or an MFString with one string
    */
    public addString(field: string, value: string): void {
        this.addValue(field, WrlFieldValue.ofString(value));
    }

    public addStrings(field: string, values: ArrayList<string>): void {
        this.addValue(field, WrlFieldValue.ofStrings(WrlFieldTypeId.WRL_MFSTRING, values));
    }

    /**
    Nothing for a null node
    */
    public addNode(field: string, node: WrlNode): void {
        if (node !== null) {
            let nodes: ArrayList<WrlNode> = new ArrayList<WrlNode>();
            nodes.add(node);
            this.addValue(field, WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_SFNODE, nodes));
        }
    }

    public addNodes(field: string, nodes: ArrayList<WrlNode>): void {
        if (nodes.size() > 0) {
            this.addValue(field, WrlFieldValue.ofNodes(WrlFieldTypeId.WRL_MFNODE, nodes));
        }
    }

    /**
    The node, added to the list that owns it
    */
    public build(owner: ArrayList<WrlNode>): WrlNode {
        let node: WrlNode = new WrlNode(
            this.type!,
            this.defName,
            this.fields,
            new ArrayList<WrlFieldDeclaration>(),
            new ArrayList<WrlStatement>(),
            0,
        );
        owner.add(node);
        return node;
    }
}
