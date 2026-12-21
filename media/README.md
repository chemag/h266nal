---
type: readme
title: "h266nal test media"
description: "Small H.266/VVC Annex B streams used by the h266nal unit tests
  and fuzzing corpus, and how to regenerate them."
tags: [h266, vvc, test-media]
author: "Chema Gonzalez"
generated_by: "Metamate"
date: "2026-12-11"
---


# Summary

Tiny H.266/VVC Annex B streams (2 to 16 frames of 176x144 `testsrc`, at most
15 KB each, about 60 KB in total) used to get the byte buffers in the unit
tests. Run `make` to regenerate them (needs ffmpeg, vvenc 1.15 and 1.6, and
uvg266 0.2.3; see the variables at the top of the Makefile), and
`make verify` to decode every stream with vvdec and ffmpeg. FEATURES.txt
lists, for each stream, the trace evidence (element = value) of the syntax
it reaches, and the features no available encoder can produce.


# 1. Streams

| File                      | Encoder     | Contents                                                                  |
|---------------------------|-------------|---------------------------------------------------------------------------|
| `vvc.420.8bit.vvenc.266`  | vvenc       | 8-bit 4:2:0, random access, IDR_W_RADL/RADL/STSA, 6 temporal sublayers    |
| `vvc.420.10bit.vvenc.266` | vvenc       | 10-bit 4:2:0 (10-bit input), random access, ALF APS                       |
| `vvc.400.8bit.vvenc.266`  | vvenc       | 8-bit 4:0:0 (monochrome)                                                  |
| `vvc.420.8bit.uvg266.266` | uvg266      | low-delay B, user data unregistered SEI, picture checksum SEI, WPP        |
| `vvc.400.8bit.uvg266.266` | uvg266      | 8-bit 4:0:0 (monochrome)                                                  |
| `vvc.intra.vvenc.266`     | vvenc       | all intra (IDR_N_LP, then CRA pictures)                                   |
| `vvc.lowdelay.vvenc.266`  | vvenc       | low delay, no reordering, IDR_N_LP + TRAIL                                |
| `vvc.ra.uvg266.266`       | uvg266      | open GOP random access: CRA with RASL pictures, I/P/B slices              |
| `vvc.tiles.vvenc.266`     | vvenc       | 15 tiles (non-uniform explicit sizes), one rectangular slice              |
| `vvc.tiles.uvg266.266`    | uvg266      | 3x2 uniform tiles, single slice per subpicture (192x128)                  |
| `vvc.wpp.vvenc.266`       | vvenc       | entropy coding sync (WPP), one entry point per CTU row                    |
| `vvc.alf.ccalf.vvenc.266` | vvenc       | ALF APS with CC-ALF Cr filters (mandelbrot source)                        |
| `vvc.lmcs.vvenc.266`      | vvenc 1.6   | LMCS APS, chroma residual scaling                                         |
| `vvc.lmcs.uvg266.266`     | uvg266      | LMCS APS                                                                  |
| `vvc.hdr10.vvenc.266`     | vvenc       | 10-bit BT.2020 PQ VUI, mastering display and content light level SEIs     |
| `vvc.hlg.vvenc.266`       | vvenc       | 10-bit BT.2020 HLG VUI, alternative transfer characteristics SEI          |
| `vvc.bt709.vvenc.266`     | vvenc       | BT.709 VUI, MD5 decoded picture hash SEI                                  |
| `vvc.aud.vvenc.266`       | vvenc       | access unit delimiters, CRC decoded picture hash SEI                      |
| `vvc.hrd.vvenc.266`       | vvenc       | HRD parameters in the SPS, buffering period and picture timing SEIs       |
| `vvc.rpr.vvenc.266`       | vvenc       | RPR enabled, resolution change 176x144 to 88x72 under one max size        |
| `vvc.idr.dci.vvenc.266`   | vvenc       | DCI NAL unit, IDR_N_LP with ref pic lists in the slice header             |
| `vvc.fgc.vvenc.266`       | vvenc       | film grain characteristics SEI                                            |
| `vvc.tools.vvenc.266`     | vvenc       | no dependent quantization, sign data hiding, MTS, SBT, ISP, LFNST, JCCR   |
| `vvc.scc.vvenc.266`       | vvenc       | IBC, transform skip, BDPCM (SPS flags)                                    |
| `vvc.qp.vvenc.266`        | vvenc       | chroma QP mapping tables, chroma QP offset lists, slice and CU QP offsets |
| `vvc.deblock.vvenc.266`   | vvenc       | deblocking control in the PPS, chroma tool offsets                        |
| `vvc.eos.vvenc.266`       | vvenc, hand | two coded video sequences with EOS and EOB NAL units                      |
| `vvc.gci.vvenc.266`       | vvenc, GCI  | `general_constraints_info()` in the SPS PTL (`gci_present_flag` 1)        |

Each `.266.bsf` file is the `ffmpeg -bsf:v trace_headers` dump of the
matching stream, used as the reference when writing the unit tests, and by
the field-by-field trace checker (`check_trace.py`, see below). The
trace does not cover everything: ffmpeg does not trace EOS, EOB, or FD NAL
units, nor the payload of buffering period and picture timing SEIs (see the
end of FEATURES.txt).

The vvcC box payloads (the bytes after the 8-byte box header: the FullBox
version and flags, then the VvcDecoderConfigurationRecord) are what ffmpeg
writes when muxing a stream into MP4 (`ffmpeg -c:v copy -f mp4`), extracted
with `extract_box.py`, except `vvc.gci.vvenc.vvcc`, which `make_vvcc.py`
writes (see below). They feed the vvcC parser unit test and fuzzer.

| File                      | From                     | Contents                                                |
|---------------------------|--------------------------|---------------------------------------------------------|
| `vvc.420.8bit.vvenc.vvcc` | `vvc.420.8bit.vvenc.266` | 6 sublayers, frame-only constraint, SPS and PPS arrays  |
| `vvc.ra.uvg266.vvcc`      | `vvc.ra.uvg266.266`      | 2 sublayers, 1 sub-profile, SPS and PPS arrays          |
| `vvc.gci.vvenc.vvcc`      | `vvc.gci.vvenc.266`      | `make_vvcc.py`: 11-byte constraint info (GCI present)   |


# 2. Recipe notes

Encoders. The default vvenc is the 1.15.0-dev build in
`~/proj/vvenc/bin/release-static`. It is more capable than the installed 1.6
(film grain analysis, `--MaxPicSize`, `--Sdr`), but its command line has no
LMCS options, so `vvc.lmcs.vvenc.266` uses vvenc 1.6
(`~/proj/vvenc/install`). Every vvenc run uses one thread (`-t 1`): the
output is then deterministic (checked by building twice), and vvenc 1.15
does not turn WPP on by itself, which it does depending on the thread count.

`vvc.alf.ccalf.vvenc.266`: vvenc signals CC-ALF only when it pays off, which
on `testsrc` it never does. The mandelbrot source, all intra, at QP 22 gets
three CC-ALF Cr filters in the APS of the third picture. This is fragile:
other QPs, frame counts, or thread counts lose it. No setting got a CC-ALF Cb
filter. At 14.5 KB this is the largest stream.

`vvc.tiles.vvenc.266`: with `--TileColumnWidthArray 2,1` and
`--TileRowHeightArray 2` (CTU units, the last value repeats) on a 6x5 CTU
picture (CTU 32), the PPS signals 2 explicit column widths and 1 explicit
row height, for 5x3 tiles. vvenc always codes the picture as one
rectangular slice. `--Level 6.2` is needed: vvenc derives a low level for
this picture size, whose tile limits reject the configuration.

`vvc.tiles.uvg266.266`: uvg266 0.2.3 asserts when tiles meet partial CTUs,
so this stream is 192x128 (3x2 CTUs of 64x64). Its `--slices` option
produces streams that neither vvdec nor ffmpeg decode, so there is no
multi-slice stream.

`vvc.rpr.vvenc.266`: two vvenc `--segment` encodes (first at 176x144, last
at 88x72 from a scaled source), both with `--RPR 2 -dr cra_cre
--MaxPicSize 176x144`, concatenated. The second segment starts with an IDR,
so it starts a new CVS: there is no inter prediction across the resolution
change. Both SPSs signal a 176x144 maximum size, with
`sps_ref_pic_resampling_enabled_flag` and
`sps_res_change_in_clvs_allowed_flag` set.

`vvc.eos.vvenc.266`: two 3-frame vvenc encodes (frames 0-2 and 3-5),
with an end of sequence NAL unit (`00 00 00 01 00 a9`) between them, and an
end of bitstream NAL unit (`00 00 00 01 00 b1`) at the end, written with
`printf`. vvdec and ffmpeg decode the 6 frames; ffmpeg's trace does not show
the EOS and EOB units.

`vvc.gci.vvenc.266`: no available encoder writes `gci_present_flag` 1
(vvenc computes the constraint flags from its configuration, but leaves
`gci_present_flag` 0; uvg266 hardcodes 0). This stream comes from vvenc
1.15 patched to set it (`vvenc_gci.patch`): `make vvenc-gci` copies
`VVENC_SRC` (`~/proj/vvenc`) to `VVENC_GCI_DIR` (`/tmp/vvenc-gci`), applies
the patch, and builds `vvencFFapp` there. The patch also fixes the two
fields vvenc would write out of range:
`gci_sixteen_minus_max_bitdepth_constraint_idc` (16 minus the bit depth, not
minus the bit depth minus 8) and
`gci_three_minus_max_log2_ctu_size_constraint_idc` (vvenc left the CTU size
constraint at 0). The 20 `gci_no_*_constraint_flag` set to 1 all match a
tool the SPS has off, and vvdec and ffmpeg decode the stream.

`vvc.hrd.vvenc.266`: vvenc only writes the HRD SEIs with rate control on
(`--TargetBitrate`). `--SEIDecodingUnitInfo` writes nothing:
`general_du_hrd_params_present_flag` stays 0.

`vvc.idr.dci.vvenc.266`: `-dr idr_no_radl` makes the IDR an IDR_N_LP, and
`--IDRRefParamList 1` sets `sps_idr_rpl_present_flag`, so the IDR slice
header carries ref pic lists.

`vvc.lmcs.uvg266.266` uses the uvg266 `--lmcs` option, which is accepted but
not listed in `--help`.


# 3. Helpers

`nal_utils.py` lists the NAL units of a stream, and prints the bytes of a NAL
unit as a C array (8 bytes per line, as in the unit tests). It also prints
the RBSP bits of a syntax structure that does not start at a byte boundary
(using the bit offsets of the ffmpeg trace), re-packed from bit 0, which is
how the unit tests of the sub-structures (e.g. `profile_tier_level()` or
`alf_data()`) get their buffers:

* `./nal_utils.py list vvc.intra.vvenc.266`
* `./nal_utils.py carray vvc.intra.vvenc.266 0 --no-header`
* `./nal_utils.py bits vvc.intra.vvenc.266 0 32 72`

`make_vvcc.py` writes a vvcC box payload from the first VPS (if any), SPS,
and PPS of a stream, from ISO/IEC 14496-15:2022 Section 11.2.4 (not from
ffmpeg's writer, which is not a reference for the general_constraint_info
field): the VvcPTLRecord is copied bit for bit from the SPS
`profile_tier_level()`, so `ptl_frame_only_constraint_flag`,
`ptl_multilayer_enabled_flag`, and the whole `general_constraints_info()`
(its alignment bits included) are the `num_bytes_constraint_info` bytes:
1 with `gci_present_flag` 0, 11 for a GCI with up to 6 additional bits. The
record cannot describe a 16-bit stream (`bit_depth_minus8` is u(3)).

`check_vvcc.py` builds that vvcC for each stream, and checks that h266nal
parses all of it (and fails without its last byte), and parses the same
`general_constraints_info()` out of its `general_constraint_info` field as
out of the SPS `profile_tier_level()` of the stream. `make check-vvcc` runs
it on every stream, and `make check-vvcc` in `../conformance` on the
conformance bitstreams (`vvcc.<name>.txt`: all 433 pass, 135 of them with
`gci_present_flag` 1).

`check_trace.py` compares, NAL unit by NAL unit, every coded syntax element
in the ffmpeg trace of a stream with the value that h266nal dumps, in both
directions (missing, different, and extra fields).


# 4. Regenerating and checking

* `make -j4` builds every stream and its trace (a full build takes about 2
  seconds on the desktop).
* `make verify` decodes every stream with vvdec (`VVDEC`) and ffmpeg, and
  checks the 30 KB size limit.
* `make check` runs `./check_trace.py --h266nal $(H266NAL)` on every stream
  (`H266NAL` defaults to `../build/tools/h266nal`).
* `make check-vvcc` runs `./check_vvcc.py --h266nal $(H266NAL)` on every
  stream.
* `make clean` removes the streams and traces. Scratch YUV files are deleted
  by each recipe.
