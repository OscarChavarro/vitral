#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/FileListOption.h"

FileListOption::FileListOption(const char *nameRef, const char *descriptionRef):
    CommandLineOption(nameRef, 1, "FILE", descriptionRef),
    files(),
    openEnded(FALSE)
{
}

void
FileListOption::takeFilesUntilNextOption() {
    openEnded = TRUE;
}

BOOLEAN
FileListOption::isOpenEnded() const {
    return openEnded;
}

BOOLEAN
FileListOption::parseValues(const String *valuesRef, CommandLineDiagnostics & /*diagnostics*/) {
    files.add(valuesRef[0]);
    return TRUE;
}

int
FileListOption::getValueListSize() const {
    return (int)(files.size());
}

const String &
FileListOption::getValueAt(int index) const {
    return files.get(index);
}

BOOLEAN
FileListOption::hasValue() const {
    return files.size() > 0;
}

void
FileListOption::appendDefaultValue(StringBuilder & /*out*/) const {
}

void
FileListOption::appendCurrentValue(StringBuilder &out) const {
    for ( int i = 0; i < files.size(); i++ ) {
        if ( i > 0 ) {
            out.append(' ');
        }
        out.append(files.get(i));
    }
}

int
FileListOption::getOccurrenceCount() const {
    return getValueListSize();
}

void
FileListOption::appendOccurrence(int index, StringBuilder &out) const {
    out.append(files.get(index));
}

void
FileListOption::appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN /*markdown*/) const {
    out.append(indent);
    if ( openEnded ) {
        out.append("Takes every file up to the next option.\n");
    } else {
        out.append("Can be given several times.\n");
    }
}
