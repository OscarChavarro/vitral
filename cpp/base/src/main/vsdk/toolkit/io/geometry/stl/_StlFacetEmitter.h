#ifndef __STL_FACET_EMITTER__
#define __STL_FACET_EMITTER__

#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"

/**
Writes the facets of a binary STL file. Internal collaborator of
`StlWriter`.
*/
class _StlFacetEmitter {
public:
    class Facet {
    private:
        Vector3Dd normal;
        Vector3Dd vertex0;
        Vector3Dd vertex1;
        Vector3Dd vertex2;

    public:

        // Only used by ArrayList
        Facet() {}

        Facet(const Vector3Dd& normal, const Vector3Dd& a, const Vector3Dd& b,
              const Vector3Dd& c)
            : normal(normal), vertex0(a), vertex1(b), vertex2(c)
        {
        }

        const Vector3Dd &getNormal() const { return normal; }
        const Vector3Dd &getVertex0() const { return vertex0; }
        const Vector3Dd &getVertex1() const { return vertex1; }
        const Vector3Dd &getVertex2() const { return vertex2; }
    };

    /**
    @param nameRef label of the header; null for none
    */
    /// BORROW: `nameRef`: valid during the call; never deleted here.
    static void writeBinaryStl(java::OutputStream& outputStream,
                               const java::String* nameRef,
                               const java::ArrayList<Facet>& facets,
                               double scaleFactor);

private:
    _StlFacetEmitter() {}

    static void writeVector(java::OutputStream& outputStream,
                            const Vector3Dd& vector,
                            double scaleFactor,
                            const java::String& fieldName,
                            int facetIndex);
    static void writeFloat(java::OutputStream& outputStream,
                           double value,
                           const java::String& fieldName,
                           int facetIndex);
    /// BORROW: `nameRef`: valid during the call; never deleted here.
    static java::String buildHeader(const java::String* nameRef);
};

#endif
