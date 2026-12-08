import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { IOException } from "../../../../../java/io/IOException.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { ReaderWrl } from "./ReaderWrl.js";
import { WrlDiagnostic } from "./WrlDiagnostic.js";
import { WrlDiagnosticSeverity } from "./WrlDiagnostic.js";
import { WrlDocument } from "./WrlDocument.js";
import { WrlFieldDeclaration } from "./WrlFieldDeclaration.js";
import { WrlFieldValue } from "./WrlFieldValue.js";
import { WrlNode } from "./WrlNode.js";
import { WrlNodeField } from "./WrlNodeField.js";
import type { WrlNodeType } from "./WrlNodeType.js";
import type { WrlPrototype } from "./WrlPrototype.js";
import { WrlResourceProvider } from "./WrlResourceProvider.js";
import { WrlRoute } from "./WrlRoute.js";
import { WrlStatement } from "./WrlStatement.js";
import { WrlStatementKind } from "./WrlStatement.js";

/**
Expansion of the prototypes of a VRML 97 document (4.8, 4.9): gives a new
document with the same scene and only built-in node types. Each PROTO
instance becomes a copy of the first node of its body, with every `IS`
replaced by the value of the instance (or the default of the interface),
and the DEF name of the instance when it has one. EXTERNPROTO instances are
expanded from the PROTO their URLs name, read through a
`WrlResourceProvider`.

What the expansion leaves out, as VRML draws nothing of it: PROTO
declarations; the other nodes and the routes of PROTO bodies; `IS`
mappings of events; instances of an EXTERNPROTO that can not be read; and
routes to or from a PROTO instance. Each of the last two gives a warning.
*/
export class WrlPrototypeExpander {
    private static readonly MAXIMUM_DEPTH: number = 64;

    private provider: WrlResourceProvider | null;

    private diagnostics: ArrayList<WrlDiagnostic>;

    private nodes: ArrayList<WrlNode>;

    private routes: ArrayList<WrlRoute>;

    private instances: ArrayList<WrlNode>;

    private libraries: ArrayList<WrlDocument>;

    private librariesByUrl: Map<string, WrlDocument | null>;

    private baseUrls: Map<WrlPrototype, string>;

    private resolutions: Map<WrlPrototype, WrlPrototype>;

    private constructor(inProvider: WrlResourceProvider | null, inDiagnostics: ArrayList<WrlDiagnostic>) {
        this.provider = inProvider;
        this.diagnostics = inDiagnostics;
        this.nodes = new ArrayList<WrlNode>();
        this.routes = new ArrayList<WrlRoute>();
        this.instances = new ArrayList<WrlNode>();
        this.libraries = new ArrayList<WrlDocument>();
        this.librariesByUrl = new Map<string, WrlDocument | null>();
        this.baseUrls = new Map<WrlPrototype, string>();
        this.resolutions = new Map<WrlPrototype, WrlPrototype>();
    }

    private report(severity: WrlDiagnosticSeverity, line: number, message: string): void {
        if (this.diagnostics !== null) {
            this.diagnostics.add(new WrlDiagnostic(severity, line, message));
        }
    }

    /**
    The prototypes of a document resolve their EXTERNPROTO URLs against its URL
    */
    private registerPrototypes(document: WrlDocument, url: string): void {
        for (let i: number = 0; i < document.getPrototypeCount(); i++) {
            this.baseUrls.set(document.getPrototype(i), url);
        }
    }

    /**
    A document named by an EXTERNPROTO, read once; nullptr when it can not be
    had or is not VRML 97 (a warning, since another URL may follow). Its
    problems are reported on `line`, the one of the instance that needed it,
    with their line in that document
    */
    private loadLibrary(url: string, line: number): WrlDocument | null {
        if (this.librariesByUrl.has(url)) {
            return this.librariesByUrl.get(url) ?? null;
        }
        this.librariesByUrl.set(url, null);
        let source: PersistenceElement | null = this.provider === null ? null : this.provider.open(url);
        if (source === null) {
            return null;
        }
        let found: ArrayList<WrlDiagnostic> | null = new ArrayList<WrlDiagnostic>();
        let library: WrlDocument | null = ReaderWrl.readDocument(source, found);
        try {
            source.close();
        } catch (caught) {
            if (caught instanceof IOException) {
                // The library is read already
            } else {
                throw caught;
            }
        }
        if (library === null) {
            // As a missing file: the next URL is tried (4.9.2)
            let reason: string = found.size() > 0 ? found.get(found.size() - 1).toString() : "";
            this.report(WrlDiagnosticSeverity.WRL_WARNING, line, url + " is not read as VRML 97 (" + reason + ")");
            return null;
        }
        for (let i: number = 0; i < found.size(); i++) {
            this.report(
                found.get(i).getSeverity(),
                line,
                String('in "') + url + '", line ' + String(found.get(i).getLine()) + ": " + found.get(i).getMessage(),
            );
        }
        this.libraries.add(library);
        this.librariesByUrl.set(url, library);
        this.registerPrototypes(library, url);
        return library;
    }

    /**
    The PROTO an EXTERNPROTO names (4.9.2): from the first of its URLs that
    can be read, the PROTO named by the fragment, or the first PROTO of the
    file without fragment. Its interface must hold the EXTERNPROTO's.
    */
    private resolve(external: WrlPrototype, line: number): WrlPrototype | null {
        if (this.resolutions.has(external)) {
            return this.resolutions.get(external) ?? null;
        }
        let base: string = this.baseUrls.get(external)!;
        let found: WrlPrototype | null = null;
        for (let i: number = 0; i < external.getUrlCount() && found === null; i++) {
            let url: string = external.getUrl(i);
            let library: WrlDocument | null = this.loadLibrary(
                WrlResourceProvider.resolve(url, base === null ? "" : base),
                line,
            );
            let name: string = WrlResourceProvider.getFragment(url);
            for (let j: number = 0; library !== null && j < library.getStatementCount() && found === null; j++) {
                let statement: WrlStatement = library.getStatement(j);
                if (
                    statement.getKind() === WrlStatementKind.WRL_PROTO_STATEMENT &&
                    !statement.getPrototype()!.isExternal() &&
                    (name.length === 0 || statement.getPrototype()!.getName() === name)
                ) {
                    found = statement.getPrototype();
                }
            }
        }
        if (found === null) {
            this.report(
                WrlDiagnosticSeverity.WRL_WARNING,
                line,
                String("EXTERNPROTO ") +
                    external.getName() +
                    " is not found at any of its URLs; its instances are left out",
            );
        } else {
            let outer: WrlNodeType = external.getNodeType();
            for (let i: number = 0; i < outer.getDeclarationCount(); i++) {
                let declaration: WrlFieldDeclaration = outer.getDeclaration(i);
                let inner: WrlFieldDeclaration | null = found.getNodeType().findDeclaration(declaration.getName());
                if (
                    inner === null ||
                    inner.getType() !== declaration.getType() ||
                    inner.getAccess() !== declaration.getAccess()
                ) {
                    this.report(
                        WrlDiagnosticSeverity.WRL_WARNING,
                        line,
                        String("EXTERNPROTO ") +
                            external.getName() +
                            " declares " +
                            declaration.getName() +
                            ", which its PROTO does not declare the same way",
                    );
                }
            }
        }
        this.resolutions.set(external, found!);
        return found;
    }

    /**
    The copy of a node, once per node and expansion scope, so that USE gives
    the same copy as its DEF; nullptr for a node that is left out
    */
    private copyNode(
        node: WrlNode,
        instance: WrlNode | null,
        copies: Map<WrlNode, WrlNode>,
        depth: number,
        rename: string,
    ): WrlNode | null {
        if (copies.has(node)) {
            return copies.get(node) ?? null;
        }
        let copy: WrlNode | null =
            node.getType().getPrototype() !== null
                ? this.expandInstance(node, instance, copies, depth, rename)
                : this.copyBuiltIn(node, instance, copies, depth, rename);
        copies.set(node, copy!);
        return copy;
    }

    private copyBuiltIn(
        node: WrlNode,
        instance: WrlNode | null,
        copies: Map<WrlNode, WrlNode>,
        depth: number,
        rename: string,
    ): WrlNode {
        let fields: ArrayList<WrlNodeField> = new ArrayList<WrlNodeField>();
        for (let i: number = 0; i < node.getFieldCount(); i++) {
            let field: WrlNodeField = node.getField(i);
            if (!field.isMapped()) {
                fields.add(
                    new WrlNodeField(field.getName(), this.copyValue(field.getValue(), instance, copies, depth)),
                );
                continue;
            }
            // An IS of a field takes the value of the instance; an IS of an event has nothing to copy
            let declaration: WrlFieldDeclaration | null = node.findDeclaration(field.getName());
            if (declaration !== null && declaration.holdsValue() && instance !== null) {
                let value: WrlFieldValue = instance.getValue(field.getIsTarget());
                if (value.isKnown()) {
                    fields.add(new WrlNodeField(field.getName(), value));
                }
            }
        }

        let interfaceDeclarations: ArrayList<WrlFieldDeclaration> = new ArrayList<WrlFieldDeclaration>();
        for (let i: number = 0; i < node.getInterfaceDeclarationCount(); i++) {
            let declaration: WrlFieldDeclaration = node.getInterfaceDeclaration(i);
            let value: WrlFieldValue = new WrlFieldValue();
            let withValue: boolean = false;
            if (declaration.isMapped()) {
                if (declaration.holdsValue() && instance !== null) {
                    value = instance.getValue(declaration.getIsTarget());
                    withValue = value.isKnown();
                }
            } else if (declaration.hasValue()) {
                value = this.copyValue(declaration.getValue(), instance, copies, depth);
                withValue = true;
            }
            interfaceDeclarations.add(
                new WrlFieldDeclaration(
                    declaration.getAccess(),
                    declaration.getType(),
                    declaration.getName(),
                    withValue,
                    value,
                    "",
                ),
            );
        }

        // Routes written among fields are kept outside PROTO bodies only
        let statements: ArrayList<WrlStatement> = new ArrayList<WrlStatement>();
        for (let i: number = 0; i < node.getStatementCount() && instance === null; i++) {
            let statement: WrlStatement = node.getStatement(i);
            if (statement.getKind() === WrlStatementKind.WRL_ROUTE_STATEMENT) {
                let route: WrlRoute | null = this.copyRoute(statement.getRoute()!, copies);
                if (route !== null) {
                    statements.add(WrlStatement.ofRoute(route));
                }
            }
        }

        let copy: WrlNode = new WrlNode(
            node.getType(),
            rename.length === 0 ? node.getDefName() : rename,
            fields,
            interfaceDeclarations,
            statements,
            node.getLine(),
        );
        this.nodes.add(copy);
        return copy;
    }

    /**
    A PROTO instance: its values, IS and defaults resolved first, then the first
    node of the body copied with them, in a new scope of names
    */
    private expandInstance(
        node: WrlNode,
        instance: WrlNode | null,
        copies: Map<WrlNode, WrlNode>,
        depth: number,
        rename: string,
    ): WrlNode | null {
        if (depth >= WrlPrototypeExpander.MAXIMUM_DEPTH) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                node.getLine(),
                String("prototypes nest more than ") +
                    String(WrlPrototypeExpander.MAXIMUM_DEPTH) +
                    " deep at " +
                    node.getTypeName() +
                    "; the instance is left out",
            );
            return null;
        }
        let prototype: WrlPrototype | null = node.getType().getPrototype();
        if (prototype!.isExternal()) {
            prototype = this.resolve(prototype!, node.getLine());
        }
        if (prototype === null || prototype.getFirstNode() === null) {
            return null;
        }

        let type: WrlNodeType = prototype.getNodeType();
        let values: ArrayList<WrlNodeField> = new ArrayList<WrlNodeField>();
        for (let i: number = 0; i < type.getDeclarationCount(); i++) {
            let declaration: WrlFieldDeclaration = type.getDeclaration(i);
            if (!declaration.holdsValue()) {
                continue;
            }
            let field: WrlNodeField | null = node.findField(declaration.getName());
            let value: WrlFieldValue = new WrlFieldValue();
            if (field === null) {
                let defaults: Map<WrlNode, WrlNode> = new Map<WrlNode, WrlNode>();
                value = this.copyValue(declaration.getValue(), null, defaults, depth + 1);
            } else if (field.isMapped()) {
                value = instance === null ? new WrlFieldValue() : instance.getValue(field.getIsTarget());
            } else if (field.getValue().getType() === declaration.getType()) {
                value = this.copyValue(field.getValue(), instance, copies, depth);
            }
            if (value.isKnown()) {
                values.add(new WrlNodeField(declaration.getName(), value));
            }
        }
        let resolved: WrlNode = new WrlNode(
            type,
            "",
            values,
            new ArrayList<WrlFieldDeclaration>(),
            new ArrayList<WrlStatement>(),
            node.getLine(),
        );
        this.instances.add(resolved);

        let body: Map<WrlNode, WrlNode> = new Map<WrlNode, WrlNode>();
        return this.copyNode(
            prototype.getFirstNode()!,
            resolved,
            body,
            depth + 1,
            node.hasDefName() ? node.getDefName() : rename,
        );
    }

    private copyValue(
        value: WrlFieldValue,
        instance: WrlNode | null,
        copies: Map<WrlNode, WrlNode>,
        depth: number,
    ): WrlFieldValue {
        if (value.getNodeCount() === 0) {
            return value;
        }
        let copied: ArrayList<WrlNode> = new ArrayList<WrlNode>();
        for (let i: number = 0; i < value.getNodeCount(); i++) {
            let copy: WrlNode | null = this.copyNode(value.getNode(i), instance, copies, depth, "");
            if (copy !== null) {
                copied.add(copy);
            }
        }
        return WrlFieldValue.ofNodes(value.getType(), copied);
    }

    /**
    The route between the copies of its nodes; nullptr when a node is left out or is a PROTO instance
    */
    private copyRoute(route: WrlRoute, copies: Map<WrlNode, WrlNode>): WrlRoute | null {
        let from: WrlNode | null = copies.get(route.getFromNode()) ?? null;
        let to: WrlNode | null = copies.get(route.getToNode()) ?? null;
        if (
            from === null ||
            to === null ||
            from === null ||
            to === null ||
            route.getFromNode().getType().getPrototype() !== null ||
            route.getToNode().getType().getPrototype() !== null
        ) {
            this.report(
                WrlDiagnosticSeverity.WRL_WARNING,
                route.getLine(),
                String("ROUTE ") +
                    route.getFromEvent() +
                    " TO " +
                    route.getToEvent() +
                    " involves a PROTO instance or a left out node, and is left out",
            );
            return null;
        }
        let copy: WrlRoute = new WrlRoute(from, route.getFromEvent(), to, route.getToEvent(), route.getLine());
        this.routes.add(copy);
        return copy;
    }

    /**
    @param baseUrl the URL of the document, to resolve the relative URLs of
    its EXTERNPROTOs
    @param provider may be nullptr: then no EXTERNPROTO is expanded
    @param diagnostics where problems are added; may be nullptr
    @return the expanded document, to be deleted by the caller; it shares
    nothing with the given one
    */
    public static expand(
        document: WrlDocument,
        baseUrl: string,
        provider: WrlResourceProvider | null,
        diagnostics: ArrayList<WrlDiagnostic>,
    ): WrlDocument {
        let expander: WrlPrototypeExpander = new WrlPrototypeExpander(provider, diagnostics);
        expander.registerPrototypes(document, baseUrl);
        let copies: Map<WrlNode, WrlNode> = new Map<WrlNode, WrlNode>();
        let statements: ArrayList<WrlStatement> = new ArrayList<WrlStatement>();
        for (let i: number = 0; i < document.getStatementCount(); i++) {
            let statement: WrlStatement = document.getStatement(i);
            if (statement.getKind() === WrlStatementKind.WRL_NODE_STATEMENT) {
                let copy: WrlNode | null = expander.copyNode(statement.getNode()!, null, copies, 0, "");
                if (copy !== null) {
                    statements.add(WrlStatement.ofNode(copy));
                }
            } else if (statement.getKind() === WrlStatementKind.WRL_ROUTE_STATEMENT) {
                let route: WrlRoute | null = expander.copyRoute(statement.getRoute()!, copies);
                if (route !== null) {
                    statements.add(WrlStatement.ofRoute(route));
                }
            }
        }
        let expanded: WrlDocument = new WrlDocument(
            document.getHeader(),
            statements,
            expander.nodes,
            new ArrayList<WrlPrototype>(),
            expander.routes,
        );
        expander.nodes.clear();
        expander.routes.clear();
        return expanded;
    }
}
