"""Immutable RAM layout for the G100D V1.5 RAM bootstrap.

Only addresses and byte encodings live here; no camera or USB access occurs
on import.  The layout is deliberately pinned to the public v0.908 build:

* Stage-1 is 92 bytes at 0x05275914 and fits in a 148-byte all-FF cave.
* Stage-1 reads at most 448 KiB from A:\\G100DLDR.BIN into 0x05380000.
* Stage-2 patches the four-byte call at 0x04C4CB16 in RAM only.
* The RAM application's private state begins at 0x053E50C0.
"""
from __future__ import annotations

import struct

BASE = 0x04A80000

HOOK_OFF = 0x1CCB16
ORIG_TARGET_OFF = 0x1CBEF4
READFILE_OFF = 0x3A560A
DCACHE_CINV_OFF = 0x4A4050
ICACHE_INV_OFF = 0x4A4278

HOOK_RAM = BASE + HOOK_OFF
CAVE_OFF = 0x7F5914
CAVE_RAM = BASE + CAVE_OFF
PATH_RAM = 0x05275978
STATE_RAM = 0x05275990

LDR_BASE_RAM = 0x05380000
LDR_WINDOW = 0x70000
GSTATE_RAM = 0x053E50C0

CAVE_BLK = CAVE_RAM & ~0xFF
HOOK_BLK = HOOK_RAM & ~0xFF

EXPECT_HOOK_ORIG = bytes.fromhex("fff7edf9")
PATH_BYTES = b"A:\\G100DLDR.BIN\x00"
STATE_INIT = struct.pack("<IIII", 0, 0xDEAD0000, 0, 0)
assert len(PATH_BYTES) == 16 and len(STATE_INIT) == 16

# Read-only preflight anchors for the supported stock image.  These two words
# were recorded by the earlier P1 read-only G100D session and match the V1.5
# program image at file offsets 0x981E2 and 0xE0000.
VERSION_WORDS = ((0x04B181E2, b"\x50\x01"), (0x04B60000, b"\x50\x01"))


def encode_t2_branch(src: int, dst: int, link: bool) -> bytes:
    delta = dst - (src + 4)
    if (delta & 1) != 0 or not (-(1 << 24) <= delta < (1 << 24)):
        raise ValueError(f"Thumb-2 branch out of range: {src:#x} -> {dst:#x}")
    s = (delta >> 24) & 1
    i1 = (delta >> 23) & 1
    i2 = (delta >> 22) & 1
    imm10 = (delta >> 12) & 0x3FF
    imm11 = (delta >> 1) & 0x7FF
    j1 = (~(i1 ^ s)) & 1
    j2 = (~(i2 ^ s)) & 1
    hw1 = 0xF000 | (s << 10) | imm10
    hw2 = (0xD000 if link else 0x9000) | (j1 << 13) | (j2 << 11) | imm11
    return struct.pack("<HH", hw1, hw2)


def encode_t2_blx(src: int, dst_arm: int) -> bytes:
    if (dst_arm & 3) != 0:
        raise ValueError(f"BLX target is not ARM-aligned: {dst_arm:#x}")
    pc_aligned = (src + 4) & ~3
    delta = dst_arm - pc_aligned
    if (delta & 3) != 0 or not (-(1 << 24) <= delta < (1 << 24)):
        raise ValueError(f"Thumb-2 BLX out of range: {src:#x} -> {dst_arm:#x}")
    s = (delta >> 24) & 1
    i1 = (delta >> 23) & 1
    i2 = (delta >> 22) & 1
    imm10h = (delta >> 12) & 0x3FF
    imm10l = (delta >> 2) & 0x3FF
    j1 = (~(i1 ^ s)) & 1
    j2 = (~(i2 ^ s)) & 1
    hw1 = 0xF000 | (s << 10) | imm10h
    hw2 = 0xC000 | (j1 << 13) | (j2 << 11) | (imm10l << 1)
    return struct.pack("<HH", hw1, hw2)


def build_stub() -> bytes:
    """Return the exact 92-byte G100D V1.5 RAM Stage-1 blob."""
    s = bytearray()
    s += bytes.fromhex("70b5")                                      # push {r4,r5,r6,lr}
    s += encode_t2_branch(CAVE_OFF + 0x02, ORIG_TARGET_OFF, True)   # register SD volume
    s += bytes.fromhex("124c")                                      # ldr r4, =STATE_RAM
    s += bytes.fromhex("2068")                                      # ldr r0, [r4]
    s += bytes.fromhex("0130")                                      # adds r0,#1
    s += bytes.fromhex("2060")                                      # str r0, [r4]
    s += bytes.fromhex("114d")                                      # ldr r5, =LDR_BASE_RAM
    s += bytes.fromhex("4ff4e026")                                  # mov.w r6,#0x70000
    s += bytes.fromhex("2846")                                      # mov r0,r5
    s += bytes.fromhex("3146")                                      # mov r1,r6
    s += encode_t2_blx(CAVE_OFF + 0x18, DCACHE_CINV_OFF)            # dcache clean+invalidate
    s += bytes.fromhex("a4f11800")                                  # sub.w r0,r4,#0x18 -> path
    s += bytes.fromhex("2946")                                      # mov r1,r5
    s += bytes.fromhex("3246")                                      # mov r2,r6
    s += encode_t2_branch(CAVE_OFF + 0x24, READFILE_OFF, True)      # int readfile(path,buf,len)
    s += bytes.fromhex("6060")                                      # str r0,[r4,#4]
    s += bytes.fromhex("0828")                                      # cmp r0,#8
    s += bytes.fromhex("0edb")                                      # blt exit
    s += bytes.fromhex("2846")                                      # mov r0,r5
    s += bytes.fromhex("3146")                                      # mov r1,r6
    s += encode_t2_blx(CAVE_OFF + 0x32, DCACHE_CINV_OFF)            # dcache clean+invalidate
    s += bytes.fromhex("2868")                                      # ldr r0,[r5]
    s += bytes.fromhex("a060")                                      # str r0,[r4,#8]
    s += bytes.fromhex("0749")                                      # ldr r1,='G100'
    s += bytes.fromhex("8842")                                      # cmp r0,r1
    s += bytes.fromhex("05d1")                                      # bne exit
    s += encode_t2_blx(CAVE_OFF + 0x40, ICACHE_INV_OFF)             # icache invalidate
    s += bytes.fromhex("2068")                                      # ldr r0,[r4] (calls)
    s += bytes.fromhex("691d")                                      # adds r1,r5,#5
    s += bytes.fromhex("8847")                                      # blx r1
    s += bytes.fromhex("e060")                                      # str r0,[r4,#12]
    s += bytes.fromhex("70bd")                                      # pop {r4,r5,r6,pc}
    s += bytes.fromhex("00bf")                                      # nop
    s += struct.pack("<I", STATE_RAM)
    s += struct.pack("<I", LDR_BASE_RAM)
    s += struct.pack("<I", 0x30303147)                              # "G100"
    assert len(s) == 0x5C
    exit_off = 0x4C
    s[0x06] = (0x50 - ((0x06 + 4) & ~3)) // 4
    s[0x0E] = (0x54 - ((0x0E + 4) & ~3)) // 4
    s[0x2C] = (exit_off - (0x2C + 4)) // 2
    s[0x3A] = (0x58 - ((0x3A + 4) & ~3)) // 4
    s[0x3E] = (exit_off - (0x3E + 4)) // 2
    return bytes(s)


STUB_BYTES = build_stub()
if len(STUB_BYTES) != 92:
    raise AssertionError("unexpected Stage-1 size")
HOOK_PATCH_BYTES = encode_t2_branch(HOOK_OFF, CAVE_OFF, link=True)
if encode_t2_branch(HOOK_OFF, ORIG_TARGET_OFF, link=True) != EXPECT_HOOK_ORIG:
    raise AssertionError("stock hook encoding mismatch")

# (RAM address, required halfword, region).  Writes occur only at these sites.
EXPECTED_HALFWORDS: list[tuple[int, int, str]] = []
for _region, _base, _blob in (
    ("stub", CAVE_RAM, STUB_BYTES),
    ("path", PATH_RAM, PATH_BYTES),
    ("state", STATE_RAM, STATE_INIT),
):
    for _i in range(0, len(_blob), 2):
        EXPECTED_HALFWORDS.append((_base + _i, struct.unpack_from("<H", _blob, _i)[0], _region))
if len(EXPECTED_HALFWORDS) != 62:
    raise AssertionError("unexpected Stage-1 halfword count")

STAGE1_REGIONS = {"stub", "path", "state"}


def whitelist_check(addr: int, length: int = 2) -> None:
    """Refuse every halfword write outside the pinned RAM plan."""
    for _a, _v, region in EXPECTED_HALFWORDS:
        if region in STAGE1_REGIONS and addr == _a and length == 2:
            return
    if addr in (HOOK_RAM, HOOK_RAM + 2) and length == 2:
        return
    raise ValueError(f"address {addr:#010x} is outside the G100D RAM installer whitelist")


def bytes_at(block: bytes, block_base: int, addr: int, size: int) -> bytes:
    off = addr - block_base
    if off < 0 or off + size > len(block):
        raise ValueError(f"range {addr:#x}+{size} is outside block {block_base:#x}")
    return block[off:off + size]
