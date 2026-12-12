#!/usr/bin/env python3

# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

"""Cross-check the h266nal dump against "ffmpeg -bsf:v trace_headers".

For each stream, the script runs the h266nal tool (one field per line), and
compares, NAL unit by NAL unit, every coded syntax element in the ffmpeg
trace (the .266.bsf files) with the value that h266nal dumps:

* a trace field that h266nal does not dump is an error (MISSING),
* a field with a different value is an error (MISMATCH),
* a field that h266nal dumps, and is not in the trace, is an error (EXTRA),
  unless it is a derived value (any name with an uppercase letter), or a
  known element that ffmpeg does not trace (see OURS_ONLY below).

Fields are compared by name, without their indices: for each syntax
element name, the sequence of values in a NAL unit must be the same in
both. h266nal keeps the coded order in its vectors (the same order in which
the trace prints the values), and ffmpeg prints several elements without
their spec indices (e.g. the ref_pic_list_struct() fields), so an
index-free comparison is the one that works for both.

ffmpeg does not trace EOS, EOB, FD, and reserved or unspecified NAL units
(not even their NAL unit headers), so the h266nal NAL units of those types
are skipped. The parameter sets in the "Extradata" section of the trace
(the ones the vvc demuxer puts in the codec extradata) are skipped too:
they are traced again in the first packet.

Usage:
  check_trace.py [--h266nal <tool>] [--ffmpeg <ffmpeg>] [--jobs <n>]
      <stream.266>...
(each stream needs its <stream.266>.bsf trace next to it, unless --ffmpeg
is used: then the trace is produced on the fly, which is the way to check
streams that are not kept with their traces, such as the conformance
bitstreams)
"""

import argparse
import multiprocessing
import re
import subprocess
import sys

TRACE_FIELD_RE = re.compile(
    r"^\[trace_headers @ [^\]]+\] (\d+)\s+(\S+)\s+([01]*)\s*=\s*(-?\d+)\s*$")

# trace fields that are not syntax elements of a parsed structure, or that
# h266nal does not keep (alignment and trailing bits)
TRACE_IGNORE_RE = re.compile(
    r"^(rbsp_stop_one_bit|rbsp_alignment_zero_bit|"
    r"byte_alignment_bit_equal_to_one|byte_alignment_bit_equal_to_zero|"
    r"gci_alignment_zero_bit|ptl_reserved_zero_bit|"
    r"vps_ptl_alignment_zero_bit|sps_vui_alignment_zero_bit|"
    r"vui_payload_bit_equal_to_one|vui_payload_bit_equal_to_zero|"
    r"bit_equal_to_one|bit_equal_to_zero|"
    # the sei_payload() and vui_payload() extension data (h266nal keeps
    # only its length)
    r"reserved_payload_extension_data|"
    # the sei_message() payload type and size bytes (compared as
    # payload_type and payload_size, see below)
    r"ff_byte)$")

# ffmpeg names that differ from h266nal (spec) names
TRACE_RENAME = {
    # SEI payloads that ffmpeg does not parse, and that h266nal keeps raw
    "payload_byte": "payload",
    # user_data_unregistered()
    "user_data_payload_byte": "payload",
}

# SEI payloads that ffmpeg parses, and that h266nal keeps raw (as
# "payload"): filler payload, film grain characteristics (19), frame packing
# arrangement (45), display orientation (47), and frame-field information
# (168). Their trace fields are not compared (they are counted as such).
UNPARSED_SEI_RE = re.compile(
    r"^(fg_\w+|fp_\w+|do_\w+|ffi_\w+|filler_payload_\w*)$")

# h266nal fields that are not in the trace
OURS_ONLY = {
    # metadata, not syntax
    "offset", "length", "parsed_length", "checksum", "width", "height",
    # the vui_payload() extension data length
    "vui_reserved_payload_extension_data_length",
}

# h266nal names that ffmpeg prints with a different name
OURS_RENAME_RE = [
    # every *_extension_data_flag is printed as "extension_data"
    (re.compile(r"^\w+_extension_data_flag$"), "extension_data"),
]

# NAL unit types that ffmpeg does not trace: EOS_NUT (21), EOB_NUT (22),
# FD_NUT (25), the reserved non-VCL types (26, 27), the unspecified types
# (28 to 31), and the reserved VCL types (4 to 6, 11)
UNTRACED_NAL_UNIT_TYPES = {4, 5, 6, 11, 21, 22, 25, 26, 27, 28, 29, 30, 31}


def base_name(name):
    return name.split("[")[0]


def base_name_any(name):
    # remove every index, wherever it is (display_primaries[0]_x)
    return re.sub(r"\[[^\]]*\]", "", name)


def trace_lines(path, ffmpeg):
    """The lines of the trace of a stream: its .bsf file, or the output of
    ffmpeg."""
    if ffmpeg is None:
        with open(path + ".bsf", errors="replace") as fin:
            yield from fin
        return
    proc = subprocess.Popen(
        [ffmpeg, "-hide_banner", "-i", path, "-c:v", "copy", "-bsf:v",
         "trace_headers", "-f", "null", "-"],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True,
        errors="replace")
    yield from proc.stderr
    proc.wait()


def parse_trace(lines):
    """Return the list of NAL units, each a dict with "fields" (base name ->
    list of values, in trace order) and "partial" (ffmpeg failed to read
    it)."""
    nal_units = []
    current = None
    in_packets = False
    ff_bytes = 0
    for line in lines:
        line = line.rstrip("\n")
        if "] Packet: " in line:
            in_packets = True
            continue
        if not in_packets:
            continue
        if "Failed to read unit" in line or "Bitstream ended" in line:
            if current is not None:
                current["partial"] = True
            continue
        m = TRACE_FIELD_RE.match(line)
        if m is None:
            continue
        name, value = m.group(2), int(m.group(4))
        if name == "forbidden_zero_bit":
            current = {"fields": {}, "partial": False}
            nal_units.append(current)
        if current is None:
            continue
        # sei_message(): payloadType and payloadSize are the sum of the
        # ff_byte (0xff) values and the last byte
        if name == "ff_byte":
            ff_bytes += 1
            continue
        if name in ("last_payload_type_byte", "last_payload_size_byte"):
            value += 255 * ff_bytes
            ff_bytes = 0
            name = ("payload_type" if name == "last_payload_type_byte" else
                    "payload_size")
        base = base_name(name)
        if TRACE_IGNORE_RE.match(base):
            continue
        base = TRACE_RENAME.get(base, base)
        current["fields"].setdefault(base, []).append(value)
    return nal_units


# a leaf may have an index in the middle (display_primaries[0]_x) and a
# human-readable suffix (the SEI dumps: "1000 cd/m^2")
LEAF_RE = re.compile(r"^\s*([A-Za-z_][\w\[\]]*): (-?\d+)(\s.*)?$")
ARRAY_RE = re.compile(r"^\s*([A-Za-z_]\w*) \{([-\d{} ]*)\}\s*$")
UUID_RE = re.compile(r"^\s*(uuid_iso_iec_11578): ([0-9a-f-]{36})\s*$")
BLOCK_RE = re.compile(r"^\s*(.+?) \{$")
NAL_UNIT_TYPE_RE = re.compile(r"^\s*nal_unit_type: (\d+)\s*$")


def parse_dump(text):
    """Return the list of NAL units of an h266nal --no-as-one-line dump,
    each a tuple (nal_unit_type, dict base name -> list of values)."""
    nal_units = []
    current = None
    for line in text.splitlines():
        if line.startswith("nal_unit {"):
            current = [None, {}]
            nal_units.append(current)
            blocks = ["nal_unit"]
            continue
        if current is None:
            continue
        m = NAL_UNIT_TYPE_RE.match(line)
        if m and current[0] is None:
            current[0] = int(m.group(1))
        stripped = line.strip()
        if stripped == "}":
            if blocks:
                blocks.pop()
            continue
        m = BLOCK_RE.match(line)
        if m:
            blocks.append(m.group(1))
            continue
        m = UUID_RE.match(line)
        if m:
            uuid = m.group(2).replace("-", "")
            current[1].setdefault(m.group(1), []).extend(
                int(uuid[i:i + 2], 16) for i in range(0, 32, 2))
            continue
        m = ARRAY_RE.match(line)
        if m:
            name = m.group(1)
            values = [int(v) for v in re.findall(r"-?\d+", m.group(2))]
            current[1].setdefault(rename_ours(name), []).extend(values)
            continue
        m = LEAF_RE.match(line)
        if m:
            name = base_name_any(m.group(1))
            # the SEI payload dumps repeat the payload size (it is not a
            # syntax element of the payload)
            if name == "payload_size" and blocks and \
                    blocks[-1] != "sei message":
                continue
            current[1].setdefault(rename_ours(name), []).append(
                int(m.group(2)))
    return [(t, f) for t, f in nal_units]


def rename_ours(name):
    for regexp, repl in OURS_RENAME_RE:
        if regexp.match(name):
            return repl
    return name


def is_ours_only(name):
    return any(c.isupper() for c in name) or name in OURS_ONLY


def check_stream(h266nal, path, verbose, ffmpeg=None):
    trace = parse_trace(trace_lines(path, ffmpeg))
    proc = subprocess.run([h266nal, "--no-as-one-line", "-i", path],
                          capture_output=True, text=True)
    ours_all = parse_dump(proc.stdout)
    ours = [f for t, f in ours_all if t not in UNTRACED_NAL_UNIT_TYPES]
    skipped = len(ours_all) - len(ours)
    errors = []
    if len(trace) != len(ours):
        errors.append("NAL unit count: trace %i, h266nal %i" % (len(trace),
                                                                len(ours)))
    checked = 0
    unparsed = 0
    names = set()
    for num, (tnal, onal) in enumerate(zip(trace, ours)):
        if "payload" in onal and "payload" not in tnal["fields"]:
            # an SEI payload that h266nal keeps raw
            for name in [n for n in tnal["fields"] if UNPARSED_SEI_RE.match(n)]:
                unparsed += len(tnal["fields"].pop(name))
            del onal["payload"]
        for name, values in tnal["fields"].items():
            names.add(name)
            if name not in onal:
                errors.append("nal %i: MISSING %s (trace %s)" %
                              (num, name, values[:8]))
                continue
            ovalues = onal[name]
            if tnal["partial"]:
                # ffmpeg stopped mid-NAL unit: only check what it read
                ovalues = ovalues[:len(values)]
            if ovalues != values:
                errors.append("nal %i: MISMATCH %s (trace %s, h266nal %s)" %
                              (num, name, values[:8], ovalues[:8]))
            else:
                checked += len(values)
        if tnal["partial"]:
            continue
        for name, values in onal.items():
            if name not in tnal["fields"] and not is_ours_only(name) and \
                    values:
                errors.append("nal %i: EXTRA %s (h266nal %s)" %
                              (num, name, values[:8]))
    status = "ok" if not errors else "FAILED"
    out = []
    out.append("%s: %s (%i NAL units, %i skipped, %i values checked, %i distinct "
          "names, %i values in raw SEI payloads, exit %i)" % (
              path, status, len(ours), skipped, checked, len(names),
              unparsed, proc.returncode))
    for error in errors[:(None if verbose else 20)]:
        out.append("  " + error)
    if proc.returncode != 0:
        errors.append("h266nal exit code %i" % proc.returncode)
        if verbose:
            out.append("  " + proc.stderr.strip().replace("\n", "\n  "))
    return not errors, names, checked, "\n".join(out)


def check_stream_star(args):
    return check_stream(*args)


def main(argv):
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument("--h266nal", default="../build/tools/h266nal",
                        help="h266nal tool binary")
    parser.add_argument("--ffmpeg", default=None,
                        help="produce the traces with this ffmpeg binary, "
                        "instead of reading the .bsf files")
    parser.add_argument("-j", "--jobs", type=int, default=1,
                        help="number of streams checked in parallel")
    parser.add_argument("-v", "--verbose", action="store_true")
    parser.add_argument("--list-names", action="store_true",
                        help="print the names of the checked fields")
    parser.add_argument("streams", nargs="+")
    options = parser.parse_args(argv[1:])
    all_ok = True
    all_names = set()
    total = 0
    args = [(options.h266nal, path, options.verbose, options.ffmpeg)
            for path in options.streams]
    if options.jobs > 1:
        pool = multiprocessing.Pool(options.jobs)
        results = pool.imap(check_stream_star, args)
    else:
        results = map(check_stream_star, args)
    failed = []
    for path, (ok, names, checked, out) in zip(options.streams, results):
        print(out, flush=True)
        if not ok:
            failed.append(path)
        all_ok = all_ok and ok
        all_names |= names
        total += checked
    print("%i streams, %i values checked, %i distinct field names: %s" %
          (len(options.streams), total, len(all_names),
           "ok" if all_ok else "FAILED"))
    if failed:
        print("failed: " + " ".join(failed))
    if options.list_names:
        print(" ".join(sorted(all_names)))
    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
