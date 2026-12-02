// Xt names its strings and objects as the vitral String and Object
// classes: renamed while its headers are read (see XtIntrinsics.h)
#define String XtString
#define Object XtObject
// First: the X11R6 headers (i.e. Debian 1.1) do not include it themselves
#include <X11/Intrinsic.h>
#include <X11/Shell.h>
#include <Xm/Xm.h>
#include <Xm/FileSB.h>
#undef Object
#undef String

#include "vsdk/toolkit/common/VSDK.h"
#include "gui/xm/XmFileDialog.h"
#include "gui/xt/XtApplicationHost.h"
#include "gui/xt/XtUiFactory.h"
#include "io/FolderListing.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/gui/XmWidgetSupport.h"
#include "vsdk/toolkit/gui/XtWidgetSet.h"
#include "vsdk/toolkit/gui/XtEventQueue.h"
#include "vsdk/toolkit/gui/XtTextEncoding.h"
#include "java/util/ArrayList.txx"

static const int DIALOG_WIDTH = 520;
static const int DIALOG_HEIGHT = 420;

static String withoutTrailingSlash(const String& folder)
{
    if ( folder.length() > 1 && folder.charAt(folder.length() - 1) == '/' ) {
        return folder.substring(0, folder.length() - 1);
    }
    return folder;
}

XmFileDialog* XmFileDialog::openDialog = NULL;

BOOLEAN XmFileDialog::chooseInOpenDialog(const String& chosen)
{
    if ( openDialog == NULL ) {
        return FALSE;
    }
    openDialog->approved = !chosen.isEmpty();
    if ( openDialog->approved ) {
        openDialog->path = chosen;
    }
    openDialog->done = TRUE;
    return TRUE;
}

XmFileDialog::XmFileDialog(const ArrayList<FileSuffixFilter>& filters)
    : filters(filters), shell(NULL), box(NULL), done(FALSE),
      approved(FALSE), listedFolder(".")
{
}

XmFileDialog::~XmFileDialog()
{
    if ( shell != NULL ) {
        XtDestroyWidget(shell);
    }
}

#ifdef LesstifVersion
/*
LessTif (i.e. 0.76 on Debian 1.1) crashes when an XmFileSelectionBox is
destroyed, even one never shown, and when the dialog was on the screen the
whole X session of the user goes down with it. So the dialog is created
once and only hidden between uses: its shell is a popup of an application
shell of its own, never destroyed, as the editor window (its usual parent)
is replaced when the drawing technology changes and destroyed at the end.
*/
static XmFileDialog* keptDialog = NULL;

/**
@return the shell, invisible and never destroyed, holding the kept dialog
*/
static Widget keptDialogParent()
{
    static Widget parent = NULL;
    if ( parent != NULL ) {
        return parent;
    }
    XtAppContext appContext = XtEventQueue::getApplicationContext();
    Display** displays = NULL;
    Cardinal displayCount = 0;
    XtGetDisplays(appContext, &displays, &displayCount);
    if ( displayCount == 0 ) {
        return NULL;
    }
    Arg args[3]; Cardinal n = 0;
    XtSetArg(args[n], XtNwidth, 1); ++n;
    XtSetArg(args[n], XtNheight, 1); ++n;
    XtSetArg(args[n], XtNmappedWhenManaged, False); ++n;
    parent = XtAppCreateShell("fileDialogs", "FileDialogs",
                              applicationShellWidgetClass, displays[0],
                              args, n);
    XtFree((char*)displays);
    XtRealizeWidget(parent);
    return parent;
}
#endif

BOOLEAN XmFileDialog::showDialog(XtApplicationHost* host,
                              const String& title,
                              const String& folder,
                              const ArrayList<FileSuffixFilter>& filters,
                              String& outPath)
{
    const String startFolder = FolderListing::isFolder(folder) ? folder :
        String(".");
#ifdef LesstifVersion
    if ( keptDialog == NULL ) {
        keptDialog = new XmFileDialog(filters);
        keptDialog->create(host, title, startFolder);
    }
    else {
        keptDialog->reuse(title, startFolder, filters);
    }
    XmFileDialog& dialog = *keptDialog;
#else
    XmFileDialog dialog(filters);
    dialog.create(host, title, startFolder);
#endif

    XtPopup(dialog.shell, XtGrabExclusive);
    XmProcessTraversal(XmFileSelectionBoxGetChild(dialog.box, XmDIALOG_TEXT),
                       XmTRAVERSE_CURRENT);

    XtAppContext appContext = XtWidgetToApplicationContext(dialog.shell);
    XmFileDialog* previous = openDialog;
    openDialog = &dialog;
    while ( !dialog.done ) {
        XtAppProcessEvent(appContext, XtIMAll);
    }
    openDialog = previous;
    XtPopdown(dialog.shell);

    if ( dialog.approved ) {
        outPath = dialog.path;
    }
    return dialog.approved;
}

void XmFileDialog::reuse(const String& title, const String& folder,
                         const ArrayList<FileSuffixFilter>& newFilters)
{
    filters = newFilters;
    done = FALSE;
    approved = FALSE;
    path = String();
    const String shownTitle = XtTextEncoding::toLocale(title);
    XtVaSetValues(shell, XtNtitle, shownTitle.c_str(), NULL);
    XmString okLabel = XmWidgetSupport::createString(title);
    // Setting the folder lists it again, with the new filters
    XmString directory = XmWidgetSupport::createString(
        FolderListing::normalizeFolder(folder));
    XtVaSetValues(box, XmNokLabelString, okLabel, XmNdirectory, directory,
                  NULL);
    XmStringFree(okLabel);
    XmStringFree(directory);
}

void XmFileDialog::create(XtApplicationHost* host, const String& title,
                          const String& folder)
{
#ifdef LesstifVersion
    // In the shell of its own (see keptDialog), with the default visual
    const String shownTitle = XtTextEncoding::toLocale(title);
    Arg shellArgs[1];
    XtSetArg(shellArgs[0], XtNtitle, shownTitle.c_str());
    shell = XtCreatePopupShell("fileDialog", transientShellWidgetClass,
                               keptDialogParent(), shellArgs, 1);
#else
    shell = host->createDialogShell("fileDialog", transientShellWidgetClass,
                                    title.c_str());
#endif
    host->getUiFactory()->getWidgetSet()->setWindowCloseHandler(
        shell, &XmFileDialog::closeRequested, this);

    XmString directory = XmWidgetSupport::createString(
        FolderListing::normalizeFolder(folder));
    XmString okLabel = XmWidgetSupport::createString(title);
    XmRenderTable fonts = XmWidgetSupport::createRenderTable(
        shell, host->getPanelFontSet());
    Arg args[12]; Cardinal n = 0;
    XtSetArg(args[n], XmNwidth, DIALOG_WIDTH); ++n;
    XtSetArg(args[n], XmNheight, DIALOG_HEIGHT); ++n;
    XtSetArg(args[n], XmNdirectory, directory); ++n;
    XtSetArg(args[n], XmNokLabelString, okLabel); ++n;
    XtSetArg(args[n], XmNfileSearchProc, &XmFileDialog::searchFiles); ++n;
    // The search procedure finds the dialog here
    XtSetArg(args[n], XmNuserData, this); ++n;
#if XmVersion >= 2000
    // Motif 1.2 (i.e. LessTif 0.76) has neither: it shows the hidden files
    // and absolute paths
    XtSetArg(args[n], XmNfileFilterStyle, XmFILTER_HIDDEN_FILES); ++n;
    XtSetArg(args[n], XmNpathMode, XmPATH_MODE_RELATIVE); ++n;
#endif
    if ( fonts != NULL ) {
        XtSetArg(args[n], XmNbuttonRenderTable, fonts); ++n;
        XtSetArg(args[n], XmNlabelRenderTable, fonts); ++n;
        XtSetArg(args[n], XmNtextRenderTable, fonts); ++n;
    }
    box = XmCreateFileSelectionBox(shell, ((char*)("fileSelection")),
                                   args, n);
    XmStringFree(directory);
    XmStringFree(okLabel);
    if ( fonts != NULL ) {
        XmRenderTableFree(fonts);
    }
    XtUnmanageChild(XmFileSelectionBoxGetChild(box, XmDIALOG_HELP_BUTTON));
    // The filters are the ones of the application, not a pattern to edit
    XtUnmanageChild(XmFileSelectionBoxGetChild(box, XmDIALOG_FILTER_LABEL));
    XtUnmanageChild(XmFileSelectionBoxGetChild(box, XmDIALOG_FILTER_TEXT));
    XtAddCallback(box, XmNokCallback, &XmFileDialog::approve, this);
    XtAddCallback(box, XmNcancelCallback, &XmFileDialog::cancel, this);
    XtManageChild(box);
}

/**
Lists the files of the folder being shown that the filters accept: the
file list of the box, as its default procedure does with its pattern.
*/
void XmFileDialog::searchFiles(Widget box, XtPointer callData)
{
    XmFileSelectionBoxCallbackStruct* search =
        ((XmFileSelectionBoxCallbackStruct*)(callData));
    XtPointer userData = NULL;
    XtVaGetValues(box, XmNuserData, &userData, NULL);
    XmFileDialog* self = ((XmFileDialog*)(userData));

    String folder = withoutTrailingSlash(
        XmWidgetSupport::toText(search->dir));
    if ( self != NULL ) {
        self->listedFolder = folder;
    }
    ArrayList<String> folders;
    ArrayList<String> files;
    // No temporary list in the conditional: gcc 2.7.2 crashes on it
    ArrayList<FileSuffixFilter> noFilters;
    const ArrayList<FileSuffixFilter>& filters =
        self != NULL ? self->filters : noFilters;
    FolderListing::list(folder, filters, folders, files);

    ArrayList<XmString> items;
    long i;
    for ( i = 0; i < files.size(); i++ ) {
        // Relative to the folder, as the path mode of the box asks
        items.add(XmWidgetSupport::createString(files.get(i)));
    }
    XtVaSetValues(box,
                  XmNfileListItems, items.isEmpty() ? NULL : ArrayListStorage<XmString>::data(items),
                  XmNfileListItemCount, ((int)(items.size())),
                  XmNlistUpdated, True, NULL);
    for ( i = 0; i < items.size(); i++ ) {
        XmStringFree(items.get(i));
    }
}

void XmFileDialog::approve(Widget, XtPointer clientData, XtPointer callData)
{
    XmFileDialog* self = ((XmFileDialog*)(clientData));
    XmFileSelectionBoxCallbackStruct* selection =
        ((XmFileSelectionBoxCallbackStruct*)(callData));
    String chosen = XmWidgetSupport::toText(selection->value);
    if ( chosen.isEmpty() ) {
        return;
    }
    // Relative to the folder being listed. Not to the dir of the callback
    // data: LessTif (i.e. 0.76 on Debian 1.1) calls the OK callback with the
    // data of a selection box, without the fields of a file selection box
    if ( chosen.charAt(0) != '/' ) {
        chosen = self->listedFolder + "/" + chosen;
    }
    // A folder typed in the field is opened, as JFileChooser does
    if ( FolderListing::isFolder(chosen) ) {
        XmString directory = XmWidgetSupport::createString(
            FolderListing::normalizeFolder(chosen));
        XtVaSetValues(self->box, XmNdirectory, directory, NULL);
        XmStringFree(directory);
        return;
    }
    self->path = chosen;
    self->approved = TRUE;
    self->done = TRUE;
}

void XmFileDialog::cancel(Widget, XtPointer clientData, XtPointer)
{
    XmFileDialog* self = ((XmFileDialog*)(clientData));
    self->approved = FALSE;
    self->done = TRUE;
}

void XmFileDialog::closeRequested(void* clientData)
{
    XmFileDialog* self = ((XmFileDialog*)(clientData));
    self->approved = FALSE;
    self->done = TRUE;
}
