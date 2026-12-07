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
        /// <summary>
        /// Called once per frame while the scene is playing.
        /// </summary>
        public virtual void Update()
        {
        }
    }
}
