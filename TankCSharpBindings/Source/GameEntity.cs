using System;
using System.Collections.Generic;
using Tank.Hosting;

namespace Tank
{
    /// <summary>
    /// An entity in the scene (e.g. the one a script is attached to: <see cref="Script.Entity"/>).
    /// </summary>
    /// <remarks>
    /// This references an engine entity, so it can't be used once the entity has been destroyed.
    /// <see cref="Exists"/> can be used to confirm whether this is the case.
    /// Entities can only be used from the engine's main thread (the one that calls <see cref="Script.Update"/>).
    /// </remarks>
    public sealed class GameEntity : IEquatable<GameEntity>
    {
        /// <summary>
        /// The engine's GameEntity::uniqueId() for this entity, which is never reused.
        /// </summary>
        internal ulong Id { get; }


        internal GameEntity(ulong id)
        {
            Id = id;
            Transform = new Transform(this);
        }

        internal static GameEntity? FromId(ulong id) => id == 0 ? null : new GameEntity(id);


        /// <summary>
        /// Whether the entity still exists (it hasn't been destroyed).
        /// </summary>
        public bool Exists => NativeBindings.EntityExists(this);

        /// <summary>
        /// The entity's name, shown in the Hierarchy. If a sibling already has the name, a number
        /// is added to make it unique, e.g. "Enemy (0)".
        /// </summary>
        public string Name
        {
            get => NativeBindings.EntityGetName(this);
            set => NativeBindings.EntitySetName(this, value);
        }

        /// <summary>
        /// Whether the entity's scripts (and its children, and their scripts) are updated.
        /// Enabling an entity at Play Mode time will run its scripts' `Start`.
        /// </summary>
        public bool Enabled
        {
            get => NativeBindings.EntityGetEnabled(this);
            set => NativeBindings.EntitySetEnabled(this, value);
        }

        /// <summary>
        /// Whether the entity is drawn. (Doesn't affect its children.)
        /// </summary>
        public bool Visible
        {
            get => NativeBindings.EntityGetVisible(this);
            set => NativeBindings.EntitySetVisible(this, value);
        }

        /// <summary>
        /// The entity's Transform.
        /// </summary>
        public Transform Transform { get; }

        /// <summary>
        /// The entity's KeyInput, which scripted entities come with, or null if it doesn't have one.
        /// </summary>
        public KeyInput? KeyInput => NativeBindings.EntityHasKeyInput(this) ? new KeyInput(this) : null;

        /// <summary>
        /// Create a list of the entity's children, in Hierarchy order.
        /// </summary>
        public IReadOnlyList<GameEntity> Children
        {
            get
            {
                int count = Transform.ChildCount;
                var children = new List<GameEntity>(count);
                for (int i = 0; i < count; i++)
                {
                    children.Add(Transform.GetChild(i)!);
                }
                return children;
            }
        }


        /// <summary>
        /// Destroys the entity and its children, at the start of the next frame.
        /// Does nothing if it's already marked to be destroyed.
        /// </summary>
        /// <exception cref="InvalidOperationException">The entity is the scene's root, which can't be destroyed.</exception>
        public void Destroy()
        {
            if (Transform.Parent == null) throw new InvalidOperationException("The scene's root can't be destroyed.");
            NativeBindings.EntityDestroy(this);
        }


        /// <summary>
        /// Whether <paramref name="other"/> refers to the same entity.
        /// </summary>
        public bool Equals(GameEntity? other) => other is not null && other.Id == Id;

        /// <inheritdoc/>
        public override bool Equals(object? obj) => Equals(obj as GameEntity);

        /// <inheritdoc/>
        public override int GetHashCode() => Id.GetHashCode();

        /// <summary>
        /// Whether two references refer to the same entity.
        /// </summary>
        public static bool operator ==(GameEntity? left, GameEntity? right) => left?.Equals(right) ?? right is null;

        /// <summary>
        /// Whether two references refer to different entities.
        /// </summary>
        public static bool operator !=(GameEntity? left, GameEntity? right) => !(left == right);

        /// <summary>
        /// The entity's name, or its id if the name can't be read (e.g. it's been destroyed).
        /// </summary>
        public override string ToString()
        {
            try
            {
                return Name;
            }
            catch (InvalidOperationException)
            {
                return $"(Entity {Id})";
            }
        }
    }
}
