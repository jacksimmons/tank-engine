using System;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.Loader;

namespace Tank.Hosting
{
    /// <summary>
    /// Contains all of a project's built scripts, loaded in their own context so that they
    /// can be unloaded, then rebuilt and loaded again with changes.
    /// </summary>
    internal sealed class ScriptAssembly
    {
        private readonly LoadContext m_context;
        private readonly Assembly m_assembly;


        private ScriptAssembly(LoadContext context, Assembly assembly)
        {
            m_context = context;
            m_assembly = assembly;
        }


        public static ScriptAssembly Load(string path)
        {
            // Loaded from memory, so as to not lock the script files, and to allow rebuilding.
            var context = new LoadContext();
            using var assembly = new MemoryStream(File.ReadAllBytes(path));
            string symbolsPath = Path.ChangeExtension(path, ".pdb");
            using MemoryStream? symbols = File.Exists(symbolsPath) ? new MemoryStream(File.ReadAllBytes(symbolsPath)) : null;

            return new ScriptAssembly(context, context.LoadFromStream(assembly, symbols));
        }


        /// <summary>
        /// Finds the script class named <paramref name="name"/>, in any namespace.
        /// Returns null if there isn't exactly one (and logs the problem).
        /// </summary>
        public Type? FindScriptClass(string name)
        {
            Type[] matches = m_assembly.GetTypes()
                .Where(type => type.Name == name && type.IsSubclassOf(typeof(Script)) && !type.IsAbstract)
                .ToArray();

            if (matches.Length == 1) return matches[0];

            string problem = matches.Length == 0
                ? $"no class named {name} that derives from Tank.Script. A script's file must contain a class with the same name as the file."
                : $"more than one script class is named {name} ({string.Join(", ", matches.Select(type => type.FullName))}).";
            Host.Log(LogSource.Engine, LogLevel.Error, $"C# > Couldn't create script {name}: {problem}");
            return null;
        }


        public void Unload() => m_context.Unload();


        private sealed class LoadContext : AssemblyLoadContext
        {
            public LoadContext() : base("TankScripts", isCollectible: true)
            {
            }

            protected override Assembly? Load(AssemblyName name)
            {
                // Explicitly use the engine's copy so both the scripts and host
                // share the same Script type and Host object.
                Assembly bindings = typeof(Script).Assembly;
                return name.Name == bindings.GetName().Name ? bindings : null;
            }
        }
    }
}
