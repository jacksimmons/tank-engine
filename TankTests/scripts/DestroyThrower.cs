using Tank;

public class DestroyThrower : Script
{
    public override void Update() => Log.Info("DestroyThrower updated");

    public override void OnDestroy() => throw new InvalidOperationException("DestroyThrower failed to destroy");
}
