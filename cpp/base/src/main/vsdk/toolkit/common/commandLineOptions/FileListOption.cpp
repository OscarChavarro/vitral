#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/FileListOption.h"

FileListOption::FileListOption(const char *nameRef, const char *descriptionRef):
    CommandLineOption(nameRef, 1, "FILE", descriptionRef),
    files(),
    openEnded(false)
{
}

void
FileListOption::takeFilesUntilNextOption() {
    openEnded = true;
}

bool
FileListOption::isOpenEnded() const {
    return openEnded;
}

bool
FileListOption::parseValues(const java::String *valuesRef, CommandLineDiagnostics & /*diagnostics*/) {
    files.add(valuesRef[0]);
    return true;
}

int
FileListOption::getValueListSize() const {
    return static_cast<int>(files.size());
}

const java::String &
FileListOption::getValueAt(int index) const {
    return files.get(index);
}

bool
FileListOption::hasValue() const {
    return files.size() > 0;
}

void
FileListOption::appendDefaultValue(java::StringBuilder & /*out*/) const {
}

void
FileListOption::appendCurrentValue(java::StringBuilder &out) const {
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
FileListOption::appendOccurrence(int index, java::StringBuilder &out) const {
    out.append(files.get(index));
}

void
FileListOption::appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool /*markdown*/) const {
    out.append(indent);
    if ( openEnded ) {
        out.append("Takes every file up to the next option.\n");
    } else {
        out.append("Can be given several times.\n");
    }
}
