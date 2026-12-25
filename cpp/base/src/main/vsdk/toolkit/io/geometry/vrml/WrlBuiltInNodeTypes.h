#ifndef __WRL_BUILT_IN_NODE_TYPES__
#define __WRL_BUILT_IN_NODE_TYPES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlNodeType.h"

/**
The 54 node types of VRML 97 (ISO/IEC 14772-1:1997, clause 6), with every
field and event of their interfaces and the default values. The table is
written in VRML's own interface syntax, as the specification prints it, and
read once by the VRML parser, so that defaults are read by the same code as
files. Script has only its three fixed fields; each Script node declares
the rest.
*/
class WrlBuiltInNodeTypes {
  private:
    /// BORROW: string constant; never deleted.
    static const char *const INTERFACES[];

    /// OWN: elements deleted in `WrlBuiltInNodeTypes::~WrlBuiltInNodeTypes`.
    java::ArrayList<WrlNodeType *> types;

    WrlBuiltInNodeTypes();
    ~WrlBuiltInNodeTypes();
    WrlBuiltInNodeTypes(const WrlBuiltInNodeTypes &) = delete;
    WrlBuiltInNodeTypes &operator=(const WrlBuiltInNodeTypes &) = delete;

    static const WrlBuiltInNodeTypes &getInstance();

  public:
    /// The built-in type of that name, or nullptr
    /// BORROW (return): type of the built-in table, or null; valid until the program ends; never
    /// deleted by the caller.
    static const WrlNodeType *find(const java::String &name);
    static int getCount();
    /// BORROW (return): type of the built-in table; valid until the program ends; never deleted by
    /// the caller.
    static const WrlNodeType *get(int index);
};

#endif
