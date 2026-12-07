using Tank;

public class ParentDestroyer : Script
{
    public override void Start() => Entity.Transform.Parent?.Destroy();
}
