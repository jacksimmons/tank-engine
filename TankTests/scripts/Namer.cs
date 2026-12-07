using Tank;

public class Namer : Script
{
    public Namer() => Log.Info($"Constructed for {Entity.Name}");

    public override void Update() => Log.Info($"Updated {Entity.Name}");
}
