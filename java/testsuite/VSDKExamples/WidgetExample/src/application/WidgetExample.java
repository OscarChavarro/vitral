/*
 * To change this template, choose Tools | Templates
 * and open the template in the editor.
 */
package application;

// Basic Java classes
import java.io.FileInputStream;

// Awt/Swing classes
import java.awt.Dimension;
import java.awt.GridLayout;
import java.awt.BorderLayout;
import javax.swing.JPanel;
import javax.swing.JFrame;
import javax.swing.JScrollPane;
import javax.swing.JMenuBar;
import javax.swing.border.TitledBorder;

// VSDK classes
import vsdk.toolkit.gui.widget.Widget;
import vsdk.toolkit.gui.widget.WidgetDialog;
import vsdk.toolkit.io.gui.GuiPersistence;
import vsdk.toolkit.render.swing.SwingGuiRenderer;

public class WidgetExample {

    // Application GUI
    private Widget gui;
    private String languageGuiFile;
    private JFrame mainWindowWidget;
    private WidgetEventExecutor executor;

    /**
     * @param args the command line arguments
     */
    public static void main(String[] args) {
        WidgetExample instance = new WidgetExample();
        instance.createGUI();
    }

    public WidgetExample() {
        executor = new WidgetEventExecutor();
    }

    public void createGUI() {
        languageGuiFile = "./etc/english.json";

        mainWindowWidget = new JFrame("VITRAL Widget Example");

        mainWindowWidget.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);

        try {
            gui = GuiPersistence.importAquynzaGui(
                new FileInputStream(languageGuiFile), ".");
            //System.out.println(gui);
        } catch (Exception e) {
            System.err.println("Fatal error: can not open GUI file");
            e.printStackTrace();
            System.exit(0);
        }
        JMenuBar menubar;
        menubar = SwingGuiRenderer.buildMenubar(gui, null, executor);

        Dimension d = new Dimension(800, 800);
        JPanel workspace = new JPanel();
        //workspace.setPreferredSize(new Dimension(400, mainWindowWidget.getHeight()));



        JPanel p = new JPanel();
        p.setLayout(new GridLayout(gui.getDialogList().size(), 1));
        //p.setPreferredSize(new Dimension(300, 800));
        //p.setBackground(Color.WHITE);

        TitledBorder tb = new TitledBorder("Applications");
        TitledBorder tb2 = new TitledBorder("Workspace");
        p.setBorder(tb);
        //p.setBackground(Color.WHITE);
        workspace.setBorder(tb2);

        /*
         * Dialog english.json file construction
         */
        for (int i = 0; i < gui.getDialogList().size(); i++) {
            p.add(buildDialogGui(gui.getDialogList().get(i)));
        }
        JScrollPane scrollPane = new JScrollPane();
        scrollPane.getViewport().add(p);
        mainWindowWidget.add(workspace,BorderLayout.CENTER);
        mainWindowWidget.add(scrollPane,BorderLayout.EAST);
        mainWindowWidget.setJMenuBar(menubar);
        mainWindowWidget.setPreferredSize(d);
        mainWindowWidget.pack();
        mainWindowWidget.setVisible(true);
    }

    public JPanel buildDialogGui(WidgetDialog d) {
        JPanel pan = SwingGuiRenderer.buildDialog(d, gui, executor);
        if (d.getChildren().isEmpty() || d.getChildren() == null) {
            return pan;
        } else {
            for (int j = 0; j < d.getChildren().size(); j++) {
                JPanel panel = null;
                WidgetDialog dial = (WidgetDialog) d.getChildren().get(j);
                panel = buildDialogGui(dial);
                pan.add(panel);
            }
        }
        return pan;
    }

    public Widget getGui() {
        return gui;
    }
}
