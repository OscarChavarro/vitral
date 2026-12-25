#include "java/lang/String.h"
#include <cctype>

#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"

namespace {
/// BORROW: `textRef`: valid during the call; never deleted here.
java::String lowerCase(const char* textRef)
{
    return java::String(textRef != nullptr ? textRef : "").toLowerCase();
}
}

DialogFileFilter::DialogFileFilter()
    : suffix(""), text("")
{
}

DialogFileFilter::DialogFileFilter(const java::String& suffix,
                                   const java::String& description)
    : suffix(lowerCase(suffix.c_str()).c_str()), text(description)
{
}

bool DialogFileFilter::accepts(const java::String& path, bool directory) const
{
    if ( directory ) {
        return true;
    }
    java::String name(path.c_str());
    int dot = name.lastIndexOf('.');
    return dot != -1 && dot > 0 && dot < name.length() - 1 &&
        lowerCase(name.substring(dot + 1).c_str()).equals(suffix.c_str());
}

const java::String& DialogFileFilter::getSuffix() const
{
    return suffix;
}

java::String DialogFileFilter::description() const
{
    return text + " (*." + suffix + ")";
}
