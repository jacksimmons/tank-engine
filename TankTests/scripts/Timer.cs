using System.Globalization;
using Tank;

/// <summary>
/// Logs the time, each frame.
/// </summary>
public class Timer : Script
{
    public override void Update() =>
        Log.Info(string.Format(CultureInfo.InvariantCulture, "Timer: {0:F3}, {1:F3}", Time.DeltaTime, Time.SincePlayStarted));
}
