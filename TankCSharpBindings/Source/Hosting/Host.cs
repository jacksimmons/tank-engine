using System;
using System.Collections.Generic;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;

namespace Tank.Hosting
{
    // These must match the enums in TankEngine/src/scripting/CSharpHost.cpp.
    internal enum LogSource { Engine = 0, Script = 1 }
    internal enum LogLevel { Trace = 0, Info = 1, Warn = 2, Error = 3 }


    /// <summary>
    /// Engine functions that C# can call. Must match NativeFunctions in CSharpHost.cpp.
    /// </summary>
    [StructLayout(LayoutKind.Sequential)]
    internal unsafe struct NativeFunctions
    {
        public delegate* unmanaged<int, int, byte*, void> Log;
    }


    /// <summary>
    /// The C# functions that the engine calls (from CSharpHost.cpp), through function pointers.
    /// An exception escaping one of them would end the process, so each catches its exceptions and logs them.
    /// </summary>
    internal static unsafe class Host
    {
        private static NativeFunctions s_native;

        // The project's loaded scripts, and the script objects created from them, by id (0 is never used).
        private static ScriptAssembly? s_scripts;
        private static readonly Dictionary<int, Script> s_objects = new();
        private static int s_nextObjectId = 1;


        [UnmanagedCallersOnly]
        public static void Initialise(NativeFunctions* native)
        {
            s_native = *native;
        }


        /// <summary>
        /// Builds (if they've changed) and loads the scripts of the project in <paramref name="projectDir"/>.
        /// Returns 1 on success, or 0 on failure.
        /// </summary>
        [UnmanagedCallersOnly]
        public static int LoadScripts(byte* projectDir)
        {
            try
            {
                Unload();

                string? assemblyPath = ScriptBuilder.Build(Utf8ToString(projectDir));
                if (assemblyPath == null) return 0;

                // Load all the scripts in the assembly.
                s_scripts = ScriptAssembly.Load(assemblyPath);
                return 1;
            }
            catch (Exception e)
            {
                Log(LogSource.Engine, LogLevel.Error, $"C# > Couldn't load scripts: {e}");
                return 0;
            }
        }


        /// <summary>
        /// Unloads the project's scripts, destroying any script objects left.
        /// </summary>
        [UnmanagedCallersOnly]
        public static void UnloadScripts()
        {
            try
            {
                Unload();
            }
            catch (Exception e)
            {
                Log(LogSource.Engine, LogLevel.Error, $"C# > Couldn't unload scripts: {e}");
            }
        }


        /// <summary>
        /// Creates an object of the script class named <paramref name="className"/>.
        /// Returns its id, or 0 if it couldn't be created.
        /// </summary>
        [UnmanagedCallersOnly]
        public static int CreateScript(byte* className)
        {
            string name = Utf8ToString(className);
            try
            {
                if (s_scripts == null)
                {
                    Log(LogSource.Engine, LogLevel.Error, $"C# > Couldn't create script {name}, as scripts aren't loaded.");
                    return 0;
                }

                Type? type = s_scripts.FindScriptClass(name);
                if (type == null) return 0;

                var script = (Script)Activator.CreateInstance(type)!;
                int id = s_nextObjectId++;
                s_objects.Add(id, script);
                return id;
            }
            catch (TargetInvocationException e) when (e.InnerException != null)
            {
                // The script's constructor threw
                Log(LogSource.Script, LogLevel.Error, $"C# > Couldn't create script {name}: {e.InnerException}");
                return 0;
            }
            catch (Exception e)
            {
                Log(LogSource.Engine, LogLevel.Error, $"C# > Couldn't create script {name}: {e}");
                return 0;
            }
        }


        /// <summary>
        /// Calls Update on a script object.
        /// Returns 1 on success, 0 if it threw an exception, or -1 if the
        /// object doesn't exist (e.g. its scripts were unloaded).
        /// </summary>
        [UnmanagedCallersOnly]
        public static int UpdateScript(int id)
        {
            if (!s_objects.TryGetValue(id, out Script? script)) return -1;

            try
            {
                script.Update();
                return 1;
            }
            catch (Exception e)
            {
                Log(LogSource.Script, LogLevel.Error,
                    $"C# > {script.GetType().Name}.Update threw an exception, it has been terminated until Play Mode restart: {e}");
                return 0;
            }
        }


        [UnmanagedCallersOnly]
        public static void DestroyScript(int id)
        {
            s_objects.Remove(id);
        }


        /// <summary>
        /// Writes a message to the engine's log.
        /// </summary>
        internal static void Log(LogSource source, LogLevel level, string message)
        {
            if (s_native.Log == null)
            {
                // The engine hasn't initialised C# (which it should do before calling anything else)
                Console.Error.WriteLine(message);
                return;
            }

            // Null-terminated UTF-8 string as bytes
            byte[] utf8 = new byte[Encoding.UTF8.GetByteCount(message) + 1];
            Encoding.UTF8.GetBytes(message, utf8);
            fixed (byte* p = utf8)
            {
                s_native.Log((int)source, (int)level, p);
            }
        }


        private static void Unload()
        {
            s_objects.Clear();
            s_scripts?.Unload();
            s_scripts = null;
        }


        private static string Utf8ToString(byte* utf8) => Marshal.PtrToStringUTF8((IntPtr)utf8) ?? "";
    }
}
