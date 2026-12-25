import {
  DialogFormLayout,
  DialogSession,
  Logger,
  VSDK,
  type WidgetDialog,
  type WidgetDialogElement,
} from '@vitral/base';
import { HtmlFileChooser, HtmlFileFilter, HtmlWindow, type HtmlChosenFile } from '@vitral/webgl';
import { HtmlImageControlWindow } from '../gui/html/html-image-control-window';
import type { HtmlCommandExecutor } from '../gui/html/html-command-executor';
import { GuiState } from '../model/gui-state';
import { CommandResult, ExportFormat, GuiEventExecutor } from './gui-event-executor';
import type { HtmlWebGLSceneEditorApplication } from './html-webgl-scene-editor-application';

/**
 * Port of `application.AwtJogl4GuiEventExecutor`.
 *
 * Executes the commands of the GUI of the editor that need the browser (file
 * choosers, the image window, look and feel and language changes, that
 * rebuild the DOM GUI) and repaints the drawing area after each command. The
 * rest of the commands are executed by the technology independent
 * `GuiEventExecutor`.
 *
 * Swing's `JFileChooser` is `HtmlFileChooser` (it browses the `etc` folder of
 * the server, and offers files of the user's computer); a written file is
 * handed to the user as a download. Java's `System.exit` of `IDC_FILE_QUIT`
 * closes the application (see `closeApplication`).
 */
export class HtmlWebGLGuiEventExecutor implements HtmlCommandExecutor {
  private readonly parent: HtmlWebGLSceneEditorApplication;
  private readonly commands: GuiEventExecutor;

  constructor(parent: HtmlWebGLSceneEditorApplication) {
    this.parent = parent;
    this.commands = new GuiEventExecutor(parent.getApplicationModel(), {
      showStatusMessage: (message: string): void => this.showStatusMessage(message),
    });
  }

  private guiState(): GuiState {
    return this.parent.getApplicationModel().getGuiState();
  }

  private showStatusMessage(message: string): void {
    const statusMessage: HTMLElement | null = this.parent.getHtmlModel().getStatusMessage();
    if (statusMessage !== null) {
      statusMessage.textContent = message;
    }
  }

  async executeCommand(label: string, mainWindowWidget: HTMLElement | null): Promise<boolean> {
    const result: CommandResult = this.commands.execute(label);

    if (result === CommandResult.FAILED) {
      return false;
    }
    if (
      result === CommandResult.NOT_HANDLED &&
      !(await this.executeHtmlCommand(label, mainWindowWidget))
    ) {
      return false;
    }

    //-----------------------------------------------------------------
    this.parent.getWebGLController().repaint();
    return true;
  }

  /**
   * Executes the commands that need the browser.
   * @return false if the command failed
   */
  private async executeHtmlCommand(
    label: string,
    _mainWindowWidget: HTMLElement | null,
  ): Promise<boolean> {
    //- FILE ----------------------------------------------------------
    if (label === 'IDC_TOOLS_TANGIBLE_INTERFACE_CLIENT') {
      this.showTangibleInterfaceDialog();
    } else if (label === 'IDC_FILE_QUIT') {
      this.parent.closeApplication();
    } else if (label === 'IDC_IMPORT_OBJECTS_FROM_FILE') {
      const jfc: HtmlFileChooser = HtmlWebGLGuiEventExecutor.fileChooser(
        this.parent.getApplicationModel().getI18nContext()!.getDialogById('scene.import'),
        this.guiState().getReadFolder(),
      );

      const file: HtmlChosenFile | null = await jfc.showOpenDialog();
      if (file !== null) {
        try {
          await this.commands.importObjects(file);

          const parentPath: string | null = file.getParentPath();
          if (parentPath !== null) {
            this.guiState().setReadFolder(parentPath);
          }
        } catch (ex) {
          Logger.reportMessage(
            this,
            VSDK.WARNING,
            'executeCommand',
            'Failed to read file...\n' + ex,
          );
          return false;
        }
      }
    } else if (label === 'IDC_EXPORT_OBJECTS_TO_OBJ') {
      return this.exportObjects(ExportFormat.OBJ);
    } else if (label === 'IDC_EXPORT_OBJECTS_TO_GTS') {
      return this.exportObjects(ExportFormat.GTS);
    } else if (label === 'IDC_EXPORT_OBJECTS_TO_VTK') {
      return this.exportObjects(ExportFormat.VTK);
    }
    //- RENDERING -----------------------------------------------------
    else if (
      label === 'Select palette for depthmap display' ||
      label === 'IDC_RENDERING_SELECTPALETTEDEPTH'
    ) {
      const jfc: HtmlFileChooser = new HtmlFileChooser('./etc/palettes');
      jfc.addChoosableFileFilter(new HtmlFileFilter('gpl', 'gpl Gimp Palettes'));
      const file: HtmlChosenFile | null = await jfc.showOpenDialog();
      if (file !== null) {
        try {
          await this.commands.loadPalette(file);
        } catch {
          console.log('Failed to read file');
          return false;
        }
      }
    } else if (label === 'IDC_RENDERING_RAYTRACING') {
      this.showStatusMessage(
        this.parent.getApplicationModel().getI18nContext()!.getMessage('IDM_COMPUTING_RAYTRACING'),
      );
      await this.parent.doRaytracingImage();
      const htmlModel = this.parent.getHtmlModel();
      if (htmlModel.getImageControlWindow() === null) {
        htmlModel.setImageControlWindow(
          new HtmlImageControlWindow(
            this.parent.getApplicationModel().getRaytracedImage(),
            this.parent.getApplicationModel().getI18nContext(),
            htmlModel.getExecutorPanel()!,
          ),
        );
      } else {
        htmlModel
          .getImageControlWindow()!
          .setImage(this.parent.getApplicationModel().getRaytracedImage());
      }
      htmlModel.getImageControlWindow()!.redrawImage();
    }
    //- CUSTOMIZE -----------------------------------------------------
    else if (label === 'IDC_CUSTOMIZE_LAF_MOTIF') {
      await this.parent.setLookAndFeel('com.sun.java.swing.plaf.motif.MotifLookAndFeel');
    } else if (label === 'IDC_CUSTOMIZE_LAF_JAVA') {
      await this.parent.setLookAndFeel('javax.swing.plaf.metal.MetalLookAndFeel');
    } else if (label === 'IDC_CUSTOMIZE_LAF_GTK') {
      await this.parent.setLookAndFeel('com.sun.java.swing.plaf.gtk.GTKLookAndFeel');
    } else if (label === 'IDC_CUSTOMIZE_LAF_WINDOWS') {
      await this.parent.setLookAndFeel('com.sun.java.swing.plaf.windows.WindowsLookAndFeel');
    } else if (label === 'IDC_CUSTOMIZE_LANGUAGE_ENGLISH') {
      await this.parent.setGuiLanguage(GuiState.languageFile('english'));
    } else if (label === 'IDC_CUSTOMIZE_LANGUAGE_SPANISH') {
      await this.parent.setGuiLanguage(GuiState.languageFile('spanish'));
    }
    return true;
  }

  /**
   * HTML counterpart of `SwingDialogHost.fileChooser`: a chooser with one
   * filter per `fileFilter` child of the `fileChooser` elements of the
   * definition (its binding is the suffix and its label the description).
   * Java takes them from `DialogFormLayout.collectFileFilters`; the
   * `DialogFileFilter`s it gives do not tell their suffix, which
   * `HtmlFileChooser` needs (for the `accept` attribute of the input of
   * local files), so the elements are walked here, with the same kinds.
   */
  private static fileChooser(definition: WidgetDialog | null, folder: string): HtmlFileChooser {
    if (definition === null) throw new TypeError('Missing dialog definition');
    const chooser: HtmlFileChooser = new HtmlFileChooser(folder);
    chooser.setAcceptAllFileFilterUsed(false);
    for (const element of definition.getElements()) {
      if (element.getKind() !== DialogFormLayout.KIND_FILE_CHOOSER) continue;
      for (const filter of element.getChildren()) {
        if (filter.getKind() !== DialogFormLayout.KIND_FILE_FILTER) continue;
        // HtmlFileFilter applies the suffix policy of DialogFileFilter
        chooser.addChoosableFileFilter(
          new HtmlFileFilter(filter.getBinding()!.toLowerCase(), filter.getLabelKey()!),
        );
      }
    }
    return chooser;
  }

  /**
   * HTML counterpart of `SwingDialogHost.form` and of Java's
   * `showTangibleInterfaceDialog` for the shared `tangible.connect`
   * definition: a text field per `textInput` element (labelled by its
   * `labelKey`) and a button per `button` element (see
   * `DialogFormLayout.flattenFormElements`), whose action is handled as in
   * Java. Closing the window closes the dialog session.
   */
  private showTangibleInterfaceDialog(): void {
    const messages = this.parent.getApplicationModel().getI18nContext()!;
    const definition: WidgetDialog | null = messages.getDialogById('tangible.connect');
    const session = new DialogSession(definition!);
    const dialog = new HtmlWindow(messages.getMessage(definition!.getTitleKey()!));
    dialog.getElement().dataset['name'] = definition!.getId() ?? '';
    const content = document.createElement('div');
    content.className = 'scene-editor-tangible-dialog';
    const buttonsPanel = document.createElement('div');
    const fields = new Map<string, HTMLInputElement>();
    const actions = new Map<string, HTMLButtonElement>();
    const onAction = (action: string): void => {
      if (action === 'cancel') {
        dialog.dispose();
        return;
      }
      if (action !== 'connect') return;
      const serviceUrl: string = fields.get('serviceUrl')!.value.trim();
      session.setDraft('serviceUrl', serviceUrl);
      if (serviceUrl === '') return;
      const request: number = session.beginAction();
      if (request < 0) return;
      const button: HTMLButtonElement = actions.get('connect')!;
      button.style.background = '';
      button.textContent = messages.getMessage('IDM_TANGIBLE_INTERFACE_CONNECT');
      this.parent.connectTangibleInterface(serviceUrl, (connected): void => {
        if (!session.completeAction(request)) return;
        if (connected) {
          dialog.dispose();
        } else {
          button.style.background = 'red';
          button.textContent = messages.getMessage(
            'IDM_TANGIBLE_INTERFACE_COULD_NOT_CONNECT_RETRY',
          );
        }
      });
    };
    const addElement = (element: WidgetDialogElement): void => {
      if (element.getKind() === DialogFormLayout.KIND_TEXT_INPUT) {
        const label = document.createElement('label');
        label.textContent = messages.getMessage(element.getLabelKey()!);
        const field = document.createElement('input');
        field.type = 'text';
        field.size = 36;
        field.name = element.getBinding()!;
        fields.set(element.getBinding()!, field);
        label.appendChild(field);
        content.appendChild(label);
      } else {
        const button = document.createElement('button');
        button.type = 'button';
        button.textContent = messages.getMessage(element.getLabelKey()!);
        button.name = element.getAction()!;
        actions.set(element.getAction()!, button);
        button.onclick = (): void => onAction(element.getAction()!);
        buttonsPanel.appendChild(button);
      }
    };
    for (const element of DialogFormLayout.flattenFormElements(definition!)) addElement(element);
    dialog.getContent().append(content, buttonsPanel);
    dialog.addCloseListener((): void => session.close());
    fields.get('serviceUrl')!.value = this.parent.getTangibleServiceUrl();
    dialog.setVisible(true);
  }

  private async exportObjects(format: ExportFormat): Promise<boolean> {
    const jfc: HtmlFileChooser = new HtmlFileChooser(this.guiState().getWriteFolder());
    const fileName: string | null = await jfc.showSaveDialog('Save');

    if (fileName !== null) {
      try {
        await this.commands.exportObjects(fileName, format);
      } catch (ex) {
        Logger.reportMessage(this, VSDK.WARNING, 'execute', 'Failed to write file...\n' + ex);
        return false;
      }
    }
    return true;
  }

  /**
   * Java's `executeCommand(String)` (the `CommandListener` contract): executes
   * a command of the technology independent `GuiEventExecutor`. TypeScript can
   * not overload one name with two results (this one answers at once, the
   * other one a promise), so it has its own name.
   * @param commandId identifier of the command (`IDC_*`)
   * @return true if the command was executed
   */
  executeModelCommand(commandId: string): boolean {
    return this.commands.executeCommand(commandId);
  }
}
