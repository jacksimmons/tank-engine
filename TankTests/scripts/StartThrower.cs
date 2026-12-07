using Tank;

public class StartThrower : Script
{
    public override void Start() => throw new InvalidOperationException("StartThrower failed to start");

    public override void Update() => Log.Info("StartThrower updated");
}
