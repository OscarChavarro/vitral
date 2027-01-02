package viewer;

import java.util.ArrayList;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Bounds2Di;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspPartitionLine;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.doom.DoomMapSurfaces;
import vsdk.toolkit.gui.AwtSystem;
import vsdk.toolkit.gui.viewer.doom.DoomViewerPlanView;
import vsdk.toolkit.media.doom.DoomMapMedia;
import vsdk.toolkit.render.BinaryTreeLayout;
import vsdk.toolkit.render.doom.DoomBspTreeSource;
import vsdk.toolkit.render.jogl.Jogl4DoomBspNodeRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomImageRenderer;
import vsdk.toolkit.render.jogl.doom.Jogl4DoomSurfaceListRenderer;

/**
Java port of the `DoomMapNodeViewer` of the TypeScript WebGL port.

The nodes of the BSP of a map of the Doom engine in the scene of the map that `DoomMapViewer` shows. It keeps the nodes
of the map as a binary tree (`DoomBspTree`), with its root and its drawing (`BinaryTreeLayout`), and the box of the
vertices of the map (`DoomMap.calculateVertexBounds`), which is the window of the partition lines.

With one node selected it draws the map itself, in two parts: the sub sectors of the subtree of the node
(`DoomBspTree.getSubtreeLeaves`, `DoomMapSurfaces.ofLeaves`) with their surfaces and images and without wires, whatever
the configuration of the viewer says, and the rest of the map (`DoomMapSurfaces.withoutLeaves`) as the configuration
says, which in the plan view of the nodes is only its wires. Over them it draws the figure of the node
(`DoomBspNodePainter`, with `Jogl4DoomBspNodeRenderer`): the frames of the boxes of its children, of the colors of
their boxes in the drawing of the tree, its partition line clipped to the box of the vertices (`DoomBspPartitionLine`),
and the arrow of its direction from the square of its origin, over the highest ceiling of the map. With all of them
selected it does the same with the root of the tree, the node where the engine starts to walk the BSP, whose subtree is
the whole map. The number of the root says `(root)`.

It puts a camera over the selection in a plan view (`DoomViewerPlanView`) that frames the whole map, or the boxes of the
children of the selected node with what is around them.
*/
public class DoomMapNodeViewer
{
    /// The distance from the boxes of a node to the side of the box that the view frames, in map units
    public static final double NODE_MARGIN = 256.0;
    private static final int NONE = -2;
    private static final int ALL = -1;

    private final Jogl4DoomBspNodeRenderer renderer;
    private DoomMap map;
    private DoomMapMedia media;
    private Jogl4DoomImageRenderer images;
    private DoomBspTree tree;
    private BinaryTreeLayout layout;
    private Bounds2Di window;
    /// The height of the plane of the figures: the highest ceiling of the map
    private double height;
    private int selected;
    /// The part of the partition line of the drawn node in the window, or null
    private DoomBspPartitionLine partition;
    /// The surfaces of the subtree of the drawn node, and those of the rest of the map, or null
    private Jogl4DoomSurfaceListRenderer subtree;
    private Jogl4DoomSurfaceListRenderer rest;
    /// The renderers of a selection before, whose GPU copies are released with the next frame
    private final ArrayList<Jogl4DoomSurfaceListRenderer> stale;

    public DoomMapNodeViewer()
    {
        renderer = new Jogl4DoomBspNodeRenderer(AwtSystem::calculateLabelImage);
        map = null;
        media = null;
        images = null;
        tree = null;
        layout = null;
        window = null;
        height = 0.0;
        selected = NONE;
        partition = null;
        subtree = null;
        rest = null;
        stale = new ArrayList<Jogl4DoomSurfaceListRenderer>();
    }

    /**
    Takes the nodes of a map, none of them selected
    @param inImages the images of the map, as its renderer has them, which must outlive the selection
    */
    public void setMap(DoomMap inMap, DoomMapMedia inMedia, Jogl4DoomImageRenderer inImages)
    {
        unselectAll();
        map = inMap;
        media = inMedia;
        images = inImages;
        tree = new DoomBspTree(inMap.getNodes());
        layout = new BinaryTreeLayout(new DoomBspTreeSource(tree));
        window = inMap.calculateVertexBounds();
        double highest = 0.0;
        for ( int i = 0; i < inMap.getSectors().size(); i++ ) {
            final int ceiling = inMap.getSectors().get(i).getCeilingHeight();
            highest = i == 0 ? ceiling : Math.max(highest, ceiling);
        }
        height = highest;
    }

    /**
    The tree of the nodes of the map, or null before a map
    */
    public DoomBspTree getTree()
    {
        return tree;
    }

    public void selectAllNodes()
    {
        unselectAll();
        selected = ALL;
        prepareTheDrawnNode();
    }

    /**
    Selects only a node, by its index among the nodes of the map; an index out of them selects none
    */
    public void selectNode(int index)
    {
        unselectAll();
        if ( tree == null || index < 0 || index >= tree.getNumberOfNodes() ) {
            return;
        }
        selected = index;
        prepareTheDrawnNode();
    }

    /**
    The partition line and the surfaces of the subtree of the drawn node
    */
    private void prepareTheDrawnNode()
    {
        final int index = getDrawnIndex();
        if ( index < 0 || map == null || media == null || images == null ) {
            return;
        }
        partition = DoomBspPartitionLine.clip(tree.getNode(index), window);
        final ArrayList<Integer> leaves = tree.getSubtreeLeaves(index);
        subtree = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.ofLeaves(map, media, leaves), images);
        rest = new Jogl4DoomSurfaceListRenderer(DoomMapSurfaces.withoutLeaves(map, media, leaves), images);
    }

    public void unselectAll()
    {
        selected = NONE;
        partition = null;
        if ( subtree != null ) {
            stale.add(subtree);
        }
        if ( rest != null ) {
            stale.add(rest);
        }
        subtree = null;
        rest = null;
    }

    public boolean hasSelection()
    {
        return selected != NONE;
    }

    /**
    Whether a node is drawn, so that this viewer draws the map
    */
    public boolean drawsTheMap()
    {
        return subtree != null && rest != null;
    }

    /**
    Whether a node, or all of them with -1, is what is selected
    */
    public boolean isSelected(int node)
    {
        return hasSelection() && selected == (node < 0 ? ALL : node);
    }

    /**
    The selected node, when there is only one, or null
    */
    public DoomBspNode getSelectedNode()
    {
        return tree == null || selected < 0 ? null : tree.getNode(selected);
    }

    /**
    The index of the node that is drawn: the selected one, the root of the tree when all of them are selected, or
    NO_NODE
    */
    public int getDrawnIndex()
    {
        if ( tree == null || selected == NONE ) {
            return DoomBspTree.NO_NODE;
        }
        return selected == ALL ? tree.getRoot() : selected;
    }

    /**
    Whether a wall of the subtree of the drawn node scrolls
    */
    public boolean hasScrollingSurfaces()
    {
        return subtree != null && subtree.hasScrollingSurfaces();
    }

    /**
    Whether an image of the subtree of the drawn node is animated
    */
    public boolean hasAnimatedImages()
    {
        return subtree != null && subtree.hasAnimatedImages();
    }

    /**
    Puts a camera over the selected nodes, looking down.
    @param minimum the lower corner of the map
    @param maximum the upper corner of the map
    */
    public void lookFromAbove(Camera camera, Vector3Dd minimum, Vector3Dd maximum)
    {
        final DoomBspNode node = getSelectedNode();
        if ( node == null ) {
            DoomViewerPlanView.frame(camera, minimum, maximum);
            return;
        }
        final Bounds2Di right = node.getRightBounds();
        final Bounds2Di left = node.getLeftBounds();
        DoomViewerPlanView.frame(camera,
            new Vector3Dd(Math.min(right.getMinimum().x(), left.getMinimum().x()) - NODE_MARGIN,
                Math.min(right.getMinimum().y(), left.getMinimum().y()) - NODE_MARGIN, minimum.z()),
            new Vector3Dd(Math.max(right.getMaximum().x(), left.getMaximum().x()) + NODE_MARGIN,
                Math.max(right.getMaximum().y(), left.getMaximum().y()) + NODE_MARGIN, maximum.z()));
    }

    /**
    Draws the map with the subtree of the drawn node: first the subtree with its surfaces, so that the rest of the map,
    drawn as the configuration says, is hidden behind it and not over it. PRE: an OpenGL 4 context is current.
    @param quality the configuration of the rest of the map
    @param tic the tic of the animations of the images, from 0
    */
    public void drawMap(GL4 gl, Camera camera, RendererConfiguration quality, int tic)
    {
        releaseStale(gl);
        if ( subtree == null || rest == null ) {
            return;
        }
        subtree.draw(gl, camera, surfacesOf(quality), tic);
        rest.draw(gl, camera, quality, tic);
    }

    /**
    Draws the figure of the drawn node over what was drawn before, or nothing. PRE: an OpenGL 4 context is current.
    */
    public void draw(GL4 gl, Camera camera)
    {
        final int index = getDrawnIndex();
        if ( tree == null || index < 0 ) {
            return;
        }
        renderer.draw(gl, camera, index, index == tree.getRoot(), tree.getNode(index), partition, height,
            layout.getChildColor(index, 0), layout.getChildColor(index, 1));
    }

    /**
    The configuration of the subtree: the one of the viewer, with its surfaces and nothing else
    */
    private static RendererConfiguration surfacesOf(RendererConfiguration quality)
    {
        final RendererConfiguration surfaces = new RendererConfiguration();
        surfaces.clone(quality);
        surfaces.setSurfaces(true);
        surfaces.setWires(false);
        surfaces.setPoints(false);
        surfaces.setBoundingVolume(false);
        surfaces.setNormals(false);
        surfaces.setTrianglesNormals(false);
        surfaces.setSelectionCorners(false);
        return surfaces;
    }

    private void releaseStale(GL4 gl)
    {
        for ( int i = 0; i < stale.size(); i++ ) {
            stale.get(i).release(gl);
        }
        stale.clear();
    }

    /**
    Releases the GPU objects. PRE: the OpenGL context that drew the nodes is current.
    */
    public void dispose(GL4 gl)
    {
        unselectAll();
        releaseStale(gl);
        renderer.disposeGlResources(gl);
    }
}
