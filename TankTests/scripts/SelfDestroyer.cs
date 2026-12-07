using Tank;

public class SelfDestroyer : Script
{
    public override void Update() => Entity.Destroy();
}
