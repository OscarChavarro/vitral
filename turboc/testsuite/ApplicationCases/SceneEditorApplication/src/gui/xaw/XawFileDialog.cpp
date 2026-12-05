// Xt names its strings and objects as the vitral String and Object
// classes: renamed while its headers are read (see XtIntrinsics.h)
#define String XtString
#define Object XtObject
// First: the X11R6 headers (i.e. Debian 1.1) do not include it themselves
#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <X11/Shell.h>
#include <X11/Xaw/XawInit.h>
#include <X11/Xaw/Form.h>
#include <X11/Xaw/List.h>
#include <X11/Xaw/Viewport.h>
#undef Object
#undef String

#include "vsdk/toolkit/common/VSDK.h"
#include "gui/xaw/XawFileDialog.h"
#include "gui/xt/XtApplicationHost.h"
#include "gui/xt/XtUiFactory.h"
#include "io/FolderListing.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/gui/XtPanelWidgets.h"
#include "vsdk/toolkit/gui/XtWidgetSet.h"
#include "java/util/ArrayList.txx"

static const int DIALOG_WIDTH = 520;
static const int DIALOG_HEIGHT = 420;

// The entries of XawListChange. Older Xaw (Ubuntu 7.04, XQuartz) declares
// String* (char** here, see the String define above), whereas current Xaw
// declares const char**, and XawVersion does not tell them apart. The call
// takes the one conversion that matches; Xaw only reads the entries.
class XawListEntries {
  public:
    XawListEntries(const char** inEntries) : entries(inEntries) { }
    operator char**() const { return (char**)entries; }
    operator const char**() const { return entries; }
  private:
    const char** entries;
};

XawFileDialog::XawFileDialog(XtApplicationHost* host,
                             const ArrayList<FileSuffixFilter>& filters)
    : host(host), widgets(host->getPanelWidgets()), filters(filters),
      shell(NULL), folderLabel(NULL), list(NULL), pathField(NULL),
      done(FALSE), approved(FALSE)
{
}

XawFileDialog::~XawFileDialog()
{
    if ( shell != NULL ) {
        XtDestroyWidget(shell);
    }
}

XawFileDialog* XawFileDialog::openDialog = NULL;

BOOLEAN XawFileDialog::chooseInOpenDialog(const String& chosen)
{
    if ( openDialog == NULL ) {
        return FALSE;
    }
    if ( !chosen.isEmpty() ) {
        openDialog->widgets->setText(openDialog->pathField, chosen);
    }
    openDialog->close(!chosen.isEmpty());
    return TRUE;
}

BOOLEAN XawFileDialog::showDialog(XtApplicationHost* host,
                               const String& title,
                               const String& folder,
                               const ArrayList<FileSuffixFilter>& filters,
                               String& outPath)
{
    XawFileDialog dialog(host, filters);
    dialog.create(title);
    dialog.showFolder(FolderListing::isFolder(folder) ? folder :
                      String("."));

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
        String path = dialog.widgets->getText(dialog.pathField);
        if ( path.isEmpty() ) {
            return FALSE;
        }
        if ( path.charAt(0) != '/' ) {
            path = dialog.folder + "/" + path;
        }
        outPath = path;
    }
    return dialog.approved;
}

void XawFileDialog::create(const String& title)
{
    XFontSet fontSet = host->getPanelFontSet();
    shell = host->createDialogShell("fileDialog", transientShellWidgetClass,
                                    title.c_str());
    host->getUiFactory()->getWidgetSet()->setWindowCloseHandler(
        shell, &XawFileDialog::closeRequested, this);

    Widget form = widgets->createPanel(shell, "fileDialogForm", 0, 0,
                                       DIALOG_WIDTH, DIALOG_HEIGHT, TRUE);

    folderLabel = widgets->createLabel(form, "", fontSet,
        XtPanelWidgets::LEFT, 8, 8, DIALOG_WIDTH - 16, 24);

    // The viewport first asks its parent to grow to the size of the list,
    // and scrolls it only when refused. The panel has no geometry manager,
    // an Xt error ("parent has no geometry manager") with the Xaw of Debian
    // 1.1: the viewport lives in a Form that refuses to resize it.  The Form
    // asks for the size of its children with their borders, so the border
    // is its own and not the viewport's: it never asks the panel to grow
    Arg holderArgs[6]; Cardinal holderN = 0;
    XtSetArg(holderArgs[holderN], XtNx, 8); ++holderN;
    XtSetArg(holderArgs[holderN], XtNy, 36); ++holderN;
    XtSetArg(holderArgs[holderN], XtNwidth, DIALOG_WIDTH - 16); ++holderN;
    XtSetArg(holderArgs[holderN], XtNheight, DIALOG_HEIGHT - 120); ++holderN;
    XtSetArg(holderArgs[holderN], XtNborderWidth, 1); ++holderN;
    XtSetArg(holderArgs[holderN], XtNdefaultDistance, 0); ++holderN;
    Widget holder = XtCreateManagedWidget("fileDialogViewHolder",
        formWidgetClass, form, holderArgs, holderN);

    Arg viewArgs[7]; Cardinal viewN = 0;
    XtSetArg(viewArgs[viewN], XtNborderWidth, 0); ++viewN;
    XtSetArg(viewArgs[viewN], XtNwidth, DIALOG_WIDTH - 16); ++viewN;
    XtSetArg(viewArgs[viewN], XtNheight, DIALOG_HEIGHT - 120); ++viewN;
    XtSetArg(viewArgs[viewN], XtNallowVert, True); ++viewN;
    XtSetArg(viewArgs[viewN], XtNforceBars, True); ++viewN;
    XtSetArg(viewArgs[viewN], XtNresizable, False); ++viewN;
    Widget view = XtCreateManagedWidget("fileDialogView", viewportWidgetClass,
                                        holder, viewArgs, viewN);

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

void XawFileDialog::showFolder(const String& newFolder)
{
    folder = FolderListing::normalizeFolder(newFolder);
    widgets->setLabel(folderLabel, folder);

    ArrayList<String> folders;
    ArrayList<String> files;
    FolderListing::list(folder, filters, folders, files);

    entries.clear();
    entries.add("../");
    long i;
    for ( i = 0; i < folders.size(); i++ ) {
        entries.add(folders.get(i) + "/");
    }
    entries.addAll(files);
    entryTexts.clear();
    for ( i = 0; i < entries.size(); i++ ) {
        entryTexts.add(entries.get(i).c_str());
    }
<<<<<<< Updated upstream
    XawListEntries xawEntries(ArrayListStorage<const char*>::data(entryTexts));
=======
    // XawInit.h defines the version. Older Xaw (i.e. 1.0.3, XawVersion 6700002, of Ubuntu 7.04 and
    // XQuartz) declares String* (XtString* here), whereas current Xaw uses
    // const char**. XawListChange only reads the entries in either API.
#if !defined(XawVersion) || XawVersion <= 6700002L
    XtString* xawEntries = (XtString*)(&entryTexts[0]);
#else
    // ArrayList's legacy data() declaration exposes this as char** even
    // though its elements are const char*.  Xaw only reads the list.
    const char** xawEntries = (const char**)(ArrayListStorage<const char*>::data(entryTexts));
#endif
>>>>>>> Stashed changes
    XawListChange(list, xawEntries,
                  ((int)(entryTexts.size())), 0, True);
}

void XawFileDialog::close(BOOLEAN approve)
{
    approved = approve;
    done = TRUE;
}

void XawFileDialog::entrySelected(Widget, XtPointer clientData,
                                  XtPointer callData)
{
    XawFileDialog* self = ((XawFileDialog*)(clientData));
    XawListReturnStruct* selected = ((XawListReturnStruct*)(callData));
    if ( self == NULL || selected == NULL || selected->list_index < 0 ||
         selected->list_index >= ((int)(self->entries.size())) ) {
        return;
    }
    String name = self->entries.get(selected->list_index);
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
    ((XawFileDialog*)(clientData))->close(TRUE);
}

void XawFileDialog::cancel(Widget, void* clientData)
{
    ((XawFileDialog*)(clientData))->close(FALSE);
}

void XawFileDialog::pathActivated(Widget, void* clientData)
{
    XawFileDialog* self = ((XawFileDialog*)(clientData));
    String path = self->widgets->getText(self->pathField);
    String full = !path.isEmpty() && path.charAt(0) == '/' ? path :
        self->folder + "/" + path;
    // A folder typed in the field is opened, as JFileChooser does
    if ( !path.isEmpty() && FolderListing::isFolder(full) ) {
        self->showFolder(full);
        self->widgets->setText(self->pathField, "");
        return;
    }
    self->close(TRUE);
}

void XawFileDialog::closeRequested(void* clientData)
{
    ((XawFileDialog*)(clientData))->close(FALSE);
}
