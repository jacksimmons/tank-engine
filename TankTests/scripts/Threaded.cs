using Tank;

public class Threaded : Script
{
    public override void Update() => Task.Run(() => Entity.Name).GetAwaiter().GetResult();
}
