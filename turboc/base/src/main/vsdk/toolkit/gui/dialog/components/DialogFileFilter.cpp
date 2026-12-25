#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"

/// BORROW: `textRef`: valid during the call; never deleted here.
static String lowerCase(const char* textRef)
{
    return String(textRef != NULL ? textRef : "").toLowerCase();
}

DialogFileFilter::DialogFileFilter()
    : suffix(""), text("")
{
}

DialogFileFilter::DialogFileFilter(const String& suffix,
                                   const String& description)
    : suffix(lowerCase(suffix.c_str())), text(description)
{
}

BOOLEAN DialogFileFilter::accepts(const String& path, BOOLEAN directory) const
{
    if ( directory ) {
        return TRUE;
    }
    int dot = path.lastIndexOf('.');
    return dot > 0 && dot < path.length() - 1 &&
        lowerCase(path.substring(dot + 1).c_str()).equals(suffix);
}

const String& DialogFileFilter::getSuffix() const
{
    return suffix;
}

String DialogFileFilter::description() const
{
    return text + " (*." + suffix + ")";
}
