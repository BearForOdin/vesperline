# Windows' own LZMS compressor (cabinet.dll), used by pack.py; the game unpacks with the same system library
import ctypes as C, ctypes.wintypes as W
cab = C.WinDLL("cabinet", use_last_error=True); P = C.c_void_p; Z = C.c_size_t
for n, a in {"CreateCompressor": [W.DWORD, P, C.POINTER(P)], "Compress": [P, C.c_char_p, Z, P, Z, C.POINTER(Z)], "CloseCompressor": [P], "CreateDecompressor": [W.DWORD, P, C.POINTER(P)], "Decompress": [P, C.c_char_p, Z, P, Z, C.POINTER(Z)], "CloseDecompressor": [P]}.items(): getattr(cab, n).argtypes = a; getattr(cab, n).restype = W.BOOL
def comp(d, alg=5):
    h = P(); assert cab.CreateCompressor(alg, None, C.byref(h)); o = C.create_string_buffer(len(d) + 65536); n = Z(); ok = cab.Compress(h, d, len(d), o, len(o), C.byref(n)); e = C.get_last_error(); cab.CloseCompressor(h)
    if not ok: raise OSError(e, "Compress")
    return C.string_at(o, n.value)
def dec(d, size, alg=5):
    h = P(); assert cab.CreateDecompressor(alg, None, C.byref(h)); o = C.create_string_buffer(size); n = Z(); ok = cab.Decompress(h, d, len(d), o, size, C.byref(n)); cab.CloseDecompressor(h); assert ok and n.value == size; return C.string_at(o, size)
