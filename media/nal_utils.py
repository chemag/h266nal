#!/usr/bin/env python3

# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

"""Small Annex B (H.266) helpers for writing the h266nal unit tests.

Usage:
  nal_utils.py list <stream.266>
      list the NAL units (index, offset, size, nal_unit_type, layer, tid)
  nal_utils.py carray <stream.266> <index> [--no-header]
      print the bytes of a NAL unit (escaped, as in the stream) as a C
      array, 8 bytes per line (without the 2-byte NAL unit header when
      --no-header is used)
  nal_utils.py bits <stream.266> <index> <start> [<end>]
      print the RBSP bits [start, end) of a NAL unit (bit offsets as in the
      ffmpeg trace_headers dump, which counts from the start of the NAL unit
      header, after removing the emulation prevention bytes), re-packed
      from bit 0 and padded with zero bits, as a C array. This is how the
      unit tests of the syntax structures that do not start at a byte
      boundary get their buffers.
"""

import sys


def find_nal_units(data):
    """Return the (offset, size) of the NAL units of an Annex B stream (the
    offset is the first byte after the start code)."""
    starts = []
    i = 0
    n = len(data)
    while i + 2 < n:
        if data[i] == 0 and data[i + 1] == 0 and data[i + 2] == 1:
            starts.append(i + 3)
            i += 3
        else:
            i += 1
    units = []
    for k, start in enumerate(starts):
        end = starts[k + 1] - 3 if k + 1 < len(starts) else n
        # trailing zero bytes belong to the next start code (zero_byte) or
        # are trailing_zero_8bits
        while end > start and data[end - 1] == 0:
            end -= 1
        units.append((start, end - start))
    return units


def unescape(data):
    out = bytearray()
    zeros = 0
    for b in data:
        if zeros >= 2 and b == 3:
            zeros = 0
            continue
        out.append(b)
        zeros = zeros + 1 if b == 0 else 0
    return bytes(out)


def carray(data):
    lines = []
    for i in range(0, len(data), 8):
        lines.append("      " + ", ".join("0x%02x" % b for b in data[i:i + 8])
                     + ",")
    if lines:
        lines[-1] = lines[-1].rstrip(",")
    return "\n".join(lines)


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 1
    cmd = argv[1]
    data = open(argv[2], "rb").read()
    units = find_nal_units(data)
    if cmd == "list":
        for i, (offset, size) in enumerate(units):
            h0, h1 = data[offset], data[offset + 1]
            print("%3i offset: 0x%06x size: %5i nal_unit_type: %2i "
                  "nuh_layer_id: %i nuh_temporal_id_plus1: %i" % (
                      i, offset, size, h1 >> 3, h0 & 0x3f, h1 & 0x07))
        return 0
    index = int(argv[3])
    offset, size = units[index]
    nal = data[offset:offset + size]
    if cmd == "carray":
        if "--no-header" in argv[4:]:
            nal = nal[2:]
        print(carray(nal))
        return 0
    if cmd == "bits":
        rbsp = unescape(nal)
        start = int(argv[4])
        end = int(argv[5]) if len(argv) > 5 else 8 * len(rbsp)
        bits = "".join("{:08b}".format(b) for b in rbsp)[start:end]
        bits += "0" * (-len(bits) % 8)
        out = bytes(int(bits[i:i + 8], 2) for i in range(0, len(bits), 8))
        print(carray(out))
        return 0
    print(__doc__)
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
