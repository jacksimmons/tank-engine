using System.Numerics;
using Tank;

public class Mover : Script
{
    public override void Update()
    {
        Transform transform = Entity.Transform;
        // Add to translation every frame
        transform.Translation += new Vector3(1, 2, 3);
        // Set rotation to pi/2 about y every frame
        transform.Rotation = Quaternion.CreateFromAxisAngle(Vector3.UnitY, MathF.PI / 2);
        // Set scale every frame
        transform.Scale = new Vector3(2, 3, 4);
        Entity.Name = "Moved";
        Entity.Visible = false;
    }
}
