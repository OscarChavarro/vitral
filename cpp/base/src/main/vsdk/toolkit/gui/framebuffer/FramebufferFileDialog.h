#ifndef __VITRAL_FRAMEBUFFER_FILE_DIALOG__
#define __VITRAL_FRAMEBUFFER_FILE_DIALOG__

#include "java/util/ArrayList.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/gui/dialog/components/DialogFileFilter.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferDialog.h"

class FramebufferButton;
class FramebufferLabel;
class FramebufferList;
class FramebufferTextField;

// A Motif style file selection box on a FramebufferDialog: the folder, a button that cycles through every file and
// the filters, the list of subfolders (with a trailing '/', and ".." first) and accepted files, sorted by name and
// without hidden entries, the file name field and the accept and cancel buttons. Selecting a file puts its name in the
// field; activating a folder (Enter, double click) enters it and activating a file accepts it. A name typed in the
// field is taken relative to the folder unless it starts with '/'; when it names a folder, the dialog enters it.
// Open dialogs only accept existing files; save dialogs accept new names. It reads folders with java::File, so it
// works wherever the base library does.
class FramebufferFileDialog : private FramebufferDialogListener {
public:
    FramebufferFileDialog(const java::String &title, bool save);
    ~FramebufferFileDialog();
    FramebufferFileDialog(const FramebufferFileDialog &) = delete;
    FramebufferFileDialog &operator=(const FramebufferFileDialog &) = delete;
    void addFilter(const DialogFileFilter &filter);
    void setFolder(const java::String &folder);
    // Texts of the dialog, in the language of the application.
    void setLabels(const java::String &accept, const java::String &cancel, const java::String &folder,
                   const java::String &fileName, const java::String &filter);
    // Shows the dialog. Returns true with the chosen path; false when it was canceled or the input ended. The
    // owner redraws the application when the surface is resized.
    /// BORROW: `ownerRef`: kept in attribute `ownerRef` (see its owner); never deleted here.
    bool run(Framebuffer &surface, FramebufferInput &input, const FramebufferTheme &theme,
             FramebufferDialogListener *ownerRef, java::String &path);
    // The folder shown last, to start there next time.
    const java::String &getFolder() const { return folder; }

    // A path without "." and ".." components and without a trailing '/'.
    static java::String normalize(const java::String &path);

private:
    java::String title;
    bool save;
    java::String folder;
    // Owned copies of the filters.
    /// OWN: elements deleted in `FramebufferFileDialog::~FramebufferFileDialog`.
    java::ArrayList<DialogFileFilter *> filters;
    // The filter shown, or -1 for every file (the first choice).
    int filterIndex;
    java::String acceptLabel;
    java::String cancelLabel;
    java::String folderLabel;
    java::String fileNameLabel;
    java::String filterLabel;
    /// BORROW: dialog in the stack of `run`; valid during that call, null outside it.
    FramebufferDialog *dialogRef;
    /// BORROW: listener given to `run`, may be null; valid during that call; never deleted here.
    FramebufferDialogListener *ownerRef;
    /// BORROW: label owned by the dialog of `run`; valid during that call.
    FramebufferLabel *folderTextRef;
    /// BORROW: button owned by the dialog of `run`; valid during that call.
    FramebufferButton *filterButtonRef;
    /// BORROW: list owned by the dialog of `run`; valid during that call.
    FramebufferList *entriesRef;
    /// BORROW: text field owned by the dialog of `run`; valid during that call.
    FramebufferTextField *nameFieldRef;
    /// BORROW: button owned by the dialog of `run`; valid during that call.
    FramebufferButton *acceptButtonRef;
    java::String chosen;

    void fill();
    java::String filterText() const;
    java::String resolve(const java::String &name) const;
    bool enterOrAccept(const java::String &name);
    void enter(const java::String &path);
    void redrawBehind() override;
    /// BORROW: `controlRef`: valid during the call; never deleted here.
    bool controlResponded(FramebufferDialog &dialog, FramebufferControl *controlRef,
                          FramebufferResponse response) override;
};

#endif
