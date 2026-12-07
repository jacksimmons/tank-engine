using Tank;

public class Keys : Script
{
    public override void Update() => Log.Info($"W is {Entity.KeyInput!.GetKeyState(Key.W)}, down: {Entity.KeyInput!.IsDown(Key.W)}");
}
