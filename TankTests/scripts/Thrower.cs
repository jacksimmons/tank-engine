using Tank;

public class Thrower : Script
{
    public override void Update()
    {
        Log.Info("Thrower updated");
        throw new InvalidOperationException("Thrower failed");
    }
}
