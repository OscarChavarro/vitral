#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <X11/StringDefs.h>
#include <X11/Shell.h>
#include <X11/Xaw/List.h>
#include <X11/Xaw/Viewport.h>

#include "gui/xaw/XawFileDialog.h"
#include "gui/xt/XtApplicationHost.h"
#include "gui/xt/XtUiFactory.h"
#include "io/FolderListing.h"
#include "vsdk/toolkit/gui/XtPanelWidgets.h"
#include "vsdk/toolkit/gui/XtWidgetSet.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

namespace {
const int DIALOG_WIDTH = 520;
const int DIALOG_HEIGHT = 420;
}

XawFileDialog::XawFileDialog(XtApplicationHost* host,
                             const java::ArrayList<FileSuffixFilter>& filters)
    : host(host), widgets(host->getPanelWidgets()), filters(filters),
      shell(nullptr), folderLabel(nullptr), list(nullptr), pathField(nullptr),
      done(false), approved(false)
{
}

XawFileDialog::~XawFileDialog()
{
    if ( shell != nullptr ) {
        XtDestroyWidget(shell);
    }
}

XawFileDialog* XawFileDialog::openDialog = nullptr;

bool XawFileDialog::chooseInOpenDialog(const java::String& chosen)
{
    if ( openDialog == nullptr ) {
        return false;
    }
    if ( !chosen.isEmpty() ) {
        openDialog->widgets->setText(openDialog->pathField, chosen);
    }
    openDialog->close(!chosen.isEmpty());
    return true;
}

bool XawFileDialog::showDialog(XtApplicationHost* host,
                               const java::String& title,
                               const java::String& folder,
                               const java::ArrayList<FileSuffixFilter>& filters,
                               java::String& outPath)
{
    XawFileDialog dialog(host, filters);
    dialog.create(title);
    dialog.showFolder(FolderListing::isFolder(folder) ? folder :
                      java::String("."));

    XtPopup(dialog.shell, XtGrabExclusive);
    XtSetKeyboardFocus(dialog.shell, dialog.pathField);

    XtAppContext appContext = XtWidgetToApplicationContext(dialog.shell);
    XawFileDialog* previous = openDialog;
    openDialog = &dialog;
    while ( !dialog.done ) {
        XtAppProcessEvent(appContext, XtIMAll);
    }
    openDialog = previous;
    XtPopdown(dialog.shell);

    if ( dialog.approved ) {
        java::String path = dialog.widgets->getText(dialog.pathField);
        if ( path.isEmpty() ) {
            return false;
        }
        if ( path.charAt(0) != '/' ) {
            path = dialog.folder + "/" + path;
        }
        outPath = path;
    }
    return dialog.approved;
}

void XawFileDialog::create(const java::String& title)
{
    XFontSet fontSet = host->getPanelFontSet();
    shell = host->createDialogShell("fileDialog", transientShellWidgetClass,
                                    title.c_str());
    host->getUiFactory()->getWidgetSet()->setWindowCloseHandler(
        shell, &XawFileDialog::closeRequested, this);

    Widget form = widgets->createPanel(shell, "fileDialogForm", 0, 0,
                                       DIALOG_WIDTH, DIALOG_HEIGHT, true);

    folderLabel = widgets->createLabel(form, "", fontSet,
        XtPanelWidgets::LEFT, 8, 8, DIALOG_WIDTH - 16, 24);

    Arg viewArgs[6]; Cardinal viewN = 0;
    XtSetArg(viewArgs[viewN], XtNx, 8); ++viewN;
    XtSetArg(viewArgs[viewN], XtNy, 36); ++viewN;
    XtSetArg(viewArgs[viewN], XtNwidth, DIALOG_WIDTH - 16); ++viewN;
    XtSetArg(viewArgs[viewN], XtNheight, DIALOG_HEIGHT - 120); ++viewN;
    XtSetArg(viewArgs[viewN], XtNallowVert, True); ++viewN;
    XtSetArg(viewArgs[viewN], XtNforceBars, True); ++viewN;
    Widget view = XtCreateManagedWidget("fileDialogView", viewportWidgetClass,
                                        form, viewArgs, viewN);

    Arg listArgs[5]; Cardinal listN = 0;
    XtSetArg(listArgs[listN], XtNdefaultColumns, 1); ++listN;
    XtSetArg(listArgs[listN], XtNforceColumns, True); ++listN;
    XtSetArg(listArgs[listN], XtNverticalList, True); ++listN;
    XtSetArg(listArgs[listN], XtNinternational, True); ++listN;
    XtSetArg(listArgs[listN], XtNfontSet, fontSet); ++listN;
    list = XtCreateManagedWidget("fileDialogList", listWidgetClass, view,
                                 listArgs, listN);
    XtAddCallback(list, XtNcallback, &XawFileDialog::entrySelected, this);

    pathField = widgets->createTextField(form, "", fontSet, 8,
        DIALOG_HEIGHT - 76, DIALOG_WIDTH - 16, 26,
        &XawFileDialog::pathActivated, this);

    const char* labels[] = { "Open", "Cancel" };
    XtPanelWidgets::ActivateProc callbacks[] = { &XawFileDialog::approve,
                                                 &XawFileDialog::cancel };
    for ( int i = 0; i < 2; i++ ) {
        widgets->createPushButton(form, labels[i], fontSet,
                                  DIALOG_WIDTH - 8 - (2 - i) * 108,
                                  DIALOG_HEIGHT - 40, 100, 28,
                                  callbacks[i], this);
    }
}

void XawFileDialog::showFolder(const java::String& newFolder)
{
    folder = FolderListing::normalizeFolder(newFolder);
    widgets->setLabel(folderLabel, folder);

    java::ArrayList<java::String> folders;
    java::ArrayList<java::String> files;
    FolderListing::list(folder, filters, folders, files);

    entries.clear();
    entries.add("../");
    for ( long i = 0; i < folders.size(); i++ ) {
        entries.add(folders.get(i) + "/");
    }
    entries.addAll(files);
    entryTexts.clear();
    for ( long i = 0; i < entries.size(); i++ ) {
        entryTexts.add(entries.get(i).c_str());
    }
    // XQuartz's older Xaw declares String*, whereas current Xaw uses
    // const char**. XawListChange only reads the entries in either API.
#ifdef __APPLE__
    String* xawEntries = const_cast<String*>(ArrayListStorage::data(entryTexts));
#else
    const char** xawEntries = ArrayListStorage::data(entryTexts);
#endif
    XawListChange(list, xawEntries,
                  static_cast<int>(entryTexts.size()), 0, True);
}

void XawFileDialog::close(bool approve)
{
    approved = approve;
    done = true;
}

void XawFileDialog::entrySelected(Widget, XtPointer clientData,
                                  XtPointer callData)
{
    XawFileDialog* self = static_cast<XawFileDialog*>(clientData);
    XawListReturnStruct* selected = static_cast<XawListReturnStruct*>(callData);
    if ( self == nullptr || selected == nullptr || selected->list_index < 0 ||
         selected->list_index >= static_cast<int>(self->entries.size()) ) {
        return;
    }
    java::String name = self->entries.get(selected->list_index);
    if ( !name.isEmpty() && name.charAt(name.length() - 1) == '/' ) {
        // Changing the list inside its own callback is allowed by Xaw
        self->showFolder(self->folder + "/" + name.substring(0, name.length() - 1));
        self->widgets->setText(self->pathField, "");
    }
    else {
        self->widgets->setText(self->pathField, self->folder + "/" + name);
    }
}

void XawFileDialog::approve(Widget, void* clientData)
{
    static_cast<XawFileDialog*>(clientData)->close(true);
}

void XawFileDialog::cancel(Widget, void* clientData)
{
    static_cast<XawFileDialog*>(clientData)->close(false);
}

void XawFileDialog::pathActivated(Widget, void* clientData)
{
    XawFileDialog* self = static_cast<XawFileDialog*>(clientData);
    java::String path = self->widgets->getText(self->pathField);
    java::String full = !path.isEmpty() && path.charAt(0) == '/' ? path :
        self->folder + "/" + path;
    // A folder typed in the field is opened, as JFileChooser does
    if ( !path.isEmpty() && FolderListing::isFolder(full) ) {
        self->showFolder(full);
        self->widgets->setText(self->pathField, "");
        return;
    }
    self->close(true);
}

void XawFileDialog::closeRequested(void* clientData)
{
    static_cast<XawFileDialog*>(clientData)->close(false);
}
