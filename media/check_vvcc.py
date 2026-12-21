#!/usr/bin/env python3

# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

"""Check the h266nal vvcC parser against the SPS of the same stream.

For each stream, build a vvcC from its first VPS (if any), SPS, and PPS
with make_vvcc.py, and parse it with the h266nal tool (--vvcc-file). Then:

* the record has to parse, and has to parse fully: the parse succeeds
  with all its bytes, and fails without the last one (the parser does not
  check for trailing bytes itself, so this shows that it reads up to the
  last byte, not past it),
* the general_constraints_info() that h266nal parses out of the record's
  general_constraint_info field (native_ptl) has to be the same, field by
  field, as the one it parses out of the profile_tier_level() of the
  stream's SPS (the h266nal dump of the stream's parameter sets, parsed on
  their own).

Only the parameter sets at the start of each stream are read (the first
--max-bytes bytes), so that this is quick on large streams. A stream whose
first SPS has no profile_tier_level() (sps_ptl_dpb_hrd_params_present_flag
0) is skipped, and so is a 16-bit one (the record's bit_depth_minus8 is
u(3)), unless --clamp-bit-depth is used, which writes bit_depth_minus8 7
for it: not a valid record, but one that checks the PTL all the same.

Usage:
  check_vvcc.py [--h266nal <tool>] [--max-bytes <n>] <stream.266>...
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_vvcc  # noqa: E402


def run(tool, args):
    p = subprocess.run([tool, '--no-as-one-line'] + args,
                       capture_output=True, text=True, timeout=300)
    return p.returncode, p.stdout


def block(text, start):
    """Return the lines, stripped, of the '<name> {' block that opens at
    offset start."""
    out = []
    depth = 0
    for line in text[start:].splitlines():
        out.append(line.strip())
        depth += line.count('{') - line.count('}')
        if depth == 0:
            break
    return out


def gci_after(text, anchor):
    """The general_constraints_info block after the first anchor match."""
    m = re.search(anchor, text)
    if m is None:
        return None
    g = text.find('general_constraints_info {', m.end())
    if g < 0:
        return None
    return block(text, g)


def check(tool, path, max_bytes, clamp_bit_depth, tmpdir):
    with open(path, 'rb') as f:
        data = f.read(max_bytes)
    vps, sps, pps = make_vvcc.first_parameter_sets(data)
    try:
        vvcc = make_vvcc.write_vvcc(vps, sps, pps, clamp_bit_depth)
    except ValueError as e:
        return 'skip', str(e)
    vvcc_file = os.path.join(tmpdir, 'record.vvcc')
    short_file = os.path.join(tmpdir, 'short.vvcc')
    ps_file = os.path.join(tmpdir, 'ps.266')
    with open(vvcc_file, 'wb') as f:
        f.write(vvcc)
    with open(short_file, 'wb') as f:
        f.write(vvcc[:-1])
    with open(ps_file, 'wb') as f:
        for nal in (vps, sps, pps):
            if nal is not None:
                f.write(b'\x00\x00\x00\x01' + nal)
    rc, record_dump = run(tool, ['--vvcc-file', vvcc_file])
    if rc != 0 or 'configuration_box {' not in record_dump:
        return 'FAIL', 'the vvcC does not parse'
    rc_short, _ = run(tool, ['--vvcc-file', short_file])
    if rc_short == 0:
        return 'FAIL', 'the vvcC parses without its last byte'
    rc, ps_dump = run(tool, ['-i', ps_file])
    if rc != 0:
        return 'FAIL', 'the parameter sets do not parse'
    record_gci = gci_after(record_dump, r'native_ptl \{')
    sps_gci = gci_after(ps_dump, r'\n *sps \{')
    if record_gci is None or sps_gci is None:
        return 'FAIL', 'no general_constraints_info in a dump'
    if record_gci != sps_gci:
        diff = [(a, b) for a, b in zip(record_gci, sps_gci) if a != b]
        return 'FAIL', ('general_constraints_info differs: %s' %
                        (diff[:3] or 'different lengths'))
    present = re.search(r'gci_present_flag: (\d+)', '\n'.join(sps_gci))
    num_bytes = re.search(r'num_bytes_constraint_info: (\d+)', record_dump)
    info = ('gci_present_flag %s, num_bytes_constraint_info %s, '
            '%i dump lines' % (present.group(1), num_bytes.group(1),
                               len(sps_gci)))
    bit_depth_minus8 = make_vvcc.parse_sps(
        make_vvcc.unescape(sps))['sps_bitdepth_minus8']
    if bit_depth_minus8 > 7:
        info += ', bit_depth_minus8 %i written as 7' % bit_depth_minus8
    return 'ok', info


def main(argv):
    parser = argparse.ArgumentParser(
        description=__doc__,
        formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--h266nal', default='../build/tools/h266nal')
    parser.add_argument('--max-bytes', type=int, default=4 << 20)
    parser.add_argument('--clamp-bit-depth', action='store_true',
                        help='write bit_depth_minus8 7 for 16-bit streams, '
                        'instead of skipping them')
    parser.add_argument('streams', nargs='+')
    options = parser.parse_args(argv[1:])
    counts = {'ok': 0, 'FAIL': 0, 'skip': 0}
    gci_present = 0
    with tempfile.TemporaryDirectory() as tmpdir:
        for path in options.streams:
            status, info = check(options.h266nal, path, options.max_bytes,
                                 options.clamp_bit_depth, tmpdir)
            counts[status] += 1
            if status == 'ok' and info.startswith('gci_present_flag 1'):
                gci_present += 1
            print('%s: %s (%s)' % (path, status, info))
    print('%i streams: %i ok (%i with gci_present_flag 1), %i failed, '
          '%i skipped' % (len(options.streams), counts['ok'], gci_present,
                          counts['FAIL'], counts['skip']))
    return 1 if counts['FAIL'] else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
