using System.Numerics;
using Tank.Hosting;

namespace Tank
{
    /// <summary>
    /// An entity's position, rotation and scale (relative to its parent), and its place in the
    /// scene's hierarchy tree.
    /// </summary>
    public sealed class Transform
    {
        internal Transform(GameEntity entity)
        {
            Entity = entity;
        }


        /// <summary>
        /// The entity this is the transform of.
        /// </summary>
        public GameEntity Entity { get; }

        /// <summary>
        /// The position.
        /// </summary>
        public Vector3 Translation
        {
            get => NativeBindings.TransformGetTranslation(Entity);
            set => NativeBindings.TransformSetTranslation(Entity, value);
        }

        /// <summary>
        /// The rotation.
        /// </summary>
        public Quaternion Rotation
        {
            get => NativeBindings.TransformGetRotation(Entity);
            set => NativeBindings.TransformSetRotation(Entity, value);
        }

        /// <summary>
        /// The scale, along each axis.
        /// </summary>
        public Vector3 Scale
        {
            get => NativeBindings.TransformGetScale(Entity);
            set => NativeBindings.TransformSetScale(Entity, value);
        }

        /// <summary>
        /// The entity's parent, or null if it's the scene's root.
        /// </summary>
        public GameEntity? Parent => NativeBindings.TransformGetParent(Entity);

        /// <summary>
        /// The number of children the entity has.
        /// </summary>
        public int ChildCount => NativeBindings.TransformGetChildCount(Entity);

        /// <summary>
        /// The child at <paramref name="index"/> (in Hierarchy order), or null if there isn't one.
        /// </summary>
        public GameEntity? GetChild(int index) => NativeBindings.TransformGetChildAt(Entity, index);

        /// <summary>
        /// The child named <paramref name="name"/>, or null if there isn't one.
        /// </summary>
        public GameEntity? GetChild(string name) => NativeBindings.TransformGetChildNamed(Entity, name);
    }
}
