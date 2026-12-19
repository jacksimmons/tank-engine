using Tank.Hosting;

namespace Tank
{
    /// <summary>
    /// The time, in Play mode.
    /// </summary>
    public static class Time
    {
        /// <summary>
        /// The time between the starts of the previous frame and this one, in seconds.
        /// Multiply speeds by this, so that movement doesn't depend on the frame rate.
        /// </summary>
        public static float DeltaTime => NativeBindings.TimeGetDelta();

        /// <summary>
        /// The time from the start of the first frame of Play mode, to the start of this frame, in seconds.
        /// </summary>
        public static float SincePlayStarted => NativeBindings.TimeGetSincePlayStarted();
    }
}
