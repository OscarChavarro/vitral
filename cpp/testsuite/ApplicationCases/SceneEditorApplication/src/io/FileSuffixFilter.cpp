#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <cctype>

#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"
#include "vsdk/toolkit/gui/widget/WidgetDialog.h"
#include "io/FileSuffixFilter.h"

FileSuffixFilter::FileSuffixFilter(const java::String& suffix,
                                   const java::String& description)
    : suffix(suffix), description(description)
{
}

java::String FileSuffixFilter::getSuffix(const java::String& path)
{
    java::String suffix = "";
    int i = path.lastIndexOf('.');

    if ( i > 0 && i < path.length() - 1 ) {
        suffix = path.substring(i + 1).toLowerCase();
    }
    return suffix;
}

java::ArrayList<FileSuffixFilter> FileSuffixFilter::fromDialog(
    const WidgetDialog* definition)
{
    java::ArrayList<FileSuffixFilter> filters;
    if ( definition == nullptr ) {
        return filters;
    }
    const java::ArrayList<WidgetDialogElement>& elements = definition->getElements();
    for ( int i = 0; i < (int)elements.size(); i++ ) {
        if ( !elements.get(i).getKind().equals("fileChooser") ) {
            continue;
        }
        const java::ArrayList<WidgetDialogElement>& children =
            elements.get(i).getChildren();
        for ( int j = 0; j < (int)children.size(); j++ ) {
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

bool FileSuffixFilter::accept(const java::File& file) const
{
    if ( file.isDirectory() ) {
        return true;
    }
    return !suffix.isEmpty() && suffix.equals(getSuffix(file.getPath()));
}

java::String FileSuffixFilter::getDescription() const
{
    return description + " (*." + suffix + ")";
}
