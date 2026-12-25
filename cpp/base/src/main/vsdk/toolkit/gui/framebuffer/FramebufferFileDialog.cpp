#include "java/io/File.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/framebuffer/FramebufferButton.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferFileDialog.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferLabel.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferList.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferTextField.h"

// Tags of the list rows: the parent folder, subfolders and files.
static constexpr long PARENT_ROW = 0;
static constexpr long FOLDER_ROW = 1;
static constexpr long FILE_ROW = 2;

FramebufferFileDialog::FramebufferFileDialog(const java::String &text, bool saving)
    : title(text), save(saving), folder("."), filterIndex(-1), acceptLabel(saving ? "Save" : "Open"),
      cancelLabel("Cancel"), folderLabel("Folder:"), fileNameLabel("File name:"), filterLabel("Filter:"),
      dialogRef(nullptr), ownerRef(nullptr), folderTextRef(nullptr), filterButtonRef(nullptr), entriesRef(nullptr),
      nameFieldRef(nullptr), acceptButtonRef(nullptr) {}

FramebufferFileDialog::~FramebufferFileDialog() {
    for (long i = 0; i < filters.size(); i++) {
        delete filters.get(i);
    }
}

void
FramebufferFileDialog::addFilter(const DialogFileFilter &filter) {
    filters.add(new DialogFileFilter(filter));
}

void
FramebufferFileDialog::setFolder(const java::String &path) {
    folder = normalize(java::File(path).getAbsolutePath());
}

void
FramebufferFileDialog::setLabels(const java::String &accept, const java::String &cancel, const java::String &place,
                                 const java::String &fileName, const java::String &filter) {
    acceptLabel = accept;
    cancelLabel = cancel;
    folderLabel = place;
    fileNameLabel = fileName;
    filterLabel = filter;
}

java::String
FramebufferFileDialog::normalize(const java::String &path) {
    java::ArrayList<java::String> parts;
    int start = 0;
    for (int i = 0; i <= path.length(); i++) {
        if (i < path.length() && path.charAt(i) != '/') {
            continue;
        }
        java::String part = path.substring(start, i);
        start = i + 1;
        if (part.isEmpty() || part.equals(".")) {
            continue;
        }
        if (part.equals("..")) {
            if (parts.size() > 0) {
                parts.remove(parts.size() - 1);
            }
            continue;
        }
        parts.add(part);
    }
    java::String result("");
    for (long partIndex = 0; partIndex < parts.size(); partIndex++) {
        const java::String &part = parts.get(partIndex);
        result += "/";
        result += part;
    }
    return result.isEmpty() ? java::String("/") : result;
}

java::String
FramebufferFileDialog::filterText() const {
    if (filterIndex < 0 || filters.size() == 0) {
        return filterLabel + " *";
    }
    return filterLabel + " " + filters.get(filterIndex)->description();
}

java::String
FramebufferFileDialog::resolve(const java::String &name) const {
    if (name.startsWith("/")) {
        return normalize(name);
    }
    return normalize(folder + "/" + name);
}

static void
sortNames(java::ArrayList<java::String> &names) {
    for (int i = 1; i < (int)names.size(); i++) {
        java::String value = names.get(i);
        int k = i - 1;
        while (k >= 0 && names.get(k).compareTo(value) > 0) {
            names.get(k + 1) = names.get(k);
            k--;
        }
        names.get(k + 1) = value;
    }
}

void
FramebufferFileDialog::fill() {
    java::ArrayList<java::String> names = java::File(folder).list();
    java::ArrayList<java::String> folders;
    java::ArrayList<java::String> files;
    for (long i = 0; i < names.size(); i++) {
        const java::String &name = names.get(i);
        if (name.isEmpty() || name.charAt(0) == '.') {
            continue;
        }
        java::String path = resolve(name);
        bool directory = java::File(path).isDirectory();
        if (directory) {
            folders.add(name);
        } else if (filterIndex < 0 || filters.get(filterIndex)->accepts(path, false)) {
            files.add(name);
        }
    }
    sortNames(folders);
    sortNames(files);
    entriesRef->clear();
    if (!folder.equals("/")) {
        entriesRef->add("../", 0, PARENT_ROW);
    }
    for (long nameIndex = 0; nameIndex < folders.size(); nameIndex++) {
        const java::String &name = folders.get(nameIndex);
        entriesRef->add(name + "/", 0, FOLDER_ROW);
    }
    for (long nameIndex = 0; nameIndex < files.size(); nameIndex++) {
        const java::String &name = files.get(nameIndex);
        entriesRef->add(name, 0, FILE_ROW);
    }
    folderTextRef->setText(folder);
    filterButtonRef->setLabel(filterText());
}

void
FramebufferFileDialog::enter(const java::String &path) {
    folder = normalize(path);
    fill();
    nameFieldRef->setText("");
    dialogRef->redraw(folderTextRef);
    dialogRef->redraw(entriesRef);
    dialogRef->redraw(nameFieldRef);
}

// Returns true when the name was accepted as the chosen file.
bool
FramebufferFileDialog::enterOrAccept(const java::String &name) {
    java::String trimmed = name.trim();
    if (trimmed.isEmpty()) {
        return false;
    }
    java::String path = resolve(trimmed);
    java::File file(path);
    if (file.isDirectory()) {
        enter(path);
        return false;
    }
    if (!save && !file.exists()) {
        return false;
    }
    chosen = path;
    return true;
}

void
FramebufferFileDialog::redrawBehind() {
    if (ownerRef) {
        ownerRef->redrawBehind();
    }
}

bool
FramebufferFileDialog::controlResponded(FramebufferDialog &box, FramebufferControl *controlRef,
                                        FramebufferResponse response) {
    if (controlRef == entriesRef) {
        int row = entriesRef->getLead();
        if (row < 0) {
            return true;
        }
        long kind = entriesRef->tagAt(row);
        java::String name = entriesRef->textAt(row);
        if (response == FramebufferResponse::Changed) {
            if (kind == FILE_ROW) {
                nameFieldRef->setText(name);
                box.redraw(nameFieldRef);
            }
            return true;
        }
        if (kind == PARENT_ROW) {
            enter(folder + "/..");
        } else if (kind == FOLDER_ROW) {
            enter(folder + "/" + name.substring(0, name.length() - 1));
        } else if (enterOrAccept(name)) {
            box.close(acceptButtonRef);
        }
        return true;
    }
    if (controlRef == filterButtonRef && response == FramebufferResponse::Activated) {
        // Every file, then each filter.
        filterIndex = filterIndex + 1 < (int)filters.size() ? filterIndex + 1 : -1;
        fill();
        box.redraw(filterButtonRef);
        box.redraw(entriesRef);
        return true;
    }
    if ((controlRef == nameFieldRef || controlRef == acceptButtonRef) && response == FramebufferResponse::Activated) {
        if (enterOrAccept(nameFieldRef->getText())) {
            box.close(acceptButtonRef);
        }
        return true;
    }
    return false;
}

bool
FramebufferFileDialog::run(Framebuffer &surface, FramebufferInput &input, const FramebufferTheme &theme,
                           FramebufferDialogListener *listenerRef, java::String &path) {
    FramebufferDialog box(title);
    dialogRef = &box;
    ownerRef = listenerRef;
    box.setMinimumSize(56, 27);
    box.add(new FramebufferLabel(folderLabel));
    // The path alone, without its beginning when it is too long.
    folderTextRef = static_cast<FramebufferLabel *>(box.add(new FramebufferLabel("")));
    folderTextRef->setElideLeft(true);
    filterButtonRef = new FramebufferButton(filterText(), "filter");
    box.add(filterButtonRef);
    entriesRef = static_cast<FramebufferList *>(box.add(new FramebufferList(50, 12, false)));
    box.add(new FramebufferLabel(fileNameLabel));
    nameFieldRef = static_cast<FramebufferTextField *>(box.add(new FramebufferTextField("", 50)));
    acceptButtonRef = box.addButton(new FramebufferButton(acceptLabel, "accept"), true);
    box.addButton(new FramebufferButton(cancelLabel, "cancel"), false, true);
    fill();
    box.setFocus(save ? static_cast<FramebufferControl *>(nameFieldRef) : entriesRef);
    chosen = "";
    /// BORROW: result of `FramebufferDialog::run`; valid in this function; never deleted here.
    FramebufferButton *answerRef = box.run(surface, input, theme, this);
    const bool accepted = answerRef == acceptButtonRef;
    // The dialog and its controls end with this call
    dialogRef = nullptr;
    ownerRef = nullptr;
    folderTextRef = nullptr;
    filterButtonRef = nullptr;
    entriesRef = nullptr;
    nameFieldRef = nullptr;
    acceptButtonRef = nullptr;
    if (!accepted || chosen.isEmpty()) {
        return false;
    }
    path = chosen;
    return true;
}
