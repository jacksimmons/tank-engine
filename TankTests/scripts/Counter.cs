using Tank;

public class Counter : Script
{
    private int m_updates;

    public override void Update() => Log.Info($"Counter updated {++m_updates} time(s)");
}
