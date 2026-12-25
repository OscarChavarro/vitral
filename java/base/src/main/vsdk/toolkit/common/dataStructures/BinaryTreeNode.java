package vsdk.toolkit.common.dataStructures;
import java.io.Serial;

import vsdk.toolkit.common.FundamentalEntity;

/**
@param <T>
*/
public class BinaryTreeNode<T> extends FundamentalEntity
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20150601L;

    private T data;
    /// ARENA: node of the same tree; the tree has no owner class: whoever creates the nodes
    /// releases them.
    private BinaryTreeNode<T> siblingRef = null;
    /// ARENA: node of the same tree; the tree has no owner class: whoever creates the nodes
    /// releases them.
    private BinaryTreeNode<T> childRef = null;

    /**
    @param data 
    */
    public BinaryTreeNode(T data)
    {
        this.data = data;
    }
    
    /**
    @return the sibling
    */
    /// ARENA (return): node of the same tree; whoever creates the nodes releases them.
    public BinaryTreeNode<T> getSibling() 
    {
        return siblingRef;
    }

    /**
    @param siblingRef the sibling to set
    */
    /// ARENA: `siblingRef`: node of the same tree; whoever creates the nodes releases them.
    public void setSibling(BinaryTreeNode<T> siblingRef) 
    {
        this.siblingRef = siblingRef;
    }

    /**
    @return the child
    */
    /// ARENA (return): node of the same tree; whoever creates the nodes releases them.
    public BinaryTreeNode<T> getChild() 
    {
        return childRef;
    }

    /**
    @param childRef the child to set
    */
    /// ARENA: `childRef`: node of the same tree; whoever creates the nodes releases them.
    public void setChild(BinaryTreeNode<T> childRef) 
    {
        this.childRef = childRef;
    }

    /**
    @return the data
    */
    public T getData() 
    {
        return data;
    }

    /**
    @param data the data to set
    */
    public void setData(T data) 
    {
        this.data = data;
    }    
}
