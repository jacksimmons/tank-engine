using System;

namespace Tank
{
    /// <summary>
    /// Base class for an engine script.
    /// </summary>
    ///
    /// <remarks>
    /// Attach a script to an entity with the Inspector's "Add Script" box, using its path
    /// under assets (e.g. <c>scripts/Player.cs</c>). The file must contain a class with the
    /// same name as the file (e.g. <c>Player</c>), which derives from <see cref="Script"/>
    /// and has a public parameterless constructor.
    /// </remarks>
    public abstract class Script
    {
        // Stores the entity to attach the script to, for the script currently being created.
        // Once each script finishes being created, it sets this to null, to not interfere with
        // future script creation.
        [ThreadStatic]
        private static GameEntity? t_creatingFor;


        /// <summary>
        /// Creates a script of type <paramref name="type"/>, attached to <paramref name="entity"/>.
        /// </summary>
        /// <exception cref="System.Reflection.TargetInvocationException">The script's constructor threw.</exception>
        internal static Script Create(Type type, GameEntity entity)
        {
            t_creatingFor = entity;
            try
            {
                return (Script)Activator.CreateInstance(type)!;
            }
            finally
            {
                t_creatingFor = null;
            }
        }


        /// <summary>
        /// Only to be used by the engine, to attach scripts to their entities.
        /// </summary>
        protected Script()
        {
            Entity = t_creatingFor ?? throw new InvalidOperationException(
                "Scripts can only be created by the engine, when Play Mode starts. " +
                "They can't be created with new."
            );

            t_creatingFor = null;
        }


        /// <summary>
        /// The entity this script is attached to.
        /// </summary>
        public GameEntity Entity { get; }


        /// <summary>
        /// Called once upon script creation.
        /// </summary>
        public virtual void Start()
        {
        }


        /// <summary>
        /// Called once per frame while the scene is playing.
        /// </summary>
        public virtual void Update()
        {
        }


        /// <summary>
        /// Called when the object is destroyed.
        /// The object is destroyed regardless of whether this throws.
        /// </summary>
        public virtual void OnDestroy()
        {
        }
    }
}
