import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { Widget } from "../../gui/widget/Widget.js";
import { WidgetDialog, WidgetDialogElement } from "../../gui/widget/WidgetDialog.js";

type JsonNode = unknown;

function isObject(node: JsonNode): node is Record<string, JsonNode> {
    return typeof node === "object" && node !== null && !Array.isArray(node);
}

/** Jackson's `JsonNode.path(field)`: the field of an object, or a missing node (`undefined`). */
function path(node: JsonNode, field: string): JsonNode {
    return isObject(node) ? node[field] : undefined;
}

/** Java's `(int)` conversion of a long (wraps) or of a double (saturates). */
function javaInt(value: number): number {
    if (Number.isNaN(value)) return 0;
    if (Number.isInteger(value) && Number.isSafeInteger(value)) return Number(BigInt.asIntN(32, BigInt(value)));
    if (value >= 2147483647) return 2147483647;
    if (value <= -2147483648) return -2147483648;
    return Math.trunc(value);
}

/**
Jackson's `JsonNode.asInt(defaultValue)`: numbers convert as Java's `(int)`,
booleans to 1 or 0, text is parsed (as a double when it is not an integer), and
anything else gives the default.
*/
function asInt(node: JsonNode, defaultValue: number): number {
    if (typeof node === "number") return javaInt(node);
    if (typeof node === "boolean") return node ? 1 : 0;
    if (node === null) return 0;
    if (typeof node === "string") return parseAsInt(node, defaultValue);
    return defaultValue;
}

/**
Jackson's `NumberInput.parseAsInt`: an integer text out of the `int` range gives
the default; any other text is read as a Java double and converted as `(int)`.
*/
function parseAsInt(source: string, defaultValue: number): number {
    const text = source.trim();
    if (text === "") return defaultValue;
    if (/^[+-]?\d+$/.test(text)) {
        const value = Number(text);
        return value > 2147483647 || value < -2147483648 ? defaultValue : value;
    }
    const javaDouble = /^[+-]?(NaN|Infinity|(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?[dDfF]?)$/.exec(text);
    if (javaDouble === null) return defaultValue;
    return javaInt(Number(text.replace(/[dDfF]$/, "")));
}

/**
Jackson's `JsonNode.asBoolean(defaultValue)`: booleans as they are, integral
numbers when non zero, the trimmed texts "true" and "false", and the default
for anything else.
*/
function asBoolean(node: JsonNode, defaultValue: boolean): boolean {
    if (typeof node === "boolean") return node;
    if (typeof node === "number") return Number.isInteger(node) ? node !== 0 : defaultValue;
    if (typeof node === "string") {
        const text = node.trim();
        if (text === "true") return true;
        if (text === "false") return false;
    }
    return defaultValue;
}

/** Java's `Character.isWhitespace` (no-break spaces are not whitespace). */
function isJavaWhitespace(c: string): boolean {
    const code: number = c.codePointAt(0) ?? 0;
    if (code === 0xa0 || code === 0x2007 || code === 0x202f) return false;
    if ((code >= 0x09 && code <= 0x0d) || (code >= 0x1c && code <= 0x1f)) return true;
    return /^[\p{Zs}\p{Zl}\p{Zp}]$/u.test(c);
}

/** Java's `String.isBlank`. */
function isBlank(text: string): boolean {
    for (const c of text) {
        if (!isJavaWhitespace(c)) return false;
    }
    return true;
}

/** Reads the shared, ordered dialog definitions without toolkit dependencies. */
export class DialogPersistence {
    private constructor() {}

    /**
    Java reads the definition from an `InputStream`; here it arrives as its JSON
    text. Jackson reads an empty (or blank) source as a missing node.
    */
    /// BORROW: `widgetRef`: valid during the call
    public static importDialogs(source: string, widgetRef: Widget): void {
        const root: JsonNode = source.trim() === "" ? undefined : (JSON.parse(source) as JsonNode);
        if (asInt(path(root, "schemaVersion"), -1) !== 1)
            throw new IllegalArgumentException("dialogs.json: unsupported schemaVersion");
        const dialogs: JsonNode = path(root, "dialogs");
        if (!Array.isArray(dialogs)) throw new IllegalArgumentException("dialogs.json: dialogs must be an array");
        const ids = new Set<string>();
        for (let i = 0; i < dialogs.length; i++) {
            const nodePath = "dialogs[" + i + "]";
            const node: JsonNode = dialogs[i];
            const id = DialogPersistence.required(node, "id", nodePath);
            const added = !ids.has(id);
            ids.add(id);
            if (!added || widgetRef.getDialogById(id) !== null)
                throw new IllegalArgumentException(nodePath + ": duplicate dialog id " + id);
            /// OWN: handed to `Widget.addDialog`
            const dialog = new WidgetDialog();
            dialog.setId(id);
            dialog.setTitleKey(DialogPersistence.required(node, "titleKey", nodePath));
            dialog.setModal(asBoolean(path(node, "modal"), false));
            const content: JsonNode = path(node, "content");
            if (!Array.isArray(content)) throw new IllegalArgumentException(nodePath + ".content: expected array");
            const elementIds = new Set<string>();
            for (let j = 0; j < content.length; j++)
                dialog.addElement(DialogPersistence.element(content[j], nodePath + ".content[" + j + "]", elementIds));
            widgetRef.addDialog(dialog);
        }
    }

    private static readonly KINDS: ReadonlySet<string> = new Set([
        "column",
        "row",
        "textInput",
        "button",
        "tree",
        "action",
        "fileChooser",
        "fileFilter",
        "slider",
        "label",
        "checkbox",
    ]);
    private static readonly BOUND_KINDS: ReadonlySet<string> = new Set([
        "textInput",
        "tree",
        "fileFilter",
        "slider",
        "label",
        "checkbox",
    ]);
    private static readonly ACTION_KINDS: ReadonlySet<string> = new Set(["button", "action"]);

    private static element(node: JsonNode, nodePath: string, ids: Set<string>): WidgetDialogElement {
        const kind = DialogPersistence.required(node, "kind", nodePath);
        if (!DialogPersistence.KINDS.has(kind))
            throw new IllegalArgumentException(nodePath + ": unsupported kind " + kind);
        const id = DialogPersistence.optional(node, "id");
        if (id !== null) {
            if (ids.has(id)) throw new IllegalArgumentException(nodePath + ": duplicate element id " + id);
            ids.add(id);
        }
        const binding = DialogPersistence.optional(node, "binding");
        const action = DialogPersistence.optional(node, "action");
        if (DialogPersistence.BOUND_KINDS.has(kind) && binding === null)
            throw new IllegalArgumentException(nodePath + ": missing binding");
        if (DialogPersistence.ACTION_KINDS.has(kind) && action === null)
            throw new IllegalArgumentException(nodePath + ": missing action");
        const children: WidgetDialogElement[] = [];
        const childNodes: JsonNode = path(node, "children");
        if (Array.isArray(childNodes))
            for (let i = 0; i < childNodes.length; i++)
                children.push(DialogPersistence.element(childNodes[i], nodePath + ".children[" + i + "]", ids));
        return new WidgetDialogElement(
            kind,
            id,
            DialogPersistence.optional(node, "labelKey"),
            binding,
            action,
            children,
        );
    }

    private static required(node: JsonNode, field: string, nodePath: string): string {
        const value = DialogPersistence.optional(node, field);
        if (value === null) throw new IllegalArgumentException(nodePath + ": missing " + field);
        return value;
    }

    private static optional(node: JsonNode, field: string): string | null {
        /// BORROW: result of `path`; valid in this function
        const valueRef: JsonNode = path(node, field);
        if (typeof valueRef !== "string" || isBlank(valueRef)) return null;
        return valueRef;
    }
}
