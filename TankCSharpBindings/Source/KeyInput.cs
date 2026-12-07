using Tank.Hosting;

namespace Tank
{
    /// <summary>
    /// A key's input state, in the current frame.
    /// </summary>
    public enum KeyState
    {
        // Values must match Tank::KeyState (TankEngine/src/KeyInput.h).

        /// <summary>
        /// It was pressed this frame.
        /// </summary>
        Pressed = 0,
        /// <summary>
        /// It is held down, and was pressed before this frame.
        /// </summary>
        Held = 1,
        /// <summary>
        /// It was released this frame.
        /// </summary>
        Released = 2,
        /// <summary>
        /// It is not pressed.
        /// </summary>
        NotPressed = 3,
    }


    /// <summary>
    /// The keys that <see cref="KeyInput"/> reports on.
    /// </summary>
    public enum Key
    {
        // Values are GLFW key codes. The keys must be ones that GameEntity::addScript monitors.

        /// <summary>The A key.</summary>
        A = 65,
        /// <summary>The D key.</summary>
        D = 68,
        /// <summary>The E key.</summary>
        E = 69,
        /// <summary>The I key.</summary>
        I = 73,
        /// <summary>The J key.</summary>
        J = 74,
        /// <summary>The K key.</summary>
        K = 75,
        /// <summary>The L key.</summary>
        L = 76,
        /// <summary>The O key.</summary>
        O = 79,
        /// <summary>The Q key.</summary>
        Q = 81,
        /// <summary>The S key.</summary>
        S = 83,
        /// <summary>The U key.</summary>
        U = 85,
        /// <summary>The W key.</summary>
        W = 87,
        /// <summary>The F1 key.</summary>
        F1 = 290,
        /// <summary>The F2 key.</summary>
        F2 = 291,
        /// <summary>The F3 key.</summary>
        F3 = 292,
        /// <summary>The F4 key.</summary>
        F4 = 293,
        /// <summary>The F5 key.</summary>
        F5 = 294,
        /// <summary>The F6 key.</summary>
        F6 = 295,
    }


    /// <summary>
    /// An entity's keyboard input (<see cref="GameEntity.KeyInput"/>).
    /// </summary>
    public sealed class KeyInput
    {
        internal KeyInput(GameEntity entity)
        {
            Entity = entity;
        }


        /// <summary>
        /// The entity this is the keyboard input of.
        /// </summary>
        public GameEntity Entity { get; }

        /// <summary>
        /// The state of <paramref name="key"/> in the current frame.
        /// </summary>
        public KeyState GetKeyState(Key key) => NativeBindings.KeyInputGetKeyState(Entity, key);

        /// <summary>
        /// Whether <paramref name="key"/> is down (pressed this frame, or held).
        /// </summary>
        public bool IsDown(Key key) => GetKeyState(key) is KeyState.Pressed or KeyState.Held;
    }
}
