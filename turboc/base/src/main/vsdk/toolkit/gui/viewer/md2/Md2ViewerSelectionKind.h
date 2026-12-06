#ifndef __MD2_VIEWER_SELECTION_KIND__
#define __MD2_VIEWER_SELECTION_KIND__

/**
What a selection of an MD2 viewer points at: a triangle of the list, or an
OpenGL command.

C++ port note: a C++98 replacement of Java's enumeration
`vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionKind`, which keeps the
`Md2ViewerSelectionKind::TRIANGLE` syntax.
*/
class Md2ViewerSelectionKind {
  public:
    enum Value {
        TRIANGLE,
        GL_COMMAND
    };

    Md2ViewerSelectionKind() : value(TRIANGLE) {}
    Md2ViewerSelectionKind(Value v) : value(v) {}
    operator Value() const { return value; }

  private:
    Value value;
};

#endif
