using Tank;

/// <summary>
/// An example C# script, which prints to the console.
/// </summary>
public class Hello : Script
{
    private int m_frame;

    public override void Update()
    {
        // Print every 60th frame.
        if (m_frame++ % 60 == 0)
        {
            Log.Info($"Hello from {Entity.Name}! (frame {m_frame})");
        }
    }
}
