using Tank.Hosting;

namespace Tank
{
    /// <summary>
    /// Writes messages to the engine's log, which is printed to the console.
    /// </summary>
    public static class Log
    {
        public static void Trace(string message) => Host.Log(LogSource.Script, LogLevel.Trace, message);

        public static void Info(string message) => Host.Log(LogSource.Script, LogLevel.Info, message);

        public static void Warn(string message) => Host.Log(LogSource.Script, LogLevel.Warn, message);

        public static void Error(string message) => Host.Log(LogSource.Script, LogLevel.Error, message);
    }
}
