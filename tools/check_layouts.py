r"""Compares the field layouts of the structures that go over the network or into a file between two
builds, an x86 and an x64 one (or VC++ 2005 and the current compiler):

    build.cmd WIRE_CHECK=1 servers gameserver
    build.cmd WIRE_CHECK=1 ARCH=x64 servers gameserver
    python tools\check_layouts.py [build\wire build\x64\wire]

tools\check_packets.py compares the size of every such type. That misses a member that moved
while the size stayed the same: {DWORD a; __int64 b;} and {void* a; __int64 b;} both have 16 bytes
on x86 and on x64, because the padding takes up the wider pointer. This script reads the types out
of the PDB files (<folder>\bin\*.pdb), takes every type a WIRE_CHECK build marked in the objects
(<folder>\obj), breaks it down to its plain fields and compares offset, size and kind of each.
A pointer in such a type is an error too, unless the type is in POINTERS_ALLOWED.

Exit code 1 with a list when something differs.
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_packets  # noqa: E402

# Structures that carry a pointer of the sending process which nobody reads (the originals send
# them like that). Their pointer is a 4-byte slot in every build, see BSLib\WirePtr.h.
POINTERS_ALLOWED = {'SERVER_BODY', 'CERT_SHARD', 'CERT_FARM_CONTENT'}

SIMPLE = {0x10: ('i', 1), 0x20: ('u', 1), 0x68: ('i', 1), 0x69: ('u', 1), 0x70: ('i', 1),
          0x7c: ('u', 1), 0x30: ('b', 1), 0x11: ('i', 2), 0x21: ('u', 2), 0x71: ('u', 2),
          0x72: ('i', 2), 0x73: ('u', 2), 0x7a: ('u', 2), 0x12: ('i', 4), 0x22: ('u', 4),
          0x74: ('i', 4), 0x75: ('u', 4), 0x08: ('u', 4), 0x13: ('i', 8), 0x23: ('u', 8),
          0x76: ('i', 8), 0x77: ('u', 8), 0x40: ('f', 4), 0x41: ('f', 8), 0x42: ('f', 10)}


def msf_streams(data, wanted):
    """The wanted streams of a PDB file (the MSF 7.00 container)."""
    if not data.startswith(b'Microsoft C/C++ MSF 7.00\r\n\x1aDS'):
        raise ValueError('not a PDB 7.00 file')
    block, _, _, dir_bytes, _, map_block = struct.unpack_from('<6I', data, 32)

    def blocks(numbers, size):
        return b''.join(data[n * block:(n + 1) * block] for n in numbers)[:size]
    count = (dir_bytes + block - 1) // block
    numbers = struct.unpack_from('<%dI' % count, data, map_block * block)
    directory = blocks(numbers, dir_bytes)
    n = struct.unpack_from('<I', directory)[0]
    sizes = struct.unpack_from('<%dI' % n, directory, 4)
    at, out = 4 + 4 * n, {}
    for i, size in enumerate(sizes):
        c = 0 if size == 0xffffffff else (size + block - 1) // block
        if i in wanted:
            out[i] = blocks(struct.unpack_from('<%dI' % c, directory, at), size if c else 0)
        at += 4 * c
    return out


def numeric(d, at):
    v = struct.unpack_from('<H', d, at)[0]
    if v < 0x8000:
        return v, at + 2
    fmt = {0x8000: 'b', 0x8001: 'h', 0x8002: 'H', 0x8003: 'i', 0x8004: 'I', 0x8009: 'q',
           0x800a: 'Q'}[v]
    return struct.unpack_from('<' + fmt, d, at + 2)[0], at + 2 + struct.calcsize(fmt)


def zstr(d, at):
    end = d.index(b'\0', at)
    return d[at:end].decode('latin-1'), end + 1


class Types:
    """The type records of a PDB."""
    def __init__(self, path):
        with open(path, 'rb') as f:
            self.d = msf_streams(f.read(), {2})[2]
        d = self.d
        _, header, self.first, last, size = struct.unpack_from('<5I', d)
        self.at, pos = [], header
        while pos < header + size:
            self.at.append(pos)
            pos += 2 + struct.unpack_from('<H', d, pos)[0]
        self.named = {}
        for i, pos in enumerate(self.at):
            kind = struct.unpack_from('<H', d, pos + 2)[0]
            if kind in (0x1504, 0x1505, 0x1506, 0x1519):
                prop = struct.unpack_from('<H', d, pos + 6)[0]
                if prop & 0x80:         # a forward reference
                    continue
                at = pos + (12 if kind == 0x1506 else 20)
                length, at = numeric(d, at)
                self.named.setdefault(zstr(d, at)[0], (self.first + i, length))

    def leaves(self, index, base=0, depth=0):
        """[(offset, kind, size)] of a type, and its size."""
        d = self.d
        if index < self.first:
            mode, kind = index >> 8 & 0xf, index & 0xff
            if mode:
                size = {4: 4, 6: 8}.get(mode, 4)
                return [(base, 'pointer', size)], size
            if kind not in SIMPLE:
                return [(base, 'simple%x' % kind, 0)], 0
            return [(base,) + SIMPLE[kind]], SIMPLE[kind][1]
        pos = self.at[index - self.first]
        kind = struct.unpack_from('<H', d, pos + 2)[0]
        if kind == 0x1001:                      # LF_MODIFIER
            return self.leaves(struct.unpack_from('<I', d, pos + 4)[0], base, depth)
        if kind == 0x1002:                      # LF_POINTER
            size = struct.unpack_from('<I', d, pos + 8)[0] >> 13 & 0x3f or 4   # VC++ 2005 writes 0
            return [(base, 'pointer', size)], size
        if kind == 0x1507:                      # LF_ENUM
            return self.leaves(struct.unpack_from('<I', d, pos + 8)[0], base, depth)
        if kind == 0x1205:                      # LF_BITFIELD
            t, length, start = struct.unpack_from('<IBB', d, pos + 4)
            under, size = self.leaves(t, base, depth)
            return [(base, 'bits%d:%d' % (start, length), size)], size
        if kind == 0x1503:                      # LF_ARRAY
            elem = struct.unpack_from('<I', d, pos + 4)[0]
            total, _ = numeric(d, pos + 12)
            one, size = self.leaves(elem, 0, depth + 1)
            if not size:
                return [(base, 'array', total)], total
            if len(one) == 1:                   # of a plain type: one entry
                return [(base, one[0][1] + '[%d]' % (total // size), one[0][2])], total
            return [(base + n * size + o, k, s) for n in range(total // size)
                    for o, k, s in one], total
        if kind in (0x1504, 0x1505, 0x1506, 0x1519):
            fields = struct.unpack_from('<I', d, pos + 8)[0]
            at = pos + (12 if kind == 0x1506 else 20)
            total, at = numeric(d, at)
            name = zstr(d, at)[0]
            if struct.unpack_from('<H', d, pos + 6)[0] & 0x80:
                if name not in self.named:
                    return [(base, 'incomplete ' + name, 0)], 0
                return self.leaves(self.named[name][0], base, depth)
            return self.fields(fields, base, depth + 1), total
        return [(base, 'record%x' % kind, 0)], 0

    def fields(self, index, base, depth):
        d, out = self.d, []
        if not index:
            return out
        pos = self.at[index - self.first]
        end, at = pos + 2 + struct.unpack_from('<H', d, pos)[0], pos + 4
        while at < end:
            if d[at] >= 0xf0:
                at += d[at] & 0xf or 1
                continue
            kind = struct.unpack_from('<H', d, at)[0]
            if kind == 0x150d:                  # member
                t = struct.unpack_from('<I', d, at + 4)[0]
                off, at = numeric(d, at + 8)
                _, at = zstr(d, at)
                out += self.leaves(t, base + off, depth)[0]
            elif kind == 0x1400:                # base class
                t = struct.unpack_from('<I', d, at + 4)[0]
                off, at = numeric(d, at + 8)
                out += self.leaves(t, base + off, depth)[0]
            elif kind in (0x1401, 0x1402):      # virtual base
                out.append((base, 'virtual base', 0))
                _, at = numeric(d, at + 12)
                _, at = numeric(d, at)
            elif kind == 0x1409:                # vtable pointer
                out.append((base, 'vtable pointer', 0))
                at += 8
            elif kind == 0x150e or kind == 0x1510 or kind == 0x150f:    # static, nested, methods
                _, at = zstr(d, at + 8)
            elif kind == 0x1511:                # one method
                attr = struct.unpack_from('<H', d, at + 2)[0] >> 2 & 7
                _, at = zstr(d, at + (12 if attr in (4, 6) else 8))
            elif kind == 0x1502:                # enumerator
                _, at = numeric(d, at + 4)
                _, at = zstr(d, at)
            elif kind == 0x1404:                # continued in another record
                out += self.fields(struct.unpack_from('<I', d, at + 4)[0], base, depth)
                at += 8
            else:
                raise ValueError('field record %x' % kind)
        return out


def pdb_types(folder):
    found = {}
    for name in sorted(os.listdir(os.path.join(folder, 'bin'))):
        if name.lower().endswith('.pdb'):
            found[name.lower()] = Types(os.path.join(folder, 'bin', name))
    return found


def marked_names(folder):
    """The structure names the objects mark (templates and plain types are left out)."""
    names = set()
    for types in check_packets.objects(os.path.join(folder, 'obj')).values():
        for t in types:
            code = t.rpartition('$0')[0]
            m = re.match(r'^[UVT]([\w@]+)@@$', code)
            if m:
                names.add('::'.join(reversed([p for p in m.group(1).split('@') if p])))
    return names


def main():
    roots = [a for a in sys.argv[1:] if not a.startswith('-')] or ['build\\wire', 'build\\x64\\wire']
    if len(roots) != 2:
        sys.exit(__doc__)
    names = marked_names(roots[0]) | marked_names(roots[1])
    left, right = pdb_types(roots[0]), pdb_types(roots[1])
    errors, checked, missing = set(), set(), set(names)
    for pdb in sorted(set(left) & set(right)):
        a, b = left[pdb], right[pdb]
        for name in names:
            if name not in a.named or name not in b.named:
                continue
            missing.discard(name)
            checked.add(name)
            la, sa = a.leaves(a.named[name][0])
            lb, sb = b.leaves(b.named[name][0])
            la, lb = sorted(la), sorted(lb)
            if sa != sb:
                errors.add('%s (%s): %d and %d bytes' % (name, pdb, sa, sb))
            if name in POINTERS_ALLOWED:
                # (checked for the same offset and 4 bytes: u4 is the handle of the x64 build)
                la, lb = ([(o, 'u' if k == 'pointer' and n == 4 else k, n) for o, k, n in x]
                          for x in (la, lb))
            if la != lb:
                first = next((p for p in zip(la, lb) if p[0] != p[1]), (la[-1:], lb[-1:]))
                errors.add('%s (%s): the fields differ, first %s and %s' % ((name, pdb) + first))
            if name not in POINTERS_ALLOWED and any('pointer' in k for _, k, _ in la + lb):
                errors.add('%s (%s): has a pointer' % (name, pdb))
    for e in sorted(errors):
        print(e)
    for name in sorted(missing):
        print('not in a pair of PDB files: ' + name)
    print('%d structures compared field by field, %d differences, %d not found'
          % (len(checked), len(errors), len(missing)))
    return 1 if errors or not checked else 0


if __name__ == '__main__':
    sys.exit(main())
