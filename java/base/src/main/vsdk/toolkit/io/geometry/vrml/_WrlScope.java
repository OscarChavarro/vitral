//= _WrlScope ================================================================
//= Helpers ===================================================================
//= _WrlParser ================================================================
//= Statements ================================================================
//= Values ====================================================================

package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import java.util.HashMap;

/**
A name scope of VRML 97 (4.4.3): the file, or one PROTO body. It holds the
DEF names and the PROTO types declared in it, and inside a PROTO body the
interface that IS refers to.
*/
public class _WrlScope {
    /// ARENA: node of the `nodes` list of the parser; released with the document.
    private HashMap<String, WrlNode> names;

    /// BORROW: elements are attributes of the prototypes of the parser; valid while the parser
    /// works.
    private HashMap<String, WrlNodeType> types;

    /// BORROW: interface of the PROTO being parsed, a list of `parseProto`; null outside a PROTO
    /// body.
    private ArrayList<WrlFieldDeclaration> interfaceDeclarationsRef;

    /// BORROW: `inInterfaceDeclarationsRef`: interface of the PROTO being parsed, or null; must
    /// outlive this scope.
    public _WrlScope(ArrayList<WrlFieldDeclaration> inInterfaceDeclarationsRef)
    {
        this.names = new HashMap<String, WrlNode>();
        this.types = new HashMap<String, WrlNodeType>();
        this.interfaceDeclarationsRef = inInterfaceDeclarationsRef;
        
    }

    /// ARENA: `nodeRef`: node of the `nodes` list of the parser; released with the document.
    public void define(String name, WrlNode nodeRef)
    {
        names.put(name, nodeRef);
    }

    /// ARENA (return): node of the `nodes` list of the parser, or null; released with the document.
    public WrlNode findName(String name)
    {
        /// BORROW: element of `names`; valid in this method.
        WrlNode nodeRef = names.get(name);
        return nodeRef == null ? null : nodeRef;
    }

    /// BORROW: `typeRef`: type inside a prototype of the parser; must outlive this scope.
    public void declareType(WrlNodeType typeRef)
    {
        types.put(typeRef.getName(), typeRef);
    }

    /// BORROW (return): type inside a prototype of the parser, or null.
    public WrlNodeType findType(String name)
    {
        /// BORROW: element of `types`; valid in this method.
        WrlNodeType typeRef = types.get(name);
        return typeRef == null ? null : typeRef;
    }

    /// BORROW (return): interface of the PROTO being parsed, or null; valid during its parse.
    public ArrayList<WrlFieldDeclaration> getInterfaceDeclarations()
    {
        return interfaceDeclarationsRef;
    }
}
