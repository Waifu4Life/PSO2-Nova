# PSO2-Nova (2026-12-14): read and write the game's compiled Lua 5.1 scripts (its menus' layouts, e.g. widgetequip.lua),
# so a recipe can add to one. The format: lua-5.1's ldump.c / lundump.c, with this game's header (little-endian, 4-byte
# int and size_t, 4-byte instructions, 8-byte double numbers). Strings are kept as their bytes, so a script reads back
# and writes out byte for byte the same (checked by roundtrip()).
import struct

HEADER = b"\x1bLuaQ\x00\x01\x04\x04\x04\x08\x00"
OPS = ("MOVE LOADK LOADBOOL LOADNIL GETUPVAL GETGLOBAL GETTABLE SETGLOBAL SETUPVAL SETTABLE NEWTABLE SELF ADD SUB MUL DIV "
       "MOD POW UNM NOT LEN CONCAT JMP EQ LT LE TEST TESTSET CALL TAILCALL RETURN FORLOOP FORPREP TFORLOOP SETLIST CLOSE "
       "CLOSURE VARARG").split()
OP = {n: i for i, n in enumerate(OPS)}


def abc(op, a, b, c):
    return OP[op] | a << 6 | c << 14 | b << 23


def abx(op, a, bx):
    return OP[op] | a << 6 | bx << 14


def fields(i):
    """(op name, A, B, C, Bx)"""
    return OPS[i & 0x3F], (i >> 6) & 0xFF, (i >> 23) & 0x1FF, (i >> 14) & 0x1FF, i >> 14


class Func:
    pass


class _R:
    def __init__(self, b):
        self.b, self.o = b, 0

    def take(self, fmt):
        v = struct.unpack_from(fmt, self.b, self.o)
        self.o += struct.calcsize(fmt)
        return v[0]

    def string(self):
        n = self.take("<I")
        if not n:
            return None
        v = self.b[self.o:self.o + n - 1]
        self.o += n
        return v


def _read(r):
    f = Func()
    f.source = r.string()
    f.line, f.last = r.take("<i"), r.take("<i")
    f.nups, f.params, f.vararg, f.stack = (r.take("<B") for _ in range(4))
    f.code = [r.take("<I") for _ in range(r.take("<i"))]
    f.k = []
    for _ in range(r.take("<i")):
        t = r.take("<B")
        f.k.append(None if t == 0 else bool(r.take("<B")) if t == 1 else r.take("<d") if t == 3 else r.string())
    f.protos = [_read(r) for _ in range(r.take("<i"))]
    f.lines = [r.take("<i") for _ in range(r.take("<i"))]
    f.locals = [(r.string(), r.take("<i"), r.take("<i")) for _ in range(r.take("<i"))]
    f.upvals = [r.string() for _ in range(r.take("<i"))]
    return f


def load(b):
    if not b.startswith(HEADER):
        raise ValueError("not a Lua 5.1 script in this game's format")
    r = _R(b)
    r.o = len(HEADER)
    f = _read(r)
    if r.o != len(b):
        raise ValueError(f"{len(b) - r.o} bytes after the main function")
    return f


def _str(out, s):
    if s is None:
        out += struct.pack("<I", 0)
    else:
        out += struct.pack("<I", len(s) + 1) + s + b"\x00"


def _write(out, f):
    _str(out, f.source)
    out += struct.pack("<iiBBBB", f.line, f.last, f.nups, f.params, f.vararg, f.stack)
    out += struct.pack("<i", len(f.code)) + b"".join(struct.pack("<I", i) for i in f.code)
    out += struct.pack("<i", len(f.k))
    for k in f.k:
        if k is None:
            out += b"\x00"
        elif isinstance(k, bool):
            out += struct.pack("<BB", 1, k)
        elif isinstance(k, float):
            out += struct.pack("<Bd", 3, k)
        else:
            out += b"\x04"
            _str(out, k)
    out += struct.pack("<i", len(f.protos))
    for p in f.protos:
        _write(out, p)
    out += struct.pack("<i", len(f.lines)) + b"".join(struct.pack("<i", n) for n in f.lines)
    out += struct.pack("<i", len(f.locals))
    for name, a, b in f.locals:
        _str(out, name)
        out += struct.pack("<ii", a, b)
    out += struct.pack("<i", len(f.upvals))
    for u in f.upvals:
        _str(out, u)


def dump(f):
    out = bytearray(HEADER)
    _write(out, f)
    return bytes(out)


def roundtrip(b):
    if dump(load(b)) != b:
        raise ValueError("this script does not write back byte for byte")


def const(f, value):
    """the index of a constant (a str is stored as its bytes), added if missing"""
    v = value.encode() if isinstance(value, str) else value
    for i, k in enumerate(f.k):
        if type(k) is type(v) and k == v:
            return i
    f.k.append(v)
    return len(f.k) - 1


def insert(f, pc, instructions):
    """instructions placed before f.code[pc], given its line; only for code without jumps over pc (a table's layout)"""
    for i in f.code:
        if fields(i)[0] in ("JMP", "FORLOOP", "FORPREP", "TFORLOOP", "EQ", "LT", "LE", "TEST", "TESTSET", "CLOSURE"):
            raise ValueError("insert(): this function branches; its jumps would need moving")
    f.code[pc:pc] = instructions
    f.lines[pc:pc] = [f.lines[pc]] * len(instructions)
