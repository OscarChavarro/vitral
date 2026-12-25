#ifndef __FILE_LIST_OPTION__
#define __FILE_LIST_OPTION__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option that names a file and can be given several times: each one adds a
file (`--overlay a.png --overlay b.png`), in the order given. The default is
the empty list. `--print-configuration` writes the option once per file.
With `takeFilesUntilNextOption`, each time takes also the files that follow
(`--overlay a.png b.png`), and they are written after one option.
*/
class FileListOption : public CommandLineOption {
  private:
    ArrayList<String> files;
    BOOLEAN openEnded;

  protected:
    /// BORROW: `valuesRef`: valid during the call; never deleted here.
    BOOLEAN parseValues(const String *valuesRef, CommandLineDiagnostics &diagnostics);

  public:
    /// BORROW: `nameRef`, `descriptionRef`: valid during the call; never deleted here.
    FileListOption(const char *nameRef, const char *descriptionRef);

    void takeFilesUntilNextOption();

    int getValueListSize() const;
    const String &getValueAt(int index) const;

    BOOLEAN isOpenEnded() const;
    BOOLEAN hasValue() const;
    void appendDefaultValue(StringBuilder &out) const;
    void appendCurrentValue(StringBuilder &out) const;
    int getOccurrenceCount() const;
    void appendOccurrence(int index, StringBuilder &out) const;
    void appendHelpDetails(StringBuilder &out, const String &indent, BOOLEAN markdown) const;
};

#endif
