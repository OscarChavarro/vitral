#ifndef __VISUAL_VARIABLE_SET__
#define __VISUAL_VARIABLE_SET__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/PresentationElement.h"
#include "vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariable.h"

/**
A visual variable set is a container for visual variables used on visual
analytics widgets.

Turbo C++ port note: the set owns the variables added to `getDoubles()`, and
deletes them when it is destroyed.
*/
class VisualVariableSet : public PresentationElement {
private:
    ArrayList<VisualDoubleVariable*> doubles;

    VisualVariableSet(const VisualVariableSet& other);
    VisualVariableSet& operator=(const VisualVariableSet& other);

public:
    static const Class CLASS;
    virtual const Class *getClass() const;

    VisualVariableSet();
    virtual ~VisualVariableSet();

    /**
    @return the doubles
    */
    ArrayList<VisualDoubleVariable*>& getDoubles();
};

#endif
