#include <ctype.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "io/FileSuffixFilter.h"
#include "java/util/ArrayList.txx"

FileSuffixFilter::FileSuffixFilter()
    : suffix(""), description("")
{
}

FileSuffixFilter::FileSuffixFilter(const String& suffix,
                                   const String& description)
    : suffix(suffix), description(description)
{
}

String FileSuffixFilter::getSuffix(const String& path)
{
    String suffix = "";
    int i = path.lastIndexOf('.');

    if ( i > 0 && i < path.length() - 1 ) {
        suffix = path.substring(i + 1).toLowerCase();
    }
    return suffix;
}

ArrayList<FileSuffixFilter> FileSuffixFilter::fromDialog(
    const WidgetDialog* definition)
{
    ArrayList<FileSuffixFilter> filters;
    if ( definition == NULL ) {
        return filters;
    }
    const ArrayList<WidgetDialogElement>& elements = definition->getElements();
    for ( long i = 0; i < elements.size(); i++ ) {
        if ( !elements.get(i).getKind().equals("fileChooser") ) {
            continue;
        }
        const ArrayList<WidgetDialogElement>& children =
            elements.get(i).getChildren();
        for ( long j = 0; j < children.size(); j++ ) {
            if ( !children.get(j).getKind().equals("fileFilter") ) {
                continue;
            }
            // The label of a filter is its description, as in Java
            DialogFileFilter policy(children.get(j).getBinding(),
                                    children.get(j).getLabelKey());
            filters.add(FileSuffixFilter(policy.getSuffix(),
                                               children.get(j).getLabelKey()));
        }
    }
    return filters;
}

BOOLEAN FileSuffixFilter::accept(const File& file) const
{
    if ( file.isDirectory() ) {
        return TRUE;
    }
    return !suffix.isEmpty() && suffix.equals(getSuffix(file.getPath()));
}

String FileSuffixFilter::getDescription() const
{
    return description + " (*." + suffix + ")";
}
