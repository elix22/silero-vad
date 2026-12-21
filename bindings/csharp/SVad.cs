// machine generated, do not edit
using System;
using System.Runtime.InteropServices;
using M = System.Runtime.InteropServices.MarshalAsAttribute;
using U = System.Runtime.InteropServices.UnmanagedType;

namespace Sokol
{
public static unsafe partial class SVad
{
#if __IOS__
[DllImport("@rpath/svad.framework/svad", EntryPoint = "svad_model_create", CallingConvention = CallingConvention.Cdecl)]
#else
[DllImport("svad", EntryPoint = "svad_model_create", CallingConvention = CallingConvention.Cdecl)]
#endif
public static extern IntPtr svad_model_create(IntPtr data, int size);

#if __IOS__
[DllImport("@rpath/svad.framework/svad", EntryPoint = "svad_model_destroy", CallingConvention = CallingConvention.Cdecl)]
#else
[DllImport("svad", EntryPoint = "svad_model_destroy", CallingConvention = CallingConvention.Cdecl)]
#endif
public static extern void svad_model_destroy(IntPtr m);

#if __IOS__
[DllImport("@rpath/svad.framework/svad", EntryPoint = "svad_create", CallingConvention = CallingConvention.Cdecl)]
#else
[DllImport("svad", EntryPoint = "svad_create", CallingConvention = CallingConvention.Cdecl)]
#endif
public static extern IntPtr svad_create(IntPtr m);

#if __IOS__
[DllImport("@rpath/svad.framework/svad", EntryPoint = "svad_destroy", CallingConvention = CallingConvention.Cdecl)]
#else
[DllImport("svad", EntryPoint = "svad_destroy", CallingConvention = CallingConvention.Cdecl)]
#endif
public static extern void svad_destroy(IntPtr s);

#if __IOS__
[DllImport("@rpath/svad.framework/svad", EntryPoint = "svad_reset", CallingConvention = CallingConvention.Cdecl)]
#else
[DllImport("svad", EntryPoint = "svad_reset", CallingConvention = CallingConvention.Cdecl)]
#endif
public static extern void svad_reset(IntPtr s);

#if __IOS__
[DllImport("@rpath/svad.framework/svad", EntryPoint = "svad_push", CallingConvention = CallingConvention.Cdecl)]
#else
[DllImport("svad", EntryPoint = "svad_push", CallingConvention = CallingConvention.Cdecl)]
#endif
public static extern int svad_push(IntPtr s, in short pcm, int count);

#if __IOS__
[DllImport("@rpath/svad.framework/svad", EntryPoint = "svad_chance", CallingConvention = CallingConvention.Cdecl)]
#else
[DllImport("svad", EntryPoint = "svad_chance", CallingConvention = CallingConvention.Cdecl)]
#endif
public static extern float svad_chance(IntPtr s);

}
}
