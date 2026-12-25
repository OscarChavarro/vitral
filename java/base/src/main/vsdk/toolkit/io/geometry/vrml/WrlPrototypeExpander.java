package vsdk.toolkit.io.geometry.vrml;

import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.IdentityHashMap;
import vsdk.toolkit.io.PersistenceElement;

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
public class WrlPrototypeExpander {
    private static final int MAXIMUM_DEPTH = 64;


    /// BORROW: provider of the caller of `expand`, or null; valid during the expansion.
    private WrlResourceProvider providerRef;

    /// BORROW: list of the caller, where the problems are added; may be null.
    private ArrayList<WrlDiagnostic> diagnosticsRef;

    /// OWN: elements handed by `expand` to the expanded document; the rest released with this
    /// object.
    private ArrayList<WrlNode> nodes;

    /// OWN: elements handed by `expand` to the expanded document; the rest released with this
    /// object.
    private ArrayList<WrlRoute> routes;

    /// OWN: the elements belong to this object; released with it.
    private ArrayList<WrlNode> instances;

    /// OWN: the elements belong to this object; released with it.
    private ArrayList<WrlDocument> libraries;

    /// BORROW: elements owned by the `libraries` list; null for a document that can not be read.
    private HashMap<String, WrlDocument> librariesByUrl;

    /// BORROW: the keys are prototypes owned by their documents; valid during the expansion.
    private IdentityHashMap<WrlPrototype, String> baseUrls;

    /// BORROW: elements owned by the documents of `libraries`; null for a prototype not found.
    private IdentityHashMap<WrlPrototype, WrlPrototype> resolutions;

    /// BORROW: `inProviderRef`: provider of the caller of `expand`, or null; must outlive this
    /// expander.
    /// BORROW: `inDiagnosticsRef`: list of the caller, where the problems are added; may be null.
    private WrlPrototypeExpander(WrlResourceProvider inProviderRef, ArrayList<WrlDiagnostic> inDiagnosticsRef)
    {
        this.providerRef = inProviderRef;
        this.diagnosticsRef = inDiagnosticsRef;
        this.nodes = new ArrayList<WrlNode>();
        this.routes = new ArrayList<WrlRoute>();
        this.instances = new ArrayList<WrlNode>();
        this.libraries = new ArrayList<WrlDocument>();
        this.librariesByUrl = new HashMap<String, WrlDocument>();
        this.baseUrls = new IdentityHashMap<WrlPrototype, String>();
        this.resolutions = new IdentityHashMap<WrlPrototype, WrlPrototype>();
        
    }

    private void report(WrlDiagnosticSeverity severity, int line, String message)
    {
        if ( diagnosticsRef != null ) {
            diagnosticsRef.add(new WrlDiagnostic(severity, line, message));
        }
    }

    /**
    The prototypes of a document resolve their EXTERNPROTO URLs against its URL
    */
    private void registerPrototypes(WrlDocument document, String url)
    {
        for ( int i = 0; i < document.getPrototypeCount(); i++ ) {
            baseUrls.put(document.getPrototype(i), url);
        }
    }

    /**
    A document named by an EXTERNPROTO, read once; nullptr when it can not be
    had or is not VRML 97 (a warning, since another URL may follow). Its
    problems are reported on `line`, the one of the instance that needed it,
    with their line in that document
    */
    /// BORROW (return): document of the `libraries` list, or null; valid while this expander lives.
    private WrlDocument loadLibrary(String url, int line)
    {
        if ( librariesByUrl.containsKey(url) ) {
            return librariesByUrl.get(url);
        }
        librariesByUrl.put(url, null);
        /// OWN: used only in this method after the read.
        PersistenceElement source = providerRef == null ? null : providerRef.open(url);
        if ( source == null ) {
            return null;
        }
        ArrayList<WrlDiagnostic> found = new ArrayList<WrlDiagnostic>();
        /// OWN: handed to list `libraries`, handed to list `librariesByUrl`, returned to the
        /// caller.
        WrlDocument library = ReaderWrl.readDocument(source, found);
        try {
            source.close();
        }
        catch ( IOException e ) {
            // The library is read already
        }
        if ( library == null ) {
            // As a missing file: the next URL is tried (4.9.2)
            String reason = found.size() > 0 ? found.get(found.size() - 1).toString() : "";
            report(WrlDiagnosticSeverity.WRL_WARNING, line, url + " is not read as VRML 97 (" + reason + ")");
            return null;
        }
        for ( int i = 0; i < found.size(); i++ ) {
            report(found.get(i).getSeverity(), line, String.valueOf("in \"") + url + "\", line " +
                String.valueOf(found.get(i).getLine()) + ": " + found.get(i).getMessage());
        }
        libraries.add(library);
        librariesByUrl.put(url, library);
        registerPrototypes(library, url);
        return library;
    }

    /**
    The PROTO an EXTERNPROTO names (4.9.2): from the first of its URLs that
    can be read, the PROTO named by the fragment, or the first PROTO of the
    file without fragment. Its interface must hold the EXTERNPROTO's.
    */
    /// BORROW: `externalRef`: prototype owned by its document; also a key of `resolutions` during
    /// the expansion.
    /// BORROW (return): prototype of a document of `libraries`, or null; valid while this expander
    /// lives.
    private WrlPrototype resolve(WrlPrototype externalRef, int line)
    {
        if ( resolutions.containsKey(externalRef) ) {
            return resolutions.get(externalRef);
        }
        String base = baseUrls.get(externalRef);
        /// BORROW: result of `WrlStatement.getPrototype`; valid in this method.
        WrlPrototype foundRef = null;
        for ( int i = 0; i < externalRef.getUrlCount() && foundRef == null; i++ ) {
            String url = externalRef.getUrl(i);
            /// BORROW: document of the `libraries` list, released with this expander; null when it
            /// can not be read.
            WrlDocument libraryRef = loadLibrary(
                WrlResourceProvider.resolve(url, base == null ? "" : base), line);
            String name = WrlResourceProvider.getFragment(url);
            for ( int j = 0; libraryRef != null && j < libraryRef.getStatementCount() && foundRef == null; j++ ) {
                WrlStatement statement = libraryRef.getStatement(j);
                if ( statement.getKind() == WrlStatementKind.WRL_PROTO_STATEMENT && !statement.getPrototype().isExternal() &&
                     (name.isEmpty() || statement.getPrototype().getName().equals(name)) ) {
                    foundRef = statement.getPrototype();
                }
            }
        }
        if ( foundRef == null ) {
            report(WrlDiagnosticSeverity.WRL_WARNING, line, String.valueOf("EXTERNPROTO ") + externalRef.getName() +
                " is not found at any of its URLs; its instances are left out");
        } else {
            /// BORROW: result of `WrlPrototype.getNodeType`; valid in this method.
            WrlNodeType outerRef = externalRef.getNodeType();
            for ( int i = 0; i < outerRef.getDeclarationCount(); i++ ) {
                WrlFieldDeclaration declaration = outerRef.getDeclaration(i);
                /// BORROW: result of `WrlNodeType.findDeclaration`; valid in this method.
                WrlFieldDeclaration innerRef = foundRef.getNodeType().findDeclaration(declaration.getName());
                if ( innerRef == null || innerRef.getType() != declaration.getType() ||
                     innerRef.getAccess() != declaration.getAccess() ) {
                    report(WrlDiagnosticSeverity.WRL_WARNING, line, String.valueOf("EXTERNPROTO ") + externalRef.getName() + " declares " +
                        declaration.getName() + ", which its PROTO does not declare the same way");
                }
            }
        }
        resolutions.put(externalRef, foundRef);
        return foundRef;
    }

    /**
    The copy of a node, once per node and expansion scope, so that USE gives
    the same copy as its DEF; nullptr for a node that is left out
    */
    /// ARENA: `nodeRef`: node of the source document, or of a document of `libraries`; valid during
    /// the expansion.
    /// BORROW: `instanceRef`, `copiesRef`: valid during the call.
    /// ARENA (return): node of the `nodes` list of the expander; released with the expanded
    /// document; may be null.
    private WrlNode copyNode(WrlNode nodeRef, WrlNode instanceRef, IdentityHashMap<WrlNode, WrlNode> copiesRef, int depth, String rename)
    {
        if ( copiesRef.containsKey(nodeRef) ) {
            return copiesRef.get(nodeRef);
        }
        /// ARENA: node of the `nodes` list of the expander; released with the expanded document.
        WrlNode copyRef = nodeRef.getType().getPrototype() != null ?
            expandInstance(nodeRef, instanceRef, copiesRef, depth, rename) :
            copyBuiltIn(nodeRef, instanceRef, copiesRef, depth, rename);
        copiesRef.put(nodeRef, copyRef);
        return copyRef;
    }

    /// BORROW: `nodeRef`, `instanceRef`, `copiesRef`: valid during the call.
    /// ARENA (return): node of the `nodes` list of the expander; released with the expanded
    /// document.
    private WrlNode copyBuiltIn(WrlNode nodeRef, WrlNode instanceRef, IdentityHashMap<WrlNode, WrlNode> copiesRef, int depth, String rename)
    {
        ArrayList<WrlNodeField> fields = new ArrayList<WrlNodeField>();
        for ( int i = 0; i < nodeRef.getFieldCount(); i++ ) {
            WrlNodeField field = nodeRef.getField(i);
            if ( !field.isMapped() ) {
                fields.add(new WrlNodeField(field.getName(), copyValue(field.getValue(), instanceRef, copiesRef, depth)));
                continue;
            }
            // An IS of a field takes the value of the instance; an IS of an event has nothing to copy
            /// BORROW: result of `WrlNode.findDeclaration`; valid in this method.
            WrlFieldDeclaration declarationRef = nodeRef.findDeclaration(field.getName());
            if ( declarationRef != null && declarationRef.holdsValue() && instanceRef != null ) {
                WrlFieldValue value = instanceRef.getValue(field.getIsTarget());
                if ( value.isKnown() ) {
                    fields.add(new WrlNodeField(field.getName(), value));
                }
            }
        }

        ArrayList<WrlFieldDeclaration> interfaceDeclarations = new ArrayList<WrlFieldDeclaration>();
        for ( int i = 0; i < nodeRef.getInterfaceDeclarationCount(); i++ ) {
            WrlFieldDeclaration declaration = nodeRef.getInterfaceDeclaration(i);
            WrlFieldValue value = new WrlFieldValue();
            boolean withValue = false;
            if ( declaration.isMapped() ) {
                if ( declaration.holdsValue() && instanceRef != null ) {
                    value = instanceRef.getValue(declaration.getIsTarget());
                    withValue = value.isKnown();
                }
            } else if ( declaration.hasValue() ) {
                value = copyValue(declaration.getValue(), instanceRef, copiesRef, depth);
                withValue = true;
            }
            interfaceDeclarations.add(new WrlFieldDeclaration(declaration.getAccess(), declaration.getType(),
                declaration.getName(), withValue, value, ""));
        }

        // Routes written among fields are kept outside PROTO bodies only
        ArrayList<WrlStatement> statements = new ArrayList<WrlStatement>();
        for ( int i = 0; i < nodeRef.getStatementCount() && instanceRef == null; i++ ) {
            WrlStatement statement = nodeRef.getStatement(i);
            if ( statement.getKind() == WrlStatementKind.WRL_ROUTE_STATEMENT ) {
                /// ARENA: route of the `routes` list of the expander; released with the expanded
                /// document; null if left out.
                WrlRoute routeRef = copyRoute(statement.getRoute(), copiesRef);
                if ( routeRef != null ) {
                    statements.add(WrlStatement.ofRoute(routeRef));
                }
            }
        }

        /// OWN: handed to list `nodes`, returned to the caller.
        WrlNode copy = new WrlNode(nodeRef.getType(), rename.isEmpty() ? nodeRef.getDefName() : rename,
            fields, interfaceDeclarations, statements, nodeRef.getLine());
        nodes.add(copy);
        return copy;
    }

    /**
    A PROTO instance: its values, IS and defaults resolved first, then the first
    node of the body copied with them, in a new scope of names
    */
    /// BORROW: `nodeRef`, `instanceRef`, `copiesRef`: valid during the call.
    /// ARENA (return): node of the `nodes` list of the expander; released with the expanded
    /// document; may be null.
    private WrlNode expandInstance(WrlNode nodeRef, WrlNode instanceRef, IdentityHashMap<WrlNode, WrlNode> copiesRef, int depth, String rename)
    {
        if ( depth >= MAXIMUM_DEPTH ) {
            report(WrlDiagnosticSeverity.WRL_ERROR, nodeRef.getLine(), String.valueOf("prototypes nest more than ") +
                String.valueOf(MAXIMUM_DEPTH) + " deep at " + nodeRef.getTypeName() +
                "; the instance is left out");
            return null;
        }
        /// BORROW: result of `WrlNodeType.getPrototype`, result of `WrlPrototypeExpander.resolve`;
        /// valid in this method.
        WrlPrototype prototypeRef = nodeRef.getType().getPrototype();
        if ( prototypeRef.isExternal() ) {
            prototypeRef = resolve(prototypeRef, nodeRef.getLine());
        }
        if ( prototypeRef == null || prototypeRef.getFirstNode() == null ) {
            return null;
        }

        /// BORROW: result of `WrlPrototype.getNodeType`; valid in this method.
        WrlNodeType typeRef = prototypeRef.getNodeType();
        ArrayList<WrlNodeField> values = new ArrayList<WrlNodeField>();
        for ( int i = 0; i < typeRef.getDeclarationCount(); i++ ) {
            WrlFieldDeclaration declaration = typeRef.getDeclaration(i);
            if ( !declaration.holdsValue() ) {
                continue;
            }
            /// BORROW: result of `WrlNode.findField`; valid in this method.
            WrlNodeField fieldRef = nodeRef.findField(declaration.getName());
            WrlFieldValue value = new WrlFieldValue();
            if ( fieldRef == null ) {
                IdentityHashMap<WrlNode, WrlNode> defaults = new IdentityHashMap<WrlNode, WrlNode>();
                value = copyValue(declaration.getValue(), null, defaults, depth + 1);
            } else if ( fieldRef.isMapped() ) {
                value = instanceRef == null ? new WrlFieldValue() : instanceRef.getValue(fieldRef.getIsTarget());
            } else if ( fieldRef.getValue().getType() == declaration.getType() ) {
                value = copyValue(fieldRef.getValue(), instanceRef, copiesRef, depth);
            }
            if ( value.isKnown() ) {
                values.add(new WrlNodeField(declaration.getName(), value));
            }
        }
        /// OWN: handed to list `instances`.
        WrlNode resolved = new WrlNode(typeRef, "", values, new ArrayList<WrlFieldDeclaration>(),
            new ArrayList<WrlStatement>(), nodeRef.getLine());
        instances.add(resolved);

        IdentityHashMap<WrlNode, WrlNode> body = new IdentityHashMap<WrlNode, WrlNode>();
        return copyNode(prototypeRef.getFirstNode(), resolved, body, depth + 1,
            nodeRef.hasDefName() ? nodeRef.getDefName() : rename);
    }

    /// BORROW: `instanceRef`, `copiesRef`: valid during the call.
    private WrlFieldValue copyValue(WrlFieldValue value, WrlNode instanceRef, IdentityHashMap<WrlNode, WrlNode> copiesRef, int depth)
    {
        if ( value.getNodeCount() == 0 ) {
            return value;
        }
        ArrayList<WrlNode> copied = new ArrayList<WrlNode>();
        for ( int i = 0; i < value.getNodeCount(); i++ ) {
            /// ARENA: node of the `nodes` list of the expander; released with the expanded
            /// document.
            WrlNode copyRef = copyNode(value.getNode(i), instanceRef, copiesRef, depth, "");
            if ( copyRef != null ) {
                copied.add(copyRef);
            }
        }
        return WrlFieldValue.ofNodes(value.getType(), copied);
    }

    /**
    The route between the copies of its nodes; nullptr when a node is left out or is a PROTO instance
    */
    /// BORROW: `routeRef`, `copiesRef`: valid during the call.
    /// ARENA (return): route of the `routes` list; released with the expanded document; null if
    /// left out.
    private WrlRoute copyRoute(WrlRoute routeRef, IdentityHashMap<WrlNode, WrlNode> copiesRef)
    {
        /// BORROW: element of `copiesRef`; valid in this method.
        WrlNode fromRef = copiesRef.get(routeRef.getFromNode());
        /// BORROW: element of `copiesRef`; valid in this method.
        WrlNode toRef = copiesRef.get(routeRef.getToNode());
        if ( fromRef == null || toRef == null || fromRef == null || toRef == null ||
             routeRef.getFromNode().getType().getPrototype() != null ||
             routeRef.getToNode().getType().getPrototype() != null ) {
            report(WrlDiagnosticSeverity.WRL_WARNING, routeRef.getLine(), String.valueOf("ROUTE ") + routeRef.getFromEvent() + " TO " +
                routeRef.getToEvent() + " involves a PROTO instance or a left out node, and is left out");
            return null;
        }
        /// OWN: handed to list `routes`, returned to the caller.
        WrlRoute copy = new WrlRoute(fromRef, routeRef.getFromEvent(), toRef, routeRef.getToEvent(), routeRef.getLine());
        routes.add(copy);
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
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the expansion.
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null.
    /// OWN (return): new object; the caller holds it.
    public static WrlDocument expand(WrlDocument document, String baseUrl, WrlResourceProvider providerRef, ArrayList<WrlDiagnostic> diagnosticsRef)
    {
        WrlPrototypeExpander expander = new WrlPrototypeExpander(providerRef, diagnosticsRef);
        expander.registerPrototypes(document, baseUrl);
        IdentityHashMap<WrlNode, WrlNode> copies = new IdentityHashMap<WrlNode, WrlNode>();
        ArrayList<WrlStatement> statements = new ArrayList<WrlStatement>();
        for ( int i = 0; i < document.getStatementCount(); i++ ) {
            WrlStatement statement = document.getStatement(i);
            if ( statement.getKind() == WrlStatementKind.WRL_NODE_STATEMENT ) {
                /// ARENA: node of the `nodes` list of the expander; released with the expanded
                /// document.
                WrlNode copyRef = expander.copyNode(statement.getNode(), null, copies, 0, "");
                if ( copyRef != null ) {
                    statements.add(WrlStatement.ofNode(copyRef));
                }
            } else if ( statement.getKind() == WrlStatementKind.WRL_ROUTE_STATEMENT ) {
                /// ARENA: route of the `routes` list of the expander; released with the expanded
                /// document; null if left out.
                WrlRoute routeRef = expander.copyRoute(statement.getRoute(), copies);
                if ( routeRef != null ) {
                    statements.add(WrlStatement.ofRoute(routeRef));
                }
            }
        }
        /// OWN: returned to the caller.
        WrlDocument expanded = new WrlDocument(document.getHeader(), statements, expander.nodes,
            new ArrayList<WrlPrototype>(), expander.routes);
        expander.nodes.clear();
        expander.routes.clear();
        return expanded;
    }


}
