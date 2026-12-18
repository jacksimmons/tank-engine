using System;
using System.Numerics;
using System.Runtime.InteropServices;
using System.Text;

namespace Tank.Hosting
{
    // These must match TankEngine/src/Scripting/CSharpBindings.cpp.
    internal enum LogSource { Engine = 0, Script = 1 }
    internal enum LogLevel { Trace = 0, Info = 1, Warn = 2, Error = 3 }


    /// <summary>
    /// The engine functions that C# can call.
    /// This must match NativeFunctions exactly in TankEngine/src/Scripting/CSharpBindings.h -
    /// the same fields, in the same order.
    /// </summary>
    /// <remarks>
    /// - Entities are referred to by their unique ID (0 is no entity).
    /// - Functions taking an entity return 1 on success, or 0 if it doesn't exist.
    /// - Strings are null-terminated UTF-8.
    /// - System.Numerics.Vector3|Quaternion have the same layout as the CSharpBindings's Vec3|Quat types.
    /// </remarks>
    [StructLayout(LayoutKind.Sequential)]
    internal unsafe struct NativeFunctions
    {
        public delegate* unmanaged<int, int, byte*, void> Log;

        // GameEntity
        public delegate* unmanaged<ulong, int> EntityExists;
        public delegate* unmanaged<ulong, byte*> EntityGetName;
        public delegate* unmanaged<ulong, byte*, int> EntitySetName;
        public delegate* unmanaged<ulong, int*, int> EntityGetEnabled;
        public delegate* unmanaged<ulong, int, int> EntitySetEnabled;
        public delegate* unmanaged<ulong, int*, int> EntityGetVisible;
        public delegate* unmanaged<ulong, int, int> EntitySetVisible;
        public delegate* unmanaged<ulong, int*, int> EntityHasKeyInput;
        public delegate* unmanaged<ulong, int> EntityDestroy;

        // TransformComponent
        public delegate* unmanaged<ulong, Vector3*, int> TransformGetTranslation;
        public delegate* unmanaged<ulong, Vector3*, int> TransformSetTranslation;
        public delegate* unmanaged<ulong, Quaternion*, int> TransformGetRotation;
        public delegate* unmanaged<ulong, Quaternion*, int> TransformSetRotation;
        public delegate* unmanaged<ulong, Vector3*, int> TransformGetScale;
        public delegate* unmanaged<ulong, Vector3*, int> TransformSetScale;
        public delegate* unmanaged<ulong, ulong*, int> TransformGetParent;
        public delegate* unmanaged<ulong, int*, int> TransformGetChildCount;
        public delegate* unmanaged<ulong, int, ulong*, int> TransformGetChildAt;
        public delegate* unmanaged<ulong, byte*, ulong*, int> TransformGetChildNamed;

        // KeyInput
        public delegate* unmanaged<ulong, int, int*, int> KeyInputGetKeyState;

        // Time
        public delegate* unmanaged<float> TimeGetDelta;
        public delegate* unmanaged<float> TimeGetSincePlayStarted;
    }


    public sealed class DestroyedReferenceException : Exception
    {
        public DestroyedReferenceException(GameEntity entity) : base($"The entity (id {entity.Id}) has been destroyed, it can no longer be used.")
        { }
    }


    /// <summary>
    /// Calls the engine's functions, throwing handleable C# exceptions for misuse, rather than letting
    /// undefined behaviour occur in C++, e.g. accessing an entity after it's been destroyed.
    /// </summary>
    internal static unsafe class NativeBindings
    {
        private static NativeFunctions s_functions;
        private static int s_mainThreadId;

        public static bool IsInitialised => s_functions.Log != null;


        /// <summary>
        /// Called by the engine on its main thread, before anything else.
        /// </summary>
        public static void Initialise(in NativeFunctions functions)
        {
            s_functions = functions;
            s_mainThreadId = Environment.CurrentManagedThreadId;
        }


        /// <summary>
        /// Writes to the engine's log - this can be done from any thread.
        /// </summary>
        public static void Log(LogSource source, LogLevel level, string message)
        {
            using var utf8 = new Utf8String(message);
            s_functions.Log((int)source, (int)level, utf8.Pointer);
        }


        /// <summary>
        /// Throws if not on the engine's main thread, as the engine can't be used from other threads.
        /// </summary>
        private static void CheckThread()
        {
            if (Environment.CurrentManagedThreadId != s_mainThreadId)
            {
                throw new InvalidOperationException("CheckThread > The engine can only be used from its main thread.");
            }
        }

        private static void Check(int result, GameEntity entity)
        {
            if (result == 0) throw new DestroyedReferenceException(entity);
        }


        /// <summary>
        /// A string as null-terminated UTF-8, in unmanaged memory (freed when disposed).
        /// </summary>
        private readonly ref struct Utf8String
        {
            public readonly byte* Pointer;

            public Utf8String(string value)
            {
                Pointer = (byte*)Marshal.StringToCoTaskMemUTF8(value);
            }

            public void Dispose() => Marshal.FreeCoTaskMem((IntPtr)Pointer);
        }


        // =======================
        //		GameEntity
        // =======================
        public static bool EntityExists(GameEntity entity)
        {
            CheckThread();
            return s_functions.EntityExists(entity.Id) != 0;
        }

        public static string EntityGetName(GameEntity entity)
        {
            CheckThread();
            byte* name = s_functions.EntityGetName(entity.Id);
            if (name == null) throw new DestroyedReferenceException(entity);
            return Marshal.PtrToStringUTF8((IntPtr)name) ?? "";
        }

        public static void EntitySetName(GameEntity entity, string name)
        {
            CheckThread();
            using var utf8 = new Utf8String(name);
            Check(s_functions.EntitySetName(entity.Id, utf8.Pointer), entity);
        }

        public static bool EntityGetEnabled(GameEntity entity)
        {
            CheckThread();
            int enabled;
            Check(s_functions.EntityGetEnabled(entity.Id, &enabled), entity);
            return enabled != 0;
        }

        public static void EntitySetEnabled(GameEntity entity, bool enabled)
        {
            CheckThread();
            Check(s_functions.EntitySetEnabled(entity.Id, enabled ? 1 : 0), entity);
        }

        public static bool EntityGetVisible(GameEntity entity)
        {
            CheckThread();
            int visible;
            Check(s_functions.EntityGetVisible(entity.Id, &visible), entity);
            return visible != 0;
        }

        public static void EntitySetVisible(GameEntity entity, bool visible)
        {
            CheckThread();
            Check(s_functions.EntitySetVisible(entity.Id, visible ? 1 : 0), entity);
        }

        public static bool EntityHasKeyInput(GameEntity entity)
        {
            CheckThread();
            int hasKeyInput;
            Check(s_functions.EntityHasKeyInput(entity.Id, &hasKeyInput), entity);
            return hasKeyInput != 0;
        }

        public static void EntityDestroy(GameEntity entity)
        {
            CheckThread();
            Check(s_functions.EntityDestroy(entity.Id), entity);
        }


        // =======================
        //		Transform
        // =======================
        public static Vector3 TransformGetTranslation(GameEntity entity)
        {
            CheckThread();
            Vector3 translation;
            Check(s_functions.TransformGetTranslation(entity.Id, &translation), entity);
            return translation;
        }

        public static void TransformSetTranslation(GameEntity entity, Vector3 translation)
        {
            CheckThread();
            Check(s_functions.TransformSetTranslation(entity.Id, &translation), entity);
        }

        public static Quaternion TransformGetRotation(GameEntity entity)
        {
            CheckThread();
            Quaternion rotation;
            Check(s_functions.TransformGetRotation(entity.Id, &rotation), entity);
            return rotation;
        }

        public static void TransformSetRotation(GameEntity entity, Quaternion rotation)
        {
            CheckThread();
            Check(s_functions.TransformSetRotation(entity.Id, &rotation), entity);
        }

        public static Vector3 TransformGetScale(GameEntity entity)
        {
            CheckThread();
            Vector3 scale;
            Check(s_functions.TransformGetScale(entity.Id, &scale), entity);
            return scale;
        }

        public static void TransformSetScale(GameEntity entity, Vector3 scale)
        {
            CheckThread();
            Check(s_functions.TransformSetScale(entity.Id, &scale), entity);
        }

        public static GameEntity? TransformGetParent(GameEntity entity)
        {
            CheckThread();
            ulong parent;
            Check(s_functions.TransformGetParent(entity.Id, &parent), entity);
            return GameEntity.FromId(parent);
        }

        public static int TransformGetChildCount(GameEntity entity)
        {
            CheckThread();
            int count;
            Check(s_functions.TransformGetChildCount(entity.Id, &count), entity);
            return count;
        }

        public static GameEntity? TransformGetChildAt(GameEntity entity, int index)
        {
            CheckThread();
            ulong child;
            Check(s_functions.TransformGetChildAt(entity.Id, index, &child), entity);
            return GameEntity.FromId(child);
        }

        public static GameEntity? TransformGetChildNamed(GameEntity entity, string name)
        {
            CheckThread();
            using var utf8 = new Utf8String(name);
            ulong child;
            Check(s_functions.TransformGetChildNamed(entity.Id, utf8.Pointer, &child), entity);
            return GameEntity.FromId(child);
        }


        // =======================
        //		KeyInput
        // =======================
        public static KeyState KeyInputGetKeyState(GameEntity entity, Key key)
        {
            CheckThread();
            int state;
            if (s_functions.KeyInputGetKeyState(entity.Id, (int)key, &state) == 0)
            {
                // An entity's KeyInput should never be removed, once created.
                throw EntityExists(entity)
                    ? new InvalidOperationException($"{entity} has no KeyInput.")
                    : new DestroyedReferenceException(entity);
            }
            return (KeyState)state;
        }


        // =======================
        //		Time
        // =======================
        public static float TimeGetDelta()
        {
            CheckThread();
            return s_functions.TimeGetDelta();
        }

        public static float TimeGetSincePlayStarted()
        {
            CheckThread();
            return s_functions.TimeGetSincePlayStarted();
        }
    }
}
