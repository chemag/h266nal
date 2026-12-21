#!/usr/bin/env python3

# SPDX-FileCopyrightText: Copyright (c) 2026 Meta Platforms, Inc.
# SPDX-License-Identifier: BSD-3-Clause

"""Build a vvcC box payload from the parameter sets of an H.266 stream.

Writes the payload of a VvcConfigurationBox ('vvcC'): the FullBox version
(0) and flags (0), then a VvcDecoderConfigurationRecord (ISO/IEC
14496-15:2022, Section 11.2.4.2), with the VvcPTLRecord (Section 11.2.4.1)
taken from the profile_tier_level() of the first SPS (ITU-T H.266, Section
7.3.3.1), and one array for each of the first VPS (if any), SPS, and PPS of
the stream, in that order.

The VvcPTLRecord fields are copied bit for bit from the SPS
profile_tier_level(): general_profile_idc, general_tier_flag,
general_level_idc, then ptl_frame_only_constraint_flag,
ptl_multilayer_enabled_flag, and the whole general_constraints_info()
(Section 7.3.3.2: gci_present_flag, the constraint flags,
gci_num_additional_bits and the additional bits, and the
gci_alignment_zero_bit bits), which together are a whole number of bytes,
num_bytes_constraint_info. With gci_present_flag 0 that is 1 byte; with
gci_present_flag 1, 2 + 1 + 71 + 8 + gci_num_additional_bits bits, rounded
up to a byte. Then ptl_sublayer_level_present_flag[ i ] and the
sublayer_level_idc[ i ] (the same order in both), ptl_num_sub_profiles,
and general_sub_profile_idc[ j ]. The other record fields come from the
SPS: num_sublayers (sps_max_sublayers_minus1 + 1), chroma_format_idc,
bit_depth_minus8, max_picture_width, and max_picture_height. ols_idx,
constant_frame_rate, and avg_frame_rate are 0 (unspecified), and
LengthSizeMinusOne is 3.

The NAL units in the arrays are kept as in the stream (with their NAL
unit header and emulation prevention bytes); the record itself is not
escaped, so the PTL bits are read from the SPS RBSP.

Only an SPS that carries profile_tier_level() (sps_ptl_dpb_hrd_params_
present_flag 1) is supported, and bit depths of at most 15 (the record's
bit_depth_minus8 is u(3)).

Usage:
  make_vvcc.py <stream.266> <output.vvcc>
"""

import sys

VPS_NUT = 14
SPS_NUT = 15
PPS_NUT = 16


def find_nal_units(data):
    """Return the NAL units (bytes, escaped) of an Annex B stream."""
    starts = []
    i = data.find(b'\x00\x00\x01')
    while i >= 0:
        starts.append(i + 3)
        i = data.find(b'\x00\x00\x01', i + 3)
    units = []
    for k, start in enumerate(starts):
        end = starts[k + 1] - 3 if k + 1 < len(starts) else len(data)
        # trailing zero bytes belong to the next start code (zero_byte) or
        # are trailing_zero_8bits
        while end > start and data[end - 1] == 0:
            end -= 1
        units.append(data[start:end])
    return units


def unescape(data):
    """Remove the emulation prevention bytes (Section 7.4.2)."""
    out = bytearray()
    zeros = 0
    for b in data:
        if zeros >= 2 and b == 3:
            zeros = 0
            continue
        out.append(b)
        zeros = zeros + 1 if b == 0 else 0
    return bytes(out)


class BitReader:
    def __init__(self, data, pos=0):
        self.data = data
        self.pos = pos

    def u(self, n):
        val = 0
        for _ in range(n):
            if self.pos >= len(self.data) * 8:
                raise ValueError('read past the end of the RBSP')
            bit = (self.data[self.pos // 8] >> (7 - self.pos % 8)) & 1
            val = (val << 1) | bit
            self.pos += 1
        return val

    def ue(self):
        zeros = 0
        while self.u(1) == 0:
            zeros += 1
            if zeros > 32:
                raise ValueError('invalid ue(v)')
        return (1 << zeros) - 1 + self.u(zeros)

    def skip(self, n):
        self.pos += n

    def byte_aligned(self):
        return self.pos % 8 == 0


class BitWriter:
    def __init__(self):
        self.bits = []

    def u(self, n, val):
        if val < 0 or val >= (1 << n):
            raise ValueError('value %i does not fit in %i bits' % (val, n))
        for i in range(n - 1, -1, -1):
            self.bits.append((val >> i) & 1)

    def bytes(self, data):
        for b in data:
            self.u(8, b)

    def getvalue(self):
        assert len(self.bits) % 8 == 0, 'not byte aligned'
        out = bytearray()
        for i in range(0, len(self.bits), 8):
            b = 0
            for bit in self.bits[i:i + 8]:
                b = (b << 1) | bit
            out.append(b)
        return bytes(out)


def ceil_log2(x):
    return (x - 1).bit_length() if x > 1 else 0


def parse_sps(rbsp):
    """Parse the SPS fields the record needs (Section 7.3.2.4). rbsp
    includes the 2-byte NAL unit header."""
    r = BitReader(rbsp, 16)
    sps = {}
    sps['sps_seq_parameter_set_id'] = r.u(4)
    sps['sps_video_parameter_set_id'] = r.u(4)
    max_sublayers_minus1 = r.u(3)
    sps['sps_max_sublayers_minus1'] = max_sublayers_minus1
    sps['sps_chroma_format_idc'] = r.u(2)
    ctb_log2_size = r.u(2) + 5
    ptl_present = r.u(1)
    if not ptl_present:
        raise ValueError('the SPS has no profile_tier_level() '
                         '(sps_ptl_dpb_hrd_params_present_flag 0)')
    # profile_tier_level( 1, sps_max_sublayers_minus1 ) (Section 7.3.3.1)
    assert r.byte_aligned()
    ptl = {}
    ptl['general_profile_idc'] = r.u(7)
    ptl['general_tier_flag'] = r.u(1)
    ptl['general_level_idc'] = r.u(8)
    # the constraint info bytes: ptl_frame_only_constraint_flag,
    # ptl_multilayer_enabled_flag, and general_constraints_info(), which
    # ends byte aligned
    ci_start = r.pos
    assert ci_start % 8 == 0
    r.skip(2)
    # general_constraints_info() (Section 7.3.3.2)
    gci_present_flag = r.u(1)
    if gci_present_flag:
        # the 71 bits of constraint flags and fields, from
        # gci_intra_only_constraint_flag to
        # gci_no_virtual_boundaries_constraint_flag
        r.skip(71)
        gci_num_additional_bits = r.u(8)
        r.skip(gci_num_additional_bits)
    while not r.byte_aligned():
        if r.u(1) != 0:
            raise ValueError('gci_alignment_zero_bit is not 0')
    ptl['gci_present_flag'] = gci_present_flag
    ptl['constraint_info'] = rbsp[ci_start // 8:r.pos // 8]
    ptl['ptl_sublayer_level_present_flag'] = []
    for i in range(max_sublayers_minus1 - 1, -1, -1):
        ptl['ptl_sublayer_level_present_flag'].append(r.u(1))
    while not r.byte_aligned():
        if r.u(1) != 0:
            raise ValueError('ptl_reserved_zero_bit is not 0')
    ptl['sublayer_level_idc'] = []
    for flag in ptl['ptl_sublayer_level_present_flag']:
        if flag:
            ptl['sublayer_level_idc'].append(r.u(8))
    num_sub_profiles = r.u(8)
    ptl['general_sub_profile_idc'] = [r.u(32)
                                      for _ in range(num_sub_profiles)]
    sps['ptl'] = ptl
    # the rest of the SPS, up to sps_bitdepth_minus8
    r.u(1)  # sps_gdr_enabled_flag
    if r.u(1):  # sps_ref_pic_resampling_enabled_flag
        r.u(1)  # sps_res_change_in_clvs_allowed_flag
    width = r.ue()
    height = r.ue()
    sps['sps_pic_width_max_in_luma_samples'] = width
    sps['sps_pic_height_max_in_luma_samples'] = height
    if r.u(1):  # sps_conformance_window_flag
        for _ in range(4):
            r.ue()
    ctb_size = 1 << ctb_log2_size
    tmp_width_val = (width + ctb_size - 1) // ctb_size
    tmp_height_val = (height + ctb_size - 1) // ctb_size
    if r.u(1):  # sps_subpic_info_present_flag
        num_subpics_minus1 = r.ue()
        independent_subpics_flag = 1
        same_size_flag = 0
        if num_subpics_minus1 > 0:
            independent_subpics_flag = r.u(1)
            same_size_flag = r.u(1)
        i = 0
        while num_subpics_minus1 > 0 and i <= num_subpics_minus1:
            if not same_size_flag or i == 0:
                if i > 0 and width > ctb_size:
                    r.u(ceil_log2(tmp_width_val))
                if i > 0 and height > ctb_size:
                    r.u(ceil_log2(tmp_height_val))
                if i < num_subpics_minus1 and width > ctb_size:
                    r.u(ceil_log2(tmp_width_val))
                if i < num_subpics_minus1 and height > ctb_size:
                    r.u(ceil_log2(tmp_height_val))
            if not independent_subpics_flag:
                r.u(1)  # sps_subpic_treated_as_pic_flag
                r.u(1)  # sps_loop_filter_across_subpic_enabled_flag
            i += 1
        subpic_id_len_minus1 = r.ue()
        if r.u(1):  # sps_subpic_id_mapping_explicitly_signalled_flag
            if r.u(1):  # sps_subpic_id_mapping_present_flag
                for _ in range(num_subpics_minus1 + 1):
                    r.u(subpic_id_len_minus1 + 1)
    sps['sps_bitdepth_minus8'] = r.ue()
    return sps


def write_vvcc(vps, sps_nal, pps, clamp_bit_depth=False):
    """Return the vvcC payload. bit_depth_minus8 is u(3), so a 16-bit
    stream (sps_bitdepth_minus8 8) cannot be described: raise ValueError,
    or, with clamp_bit_depth, write 7 instead (not a valid record, but the
    rest of it, the PTL included, is)."""
    sps = parse_sps(unescape(sps_nal))
    bit_depth_minus8 = sps['sps_bitdepth_minus8']
    if bit_depth_minus8 > 7:
        if not clamp_bit_depth:
            raise ValueError('sps_bitdepth_minus8 %i does not fit in '
                             'bit_depth_minus8 (u(3))' % bit_depth_minus8)
        bit_depth_minus8 = 7
    ptl = sps['ptl']
    num_sublayers = sps['sps_max_sublayers_minus1'] + 1
    w = BitWriter()
    # FullBox: version and flags
    w.u(8, 0)
    w.u(24, 0)
    # VvcDecoderConfigurationRecord
    w.u(5, 0b11111)  # reserved
    w.u(2, 3)  # LengthSizeMinusOne
    w.u(1, 1)  # ptl_present_flag
    w.u(9, 0)  # ols_idx
    w.u(3, num_sublayers)
    w.u(2, 0)  # constant_frame_rate
    w.u(2, sps['sps_chroma_format_idc'])
    w.u(3, bit_depth_minus8)
    w.u(5, 0b11111)  # reserved
    # VvcPTLRecord(num_sublayers) native_ptl
    w.u(2, 0)  # reserved
    w.u(6, len(ptl['constraint_info']))  # num_bytes_constraint_info
    w.u(7, ptl['general_profile_idc'])
    w.u(1, ptl['general_tier_flag'])
    w.u(8, ptl['general_level_idc'])
    # ptl_frame_only_constraint_flag, ptl_multi_layer_enabled_flag, and
    # general_constraint_info
    w.bytes(ptl['constraint_info'])
    # ptl_sublayer_level_present_flag[ i ], from num_sublayers - 2 down to
    # 0 (the SPS order too)
    for flag in ptl['ptl_sublayer_level_present_flag']:
        w.u(1, flag)
    if num_sublayers > 1:
        for _ in range(num_sublayers, 9):
            w.u(1, 0)  # ptl_reserved_zero_bit
    for level in ptl['sublayer_level_idc']:
        w.u(8, level)
    w.u(8, len(ptl['general_sub_profile_idc']))
    for idc in ptl['general_sub_profile_idc']:
        w.u(32, idc)
    w.u(16, sps['sps_pic_width_max_in_luma_samples'])
    w.u(16, sps['sps_pic_height_max_in_luma_samples'])
    w.u(16, 0)  # avg_frame_rate
    arrays = [(t, nal) for t, nal in ((VPS_NUT, vps), (SPS_NUT, sps_nal),
                                      (PPS_NUT, pps)) if nal is not None]
    w.u(8, len(arrays))  # num_of_arrays
    for nal_unit_type, nal in arrays:
        w.u(1, 1)  # array_completeness
        w.u(2, 0)  # reserved
        w.u(5, nal_unit_type)
        w.u(16, 1)  # num_nalus
        w.u(16, len(nal))  # nal_unit_length
        w.bytes(nal)
    return w.getvalue()


def first_parameter_sets(data):
    found = {}
    for nal in find_nal_units(data):
        if len(nal) < 2:
            continue
        nal_unit_type = nal[1] >> 3
        if nal_unit_type in (VPS_NUT, SPS_NUT, PPS_NUT):
            found.setdefault(nal_unit_type, nal)
    if SPS_NUT not in found or PPS_NUT not in found:
        raise ValueError('no SPS or no PPS in the stream')
    return found.get(VPS_NUT), found[SPS_NUT], found[PPS_NUT]


def main(argv):
    if len(argv) != 3:
        print(__doc__.strip().split('Usage:')[1], file=sys.stderr)
        return 1
    with open(argv[1], 'rb') as f:
        data = f.read()
    vvcc = write_vvcc(*first_parameter_sets(data))
    with open(argv[2], 'wb') as f:
        f.write(vvcc)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
