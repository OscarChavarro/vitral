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

    /// BORROW: provider of the caller of `expand`, or null; valid during the expansion
    private providerRef: WrlResourceProvider | null;

    /// BORROW: list of the caller, where the problems are added; may be null
    private diagnosticsRef: ArrayList<WrlDiagnostic>;

    /// OWN: elements handed by `expand` to the expanded document; the rest released with this object
    private nodes: ArrayList<WrlNode>;

    /// OWN: elements handed by `expand` to the expanded document; the rest released with this object
    private routes: ArrayList<WrlRoute>;

    /// OWN: elements are part of this object; released with it
    private instances: ArrayList<WrlNode>;

    /// OWN: elements are part of this object; released with it
    private libraries: ArrayList<WrlDocument>;

    /// BORROW: elements owned by the `libraries` list; null for a document that can not be read
    private librariesByUrl: Map<string, WrlDocument | null>;

    private baseUrls: Map<WrlPrototype, string>;

    /// BORROW: elements owned by the documents of `libraries`; null for a prototype not found
    private resolutions: Map<WrlPrototype, WrlPrototype>;

    /// BORROW: `inProviderRef`: provider of the caller of `expand`, or null; must outlive this expander
    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null
    private constructor(inProviderRef: WrlResourceProvider | null, inDiagnosticsRef: ArrayList<WrlDiagnostic>) {
        this.providerRef = inProviderRef;
        this.diagnosticsRef = inDiagnosticsRef;
        this.nodes = new ArrayList<WrlNode>();
        this.routes = new ArrayList<WrlRoute>();
        this.instances = new ArrayList<WrlNode>();
        this.libraries = new ArrayList<WrlDocument>();
        this.librariesByUrl = new Map<string, WrlDocument | null>();
        this.baseUrls = new Map<WrlPrototype, string>();
        this.resolutions = new Map<WrlPrototype, WrlPrototype>();
    }

    private report(severity: WrlDiagnosticSeverity, line: number, message: string): void {
        if (this.diagnosticsRef !== null) {
            this.diagnosticsRef.add(new WrlDiagnostic(severity, line, message));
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
    /// BORROW (return): document of the `libraries` list, or null; valid while this expander lives
    private loadLibrary(url: string, line: number): WrlDocument | null {
        if (this.librariesByUrl.has(url)) {
            return this.librariesByUrl.get(url) ?? null;
        }
        this.librariesByUrl.set(url, null);
        /// OWN: released at the end of this function after the read
        let source: PersistenceElement | null = this.providerRef === null ? null : this.providerRef.open(url);
        if (source === null) {
            return null;
        }
        let found: ArrayList<WrlDiagnostic> | null = new ArrayList<WrlDiagnostic>();
        /// OWN: handed to list `libraries`, handed to list `librariesByUrl`, returned to the caller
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
    /// BORROW: `externalRef`: prototype owned by its document; also a key of `resolutions` during the expansion
    /// BORROW (return): prototype of a document of `libraries`, or null; valid while this expander lives
    private resolve(externalRef: WrlPrototype, line: number): WrlPrototype | null {
        if (this.resolutions.has(externalRef)) {
            return this.resolutions.get(externalRef) ?? null;
        }
        let base: string = this.baseUrls.get(externalRef)!;
        /// BORROW: result of `WrlStatement.getPrototype`; valid in this function
        let foundRef: WrlPrototype | null = null;
        for (let i: number = 0; i < externalRef.getUrlCount() && foundRef === null; i++) {
            let url: string = externalRef.getUrl(i);
            /// BORROW: document of the `libraries` list, released with this expander; null when it can not be read
            let libraryRef: WrlDocument | null = this.loadLibrary(
                WrlResourceProvider.resolve(url, base === null ? "" : base),
                line,
            );
            let name: string = WrlResourceProvider.getFragment(url);
            for (
                let j: number = 0;
                libraryRef !== null && j < libraryRef.getStatementCount() && foundRef === null;
                j++
            ) {
                let statement: WrlStatement = libraryRef.getStatement(j);
                if (
                    statement.getKind() === WrlStatementKind.WRL_PROTO_STATEMENT &&
                    !statement.getPrototype()!.isExternal() &&
                    (name.length === 0 || statement.getPrototype()!.getName() === name)
                ) {
                    foundRef = statement.getPrototype();
                }
            }
        }
        if (foundRef === null) {
            this.report(
                WrlDiagnosticSeverity.WRL_WARNING,
                line,
                String("EXTERNPROTO ") +
                    externalRef.getName() +
                    " is not found at any of its URLs; its instances are left out",
            );
        } else {
            /// BORROW: result of `WrlPrototype.getNodeType`; valid in this function
            let outerRef: WrlNodeType = externalRef.getNodeType();
            for (let i: number = 0; i < outerRef.getDeclarationCount(); i++) {
                let declaration: WrlFieldDeclaration = outerRef.getDeclaration(i);
                /// BORROW: result of `WrlNodeType.findDeclaration`; valid in this function
                let innerRef: WrlFieldDeclaration | null = foundRef
                    .getNodeType()
                    .findDeclaration(declaration.getName());
                if (
                    innerRef === null ||
                    innerRef.getType() !== declaration.getType() ||
                    innerRef.getAccess() !== declaration.getAccess()
                ) {
                    this.report(
                        WrlDiagnosticSeverity.WRL_WARNING,
                        line,
                        String("EXTERNPROTO ") +
                            externalRef.getName() +
                            " declares " +
                            declaration.getName() +
                            ", which its PROTO does not declare the same way",
                    );
                }
            }
        }
        this.resolutions.set(externalRef, foundRef!);
        return foundRef;
    }

    /**
    The copy of a node, once per node and expansion scope, so that USE gives
    the same copy as its DEF; nullptr for a node that is left out
    */
    /// ARENA: `nodeRef`: node of the source document, or of a document of `libraries`; valid during the expansion
    /// BORROW: `instanceRef`, `copiesRef`: valid during the call
    /// ARENA (return): node of the `nodes` list of the expander; released with the expanded document; may be null
    private copyNode(
        nodeRef: WrlNode,
        instanceRef: WrlNode | null,
        copiesRef: Map<WrlNode, WrlNode>,
        depth: number,
        rename: string,
    ): WrlNode | null {
        if (copiesRef.has(nodeRef)) {
            return copiesRef.get(nodeRef) ?? null;
        }
        /// ARENA: node of the `nodes` list of the expander; released with the expanded document
        let copyRef: WrlNode | null =
            nodeRef.getType().getPrototype() !== null
                ? this.expandInstance(nodeRef, instanceRef, copiesRef, depth, rename)
                : this.copyBuiltIn(nodeRef, instanceRef, copiesRef, depth, rename);
        copiesRef.set(nodeRef, copyRef!);
        return copyRef;
    }

    /// BORROW: `nodeRef`, `instanceRef`, `copiesRef`: valid during the call
    /// ARENA (return): node of the `nodes` list of the expander; released with the expanded document
    private copyBuiltIn(
        nodeRef: WrlNode,
        instanceRef: WrlNode | null,
        copiesRef: Map<WrlNode, WrlNode>,
        depth: number,
        rename: string,
    ): WrlNode {
        let fields: ArrayList<WrlNodeField> = new ArrayList<WrlNodeField>();
        for (let i: number = 0; i < nodeRef.getFieldCount(); i++) {
            let field: WrlNodeField = nodeRef.getField(i);
            if (!field.isMapped()) {
                fields.add(
                    new WrlNodeField(field.getName(), this.copyValue(field.getValue(), instanceRef, copiesRef, depth)),
                );
                continue;
            }
            // An IS of a field takes the value of the instance; an IS of an event has nothing to copy
            let declaration: WrlFieldDeclaration | null = nodeRef.findDeclaration(field.getName());
            if (declaration !== null && declaration.holdsValue() && instanceRef !== null) {
                let value: WrlFieldValue = instanceRef.getValue(field.getIsTarget());
                if (value.isKnown()) {
                    fields.add(new WrlNodeField(field.getName(), value));
                }
            }
        }

        let interfaceDeclarations: ArrayList<WrlFieldDeclaration> = new ArrayList<WrlFieldDeclaration>();
        for (let i: number = 0; i < nodeRef.getInterfaceDeclarationCount(); i++) {
            let declaration: WrlFieldDeclaration = nodeRef.getInterfaceDeclaration(i);
            let value: WrlFieldValue = new WrlFieldValue();
            let withValue: boolean = false;
            if (declaration.isMapped()) {
                if (declaration.holdsValue() && instanceRef !== null) {
                    value = instanceRef.getValue(declaration.getIsTarget());
                    withValue = value.isKnown();
                }
            } else if (declaration.hasValue()) {
                value = this.copyValue(declaration.getValue(), instanceRef, copiesRef, depth);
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
        for (let i: number = 0; i < nodeRef.getStatementCount() && instanceRef === null; i++) {
            let statement: WrlStatement = nodeRef.getStatement(i);
            if (statement.getKind() === WrlStatementKind.WRL_ROUTE_STATEMENT) {
                /// ARENA: route of the `routes` list of the expander; released with the expanded document; null if left
                /// out
                let routeRef: WrlRoute | null = this.copyRoute(statement.getRoute()!, copiesRef);
                if (routeRef !== null) {
                    statements.add(WrlStatement.ofRoute(routeRef));
                }
            }
        }

        /// OWN: handed to list `nodes`, returned to the caller
        let copy: WrlNode = new WrlNode(
            nodeRef.getType(),
            rename.length === 0 ? nodeRef.getDefName() : rename,
            fields,
            interfaceDeclarations,
            statements,
            nodeRef.getLine(),
        );
        this.nodes.add(copy);
        return copy;
    }

    /**
    A PROTO instance: its values, IS and defaults resolved first, then the first
    node of the body copied with them, in a new scope of names
    */
    /// BORROW: `nodeRef`, `instanceRef`, `copiesRef`: valid during the call
    /// ARENA (return): node of the `nodes` list of the expander; released with the expanded document; may be null
    private expandInstance(
        nodeRef: WrlNode,
        instanceRef: WrlNode | null,
        copiesRef: Map<WrlNode, WrlNode>,
        depth: number,
        rename: string,
    ): WrlNode | null {
        if (depth >= WrlPrototypeExpander.MAXIMUM_DEPTH) {
            this.report(
                WrlDiagnosticSeverity.WRL_ERROR,
                nodeRef.getLine(),
                String("prototypes nest more than ") +
                    String(WrlPrototypeExpander.MAXIMUM_DEPTH) +
                    " deep at " +
                    nodeRef.getTypeName() +
                    "; the instance is left out",
            );
            return null;
        }
        /// BORROW: result of `WrlNodeType.getPrototype`, result of `WrlPrototypeExpander.resolve`; valid in this
        /// function
        let prototypeRef: WrlPrototype | null = nodeRef.getType().getPrototype();
        if (prototypeRef!.isExternal()) {
            prototypeRef = this.resolve(prototypeRef!, nodeRef.getLine());
        }
        if (prototypeRef === null || prototypeRef.getFirstNode() === null) {
            return null;
        }

        /// BORROW: result of `WrlPrototype.getNodeType`; valid in this function
        let typeRef: WrlNodeType = prototypeRef.getNodeType();
        let values: ArrayList<WrlNodeField> = new ArrayList<WrlNodeField>();
        for (let i: number = 0; i < typeRef.getDeclarationCount(); i++) {
            let declaration: WrlFieldDeclaration = typeRef.getDeclaration(i);
            if (!declaration.holdsValue()) {
                continue;
            }
            /// BORROW: result of `WrlNode.findField`; valid in this function
            let fieldRef: WrlNodeField | null = nodeRef.findField(declaration.getName());
            let value: WrlFieldValue = new WrlFieldValue();
            if (fieldRef === null) {
                let defaults: Map<WrlNode, WrlNode> = new Map<WrlNode, WrlNode>();
                value = this.copyValue(declaration.getValue(), null, defaults, depth + 1);
            } else if (fieldRef.isMapped()) {
                value = instanceRef === null ? new WrlFieldValue() : instanceRef.getValue(fieldRef.getIsTarget());
            } else if (fieldRef.getValue().getType() === declaration.getType()) {
                value = this.copyValue(fieldRef.getValue(), instanceRef, copiesRef, depth);
            }
            if (value.isKnown()) {
                values.add(new WrlNodeField(declaration.getName(), value));
            }
        }
        /// OWN: handed to list `instances`
        let resolved: WrlNode = new WrlNode(
            typeRef,
            "",
            values,
            new ArrayList<WrlFieldDeclaration>(),
            new ArrayList<WrlStatement>(),
            nodeRef.getLine(),
        );
        this.instances.add(resolved);

        let body: Map<WrlNode, WrlNode> = new Map<WrlNode, WrlNode>();
        return this.copyNode(
            prototypeRef.getFirstNode()!,
            resolved,
            body,
            depth + 1,
            nodeRef.hasDefName() ? nodeRef.getDefName() : rename,
        );
    }

    /// BORROW: `instanceRef`, `copiesRef`: valid during the call
    private copyValue(
        value: WrlFieldValue,
        instanceRef: WrlNode | null,
        copiesRef: Map<WrlNode, WrlNode>,
        depth: number,
    ): WrlFieldValue {
        if (value.getNodeCount() === 0) {
            return value;
        }
        let copied: ArrayList<WrlNode> = new ArrayList<WrlNode>();
        for (let i: number = 0; i < value.getNodeCount(); i++) {
            /// ARENA: node of the `nodes` list of the expander; released with the expanded document
            let copyRef: WrlNode | null = this.copyNode(value.getNode(i), instanceRef, copiesRef, depth, "");
            if (copyRef !== null) {
                copied.add(copyRef);
            }
        }
        return WrlFieldValue.ofNodes(value.getType(), copied);
    }

    /**
    The route between the copies of its nodes; nullptr when a node is left out or is a PROTO instance
    */
    /// BORROW: `routeRef`, `copiesRef`: valid during the call
    /// ARENA (return): route of the `routes` list; released with the expanded document; null if left out
    private copyRoute(routeRef: WrlRoute, copiesRef: Map<WrlNode, WrlNode>): WrlRoute | null {
        /// BORROW: element of `copiesRef`; valid in this function
        let fromRef: WrlNode | null = copiesRef.get(routeRef.getFromNode()) ?? null;
        /// BORROW: element of `copiesRef`; valid in this function
        let toRef: WrlNode | null = copiesRef.get(routeRef.getToNode()) ?? null;
        if (
            fromRef === null ||
            toRef === null ||
            fromRef === null ||
            toRef === null ||
            routeRef.getFromNode().getType().getPrototype() !== null ||
            routeRef.getToNode().getType().getPrototype() !== null
        ) {
            this.report(
                WrlDiagnosticSeverity.WRL_WARNING,
                routeRef.getLine(),
                String("ROUTE ") +
                    routeRef.getFromEvent() +
                    " TO " +
                    routeRef.getToEvent() +
                    " involves a PROTO instance or a left out node, and is left out",
            );
            return null;
        }
        /// OWN: handed to list `routes`, returned to the caller
        let copy: WrlRoute = new WrlRoute(
            fromRef,
            routeRef.getFromEvent(),
            toRef,
            routeRef.getToEvent(),
            routeRef.getLine(),
        );
        this.routes.add(copy);
        return copy;
    }

    /**
    @param baseUrl the URL of the document, to resolve the relative URLs of
    its EXTERNPROTOs
    @param providerRef may be nullptr: then no EXTERNPROTO is expanded
    @param diagnosticsRef where problems are added; may be nullptr
    @return the expanded document, to be deleted by the caller; it shares
    nothing with the given one
    */
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the expansion
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null
    /// OWN (return): new object; the caller owns it
    public static expand(
        document: WrlDocument,
        baseUrl: string,
        providerRef: WrlResourceProvider | null,
        diagnosticsRef: ArrayList<WrlDiagnostic>,
    ): WrlDocument {
        let expander: WrlPrototypeExpander = new WrlPrototypeExpander(providerRef, diagnosticsRef);
        expander.registerPrototypes(document, baseUrl);
        let copies: Map<WrlNode, WrlNode> = new Map<WrlNode, WrlNode>();
        let statements: ArrayList<WrlStatement> = new ArrayList<WrlStatement>();
        for (let i: number = 0; i < document.getStatementCount(); i++) {
            let statement: WrlStatement = document.getStatement(i);
            if (statement.getKind() === WrlStatementKind.WRL_NODE_STATEMENT) {
                /// ARENA: node of the `nodes` list of the expander; released with the expanded document
                let copyRef: WrlNode | null = expander.copyNode(statement.getNode()!, null, copies, 0, "");
                if (copyRef !== null) {
                    statements.add(WrlStatement.ofNode(copyRef));
                }
            } else if (statement.getKind() === WrlStatementKind.WRL_ROUTE_STATEMENT) {
                /// ARENA: route of the `routes` list of the expander; released with the expanded document; null if left
                /// out
                let routeRef: WrlRoute | null = expander.copyRoute(statement.getRoute()!, copies);
                if (routeRef !== null) {
                    statements.add(WrlStatement.ofRoute(routeRef));
                }
            }
        }
        /// OWN: returned to the caller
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
