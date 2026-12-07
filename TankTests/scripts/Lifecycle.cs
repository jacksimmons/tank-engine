using Tank;

/// <summary>
/// Logs each stage of its life, using its entity in each, so tests can check their order and count.
/// </summary>
public class Lifecycle : Script
{
    private int m_updates;

    public Lifecycle() => Log.Info("Lifecycle constructed");

    public override void Start() => Log.Info($"Lifecycle started for {Entity.Name}");

    public override void Update() => Log.Info($"Lifecycle updated {++m_updates} time(s)");

    public override void OnDestroy() => Log.Info($"Lifecycle destroyed for {Entity.Name} after {m_updates} update(s)");
}
