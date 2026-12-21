// The library through the C# bindings (bindings/csharp/SVad.cs): the same output as probe.c.  csprobe <weights.bin> <test.wav>
using System.Globalization; using System.Runtime.InteropServices; using static Sokol.SVad;
var w = File.ReadAllBytes(args[0]); var a = File.ReadAllBytes(args[1]);
int at = 12, data = -1, size = 0;
while (at + 8 <= a.Length) { size = BitConverter.ToInt32(a, at + 4); if (a[at] == 'd' && a[at + 1] == 'a' && a[at + 2] == 't' && a[at + 3] == 'a') { data = at + 8; break; } at += 8 + size + (size & 1); }
if (data < 0) { Console.Error.WriteLine("no data chunk"); return 1; }
var pcm = MemoryMarshal.Cast<byte, short>(a.AsSpan(data, size));
var h = GCHandle.Alloc(w, GCHandleType.Pinned); var m = svad_model_create(h.AddrOfPinnedObject(), w.Length); h.Free();
if (m == IntPtr.Zero) { Console.Error.WriteLine("not a weights file"); return 1; }
var s = svad_create(m);
for (int i = 0; i + 512 <= pcm.Length; i += 512) { svad_push(s, in pcm[i], 512); Console.WriteLine(svad_chance(s).ToString("0.000000", CultureInfo.InvariantCulture)); }
svad_destroy(s); svad_model_destroy(m); return 0;
