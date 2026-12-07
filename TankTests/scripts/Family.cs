using Tank;

public class Family : Script
{
    private GameEntity? m_child;
    private int m_frame;

    /// <summary>
    /// On the first frame, logs children info, then calls Destroy() on "Child" twice.
    /// On the second frame, logs whether the child still exists, and the number of children.
    /// </summary>
    public override void Update()
    {
        m_frame++;
        if (m_frame == 1)
        {
            Transform transform = Entity.Transform;
            m_child = transform.GetChild("Child")!;
            Log.Info($"Parent: {transform.Parent?.Name}, children: {transform.ChildCount}, " +
                $"first: {Entity.Children[0].Name}, by index: {transform.GetChild(0) == m_child}, " +
                $"child's parent: {m_child.Transform.Parent == Entity}, missing: {transform.GetChild("Missing") == null}");

            m_child.Destroy();
            m_child.Destroy();
            Log.Info($"Destroyed child exists this frame: {m_child.Exists}");
        }
        else if (m_frame == 2)
        {
            Log.Info($"Destroyed child exists next frame: {m_child!.Exists}, children: {Entity.Transform.ChildCount}");
            Log.Info(m_child.Name);
        }
    }
}
