# h266nal: A Library and Tool to parse VVC (H266) NAL units

By Chema Gonzalez, 2026-12-11


# Summary

h266nal parses the headers of an H266 (VVC) bitstream: the NAL unit
header, the parameter sets (OPI, DCI, VPS, SPS, PPS, and APS), the picture
header, the slice header, AUD, EOS, EOB, and SEI messages, following Rec.
ITU-T H.266 (V4) (01/2026). It does not parse the slice data. It is a sister
project of h265nal, and its code follows h265nal's as closely as the
standards allow.


# 1. Rationale

Similar projects include [h264nal](https://github.com/chemag/h264nal),
[h265nal](https://github.com/chemag/h265nal),
[vp9hdr](https://github.com/chemag/vp9hdr),
[av1obu](https://github.com/chemag/av1obu), and
[av2obu](https://github.com/chemag/av2obu).


# 2. Install Instructions

Get the git repo, and then build using cmake.

```
$ cd h266nal
$ git submodule update --init
$ mkdir build
$ cd build
$ cmake ..
$ make
```

Some cmake options:
* "`cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo`":
* "`cmake -DBUILD_H266_TESTS=OFF`": do not build the tests
* "`cmake -DBUILD_CLANG_FUZZER=ON`": build the fuzzers (clang only)
* "`cmake -DH266NAL_SMALL_FOOTPRINT=ON`": build a smaller library, without
  the dump (`fdump()`) functions, the error messages, or the RTP parsers


Feel free to test all the unittests:

```
$ make test
Running tests...
Test project ...h266nal/build
      Start  1: h266_common_unittest
 1/36 Test  #1: h266_common_unittest ...........................   Passed    0.00 sec
...
      Start 36: h266_rtp_parser_unittest
36/36 Test #36: h266_rtp_parser_unittest .......................   Passed    0.00 sec

100% tests passed, 0 tests failed out of 36
```

Or to test any of the unittests:

```
$ ./test/h266_sps_parser_unittest
...
[----------] 2 tests from H266SpsParserTest
[ RUN      ] H266SpsParserTest.TestSampleSpsMonochrome
[       OK ] H266SpsParserTest.TestSampleSpsMonochrome (0 ms)
[ RUN      ] H266SpsParserTest.TestSampleSpsIntra
[       OK ] H266SpsParserTest.TestSampleSpsIntra (0 ms)
[----------] 2 tests from H266SpsParserTest (0 ms total)
...
[  PASSED  ] 2 tests.
```

Check one of the included media files:

```
$ ./tools/h266nal -i ../media/vvc.400.8bit.uvg266.266
nal_unit { nal_unit_header { forbidden_zero_bit: 0 nuh_reserved_zero_bit: 0 nuh_layer_id: 0 nal_unit_type: 15 nuh_temporal_id_plus1: 1 } nal_unit_payload { sps { sps_seq_parameter_set_id: 0 sps_video_parameter_set_id: 0 sps_max_sublayers_minus1: 1 sps_chroma_format_idc: 0 sps_log2_ctu_size_minus5: 1 ... } } }
...
nal_unit { nal_unit_header { forbidden_zero_bit: 0 nuh_reserved_zero_bit: 0 nuh_layer_id: 0 nal_unit_type: 0 nuh_temporal_id_plus1: 1 } nal_unit_payload { slice_layer { slice_header { sh_picture_header_in_slice_header_flag: 1 picture_header { ph_gdr_or_irap_pic_flag: 0 ph_non_ref_pic_flag: 0 ph_inter_slice_allowed_flag: 1 ph_intra_slice_allowed_flag: 1 ph_pic_parameter_set_id: 0 ph_pic_order_cnt_lsb: 8 ... } sh_slice_type: 1 ... } } } }
```


# 3. CLI Binary Operation

Parse all the NAL units of an Annex B (`.266` extension) file.

```
$ ./tools/h266nal -i file.266 --no-as-one-line --add-length --add-offset
nal_unit {
  offset: 0x00000004
  length: 30
  nal_unit_header {
    forbidden_zero_bit: 0
    nuh_reserved_zero_bit: 0
    nuh_layer_id: 0
    nal_unit_type: 15
    nuh_temporal_id_plus1: 1
  }
  nal_unit_payload {
    sps {
      sps_seq_parameter_set_id: 0
      sps_video_parameter_set_id: 0
      sps_max_sublayers_minus1: 1
      ...
```

The tool has the same options as h265nal's (`-h` lists them): `--add-offset`,
`--add-length`, `--add-parsed-length`, `--add-checksum`, `--add-resolution`,
and `--add-contents` add data to each NAL unit, `--nalu-length-bytes`
selects the NAL unit length mode (e.g. 4 for the NAL units of an MP4
sample), and `--dump-length` dumps, for each picture, its size and its
first slice values (`first_slice_in_pic_flag`, `sh_slice_address`, and
`ph_pic_order_cnt_lsb`) as CSV.

`--vvcc-file` parses a vvcC box payload (the bytes after the 8-byte box
header: the FullBox version and flags, then the
VvcDecoderConfigurationRecord of ISO/IEC 14496-15, Section 11.2.4.2), as
h265nal's `--hvcc-file` does for hvcC. Its parameter set NAL units go into
the bitstream parser state, so that the NAL units of MP4 samples (which may
not repeat them) can be parsed next. `media/extract_box.py` extracts a box
payload from a (small) MP4 file.

```
$ ./tools/h266nal --vvcc-file file.vvcc -i samples.bin --nalu-length-bytes 4
```


# 4. Programmatic Integration Operation

There are 3 ways to integrate the parser in your C++ parser.


## 4.1. Annex B H266, Full-File Parsing

If you just have a binary blob with the full contents of a file in Annex B
format, use the `H266BitstreamParser::ParseBitstream()` method. This case
is useful, for example, when you have an Annex B format file (a file with
`.266` or `.h266` extension). You read the whole file in memory, and then
convert the read blob into a set of parsed NAL units.

```
// read your .266 file into the vector `buffer`
std::vector<uint8_t> buffer(size);

// create bitstream parser from the file
h266nal::ParsingOptions parsing_options;
std::unique_ptr<h266nal::H266BitstreamParser::BitstreamState> bitstream =
      h266nal::H266BitstreamParser::ParseBitstream(
          buffer.data(), buffer.size(), parsing_options);
```

The `H266BitstreamParser::ParseBitstream()` function receives a generic
binary string (`data` and `length`) that you read from the file, plus
some options (whether to add offsets, lengths, and parsed lengths to each
NAL unit).

It then:

* (1) splits the input string into a vector of NAL units, and
* (2) parses the NAL units, and adds them to the vector.

`H266BitstreamParser::ParseBitstreamNALULength()` does the same for a
stream with explicit NAL unit lengths instead of start codes.


## 4.2. NAL-Unit Parsing

If you have a series of binary blobs with NAL units, use the
`H266NalUnitParser::ParseNalUnit()` method. This case is useful for example
if you have a producer of NAL units (e.g. an encoder), and you want to
parse them as soon as they are produced.

```
// bitstream parser state (to keep the VPS/SPS/PPS/APS NAL units, and the
// current picture header)
h266nal::H266BitstreamParserState bitstream_parser_state;

// parse the NAL units one by one
h266nal::ParsingOptions parsing_options;
auto nal_unit = h266nal::H266NalUnitParser::ParseNalUnit(
    data, length, &bitstream_parser_state, parsing_options);
```

The `H266NalUnitParser::ParseNalUnit()` function receives a generic
binary string (`data` and `length`) that contains a NAL unit, plus
a `H266BitstreamParserState` object that keeps all the VPS/SPS/PPS/APS it
ever sees. It then parses the NAL unit, and returns it (including the
parsing offsets).

It will also update the input `H266BitstreamParserState` object if it sees
a parameter set or a picture header. This is important, as the picture
headers and the slice headers cannot be parsed without the SPS and PPS they
refer to, and the slice headers that follow a PH NAL unit need that picture
header. The APSs are kept in one map per APS type (`GetAps(type, id)`), as
the ALF, LMCS, and scaling list APSs have separate id spaces.


## 4.3. RTP Packet Parsing

If you want to just pass consecutive RTP packets (RFC 9328 format), and get
information on their contents, use the `H266RtpParser::ParseRtp()` method.

```
// keep a bitstream parser state (to keep the VPS/SPS/PPS NAL units)
H266BitstreamParserState bitstream_parser_state;

// parse packet(s)
std::unique_ptr<H266RtpParser::RtpState> rtp = H266RtpParser::ParseRtp(
    buffer, arraysize(buffer), &bitstream_parser_state);

// check the main packet contents
switch (rtp->nal_unit_header->nal_unit_type) {
  case AP:
    // an AP (Aggregation Packet) packet contains 2+ NAL units
    // number_of_packets := rtp->rtp_ap->nal_unit_payloads.size()
    // packet_i := rtp->rtp_ap->nal_unit_payloads[i]
    break;
  case FU:
    // an FU (Fragmentation Unit) packet contains a piece of a NAL unit
    // has_start_of_packet := rtp->rtp_fu->s_bit
    // internal_type := rtp->rtp_fu->fu_type
    // packet := rtp->rtp_fu->nal_unit_payload
    break;
  default:
    // a packet containing a single NAL unit
    // header := rtp->rtp_single->nal_unit_header
    // payload := rtp->rtp_single->nal_unit_payload
    break;
}
```

The parsers support the single NAL unit packets (RFC 9328 Section 4.3.1),
the aggregation packets (4.3.2), and the fragmentation units (4.3.3),
without DONL/DOND (only present when `sprop-max-don-diff` is greater than
0).


# 5. Requirements

Requires gtest-devel, gmock-devel.

Requires llvm-toolset (or llvm-toolset-compiler-rt) for libfuzzer support.


# 6. Code Organization

Each syntax structure has its own parser class, in
`include/h266_<structure>_parser.h` and `src/h266_<structure>_parser.cc`,
as in h265nal: a `State` struct (with deleted copy and move), a static
`Parse...()` function that returns the state (or `nullptr` on error), and an
`fdump()` function (under `FDUMP_DEFINE`). The code cites the section of
the standard each structure comes from (e.g. "7.3.2.4 sps"), and the
fields keep the names of the standard.

| Structure                                | Section           | Parser                                      |
|------------------------------------------|-------------------|---------------------------------------------|
| `nal_unit_header()`                      | 7.3.1.2           | `H266NalUnitHeaderParser`                   |
| `nal_unit()`                             | 7.3.1.1           | `H266NalUnitParser`                         |
| `VvcDecoderConfigurationRecord` (vvcC)   | 14496-15 11.2.4.2 | `H266ConfigurationBoxParser`                |
| `operating_point_information_rbsp()`     | 7.3.2.2           | `H266OpiParser`                             |
| `decoding_capability_information_rbsp()` | 7.3.2.1           | `H266DciParser`                             |
| `video_parameter_set_rbsp()`             | 7.3.2.3           | `H266VpsParser`                             |
| `seq_parameter_set_rbsp()`               | 7.3.2.4           | `H266SpsParser`                             |
| `sps_range_extension()`                  | 7.3.2.23          | `H266SpsRangeExtensionParser`               |
| `pic_parameter_set_rbsp()`               | 7.3.2.5           | `H266PpsParser`                             |
| `adaptation_parameter_set_rbsp()`        | 7.3.2.6           | `H266ApsParser`                             |
| `alf_data()`                             | 7.3.2.18          | `H266AlfDataParser`                         |
| `lmcs_data()`                            | 7.3.2.19          | `H266LmcsDataParser`                        |
| `scaling_list_data()`                    | 7.3.2.20          | `H266ScalingListDataParser`                 |
| `vui_payload()`                          | 7.3.2.21          | `H266VuiPayloadParser`                      |
| `vui_parameters()`                       | H.274 7.2         | `H266VuiParametersParser`                   |
| `picture_header_structure()`             | 7.3.2.8           | `H266PictureHeaderParser`                   |
| `access_unit_delimiter_rbsp()`           | 7.3.2.9           | `H266AudParser`                             |
| `sei_rbsp()`, `sei_message()`            | 7.3.2.13, 7.3.6   | `H266SeiRbspParser`, `H266SeiMessageParser` |
| `slice_layer_rbsp()`                     | 7.3.2.14          | `H266SliceLayerParser`                      |
| `profile_tier_level()`                   | 7.3.3.1           | `H266ProfileTierLevelParser`                |
| `general_constraints_info()`             | 7.3.3.2           | `H266GeneralConstraintsInfoParser`          |
| `dpb_parameters()`                       | 7.3.4             | `H266DpbParametersParser`                   |
| `general_timing_hrd_parameters()`        | 7.3.5.1           | `H266GeneralTimingHrdParametersParser`      |
| `ols_timing_hrd_parameters()`            | 7.3.5.2           | `H266OlsTimingHrdParametersParser`          |
| `sublayer_hrd_parameters()`              | 7.3.5.3           | `H266SublayerHrdParametersParser`           |
| `slice_header()`                         | 7.3.7             | `H266SliceHeaderParser`                     |
| `pred_weight_table()`                    | 7.3.8             | `H266PredWeightTableParser`                 |
| `ref_pic_lists()`                        | 7.3.9             | `H266RefPicListsParser`                     |
| `ref_pic_list_struct()`                  | 7.3.10            | `H266RefPicListStructParser`                |

The SEI payloads parsed are the ones h265nal parses, from Rec. ITU-T H.274:
user data registered by ITU-T T.35 (8.3.1) and unregistered (8.4.1),
decoded picture hash (8.8.1), mastering display colour volume (8.9.1),
content light level information (8.10.1), alternative transfer
characteristics (8.12.1), ambient viewing environment (8.13.1), content
colour volume (8.14.1), and alpha channel information (8.23.1). The other
payloads are kept as raw bytes.

Where H.266 differs from H.265, so does the code:

* The PPS is parsed without the SPS. The tile layout comes from the PPS
  alone, and the slice layout (which also needs the subpicture layout of
  the SPS) is computed by `PpsState::getSliceLayout()` when a slice header
  needs it.
* The bitstream parser state also keeps the current picture header, and
  one APS map per APS type.
* The slice layer and the slice header have their own parsers.
* The vvcC record parser (`H266ConfigurationBoxParser`) parses the box
  payload, including the FullBox version and flags that hvcC does not have.

The `rtc_common.h|cc` code contains an RBSP parser copied from an old
version of webrtc.


# 7. Testing

* Unit tests: one gtest per parser, with byte buffers from the streams in
  `media/` (the NAL unit payload, or the re-packed RBSP bits of a
  sub-structure), and spec-built buffers for what no available encoder
  writes (GCI present, OPI, VPS, scaling lists, weighted prediction, the
  SPS range extension).
* Test media: [media/README.md](media/README.md) describes the 27 tiny
  streams (vvenc and uvg266 encodes, at most 15 KB each), the 2 vvcC box
  payloads ffmpeg writes for 2 of them, and how `media/Makefile`
  regenerates them.
* Trace checker: `media/check_trace.py` compares every coded syntax element
  that `ffmpeg -c:v copy -bsf:v trace_headers` prints with the h266nal dump,
  in both directions. `make check` in `media/` runs it on every stream.
* Fuzzing: `fuzz/converter.py` generates one libFuzzer target per unit
  test, and its seed corpus, from the `fuzzer::conv` markers in the unit
  tests (see the [fuzz](fuzz/README.md) directory). `make` in `fuzz/`
  regenerates them, `make replay` runs each seed corpus once, and `make
  fuzz` runs a campaign.
* `make check-debug` builds Debug with gcc and clang (all warnings, as
  errors) and runs the unit tests.


# 8. Conformance

h266nal has been cross-checked with the trace checker against the H.266
conformance bitstreams (Rec. ITU-T H.266.1), which are not part of this
repository.

| Set                         | Bitstreams | Values checked | Distinct fields | Status |
|-----------------------------|------------|----------------|-----------------|--------|
| 2023/09 FDIS                | 411        | 6174407        | 562             | ok     |
| VVC 3rd edition DIS (some)  | 22         | 121836         | 486             | ok     |
| media/ (own encodes)        | 27         | 26553          | 292             | ok     |

The per-bitstream results are in `conformance/conformance.fdis.txt` and
`conformance/conformance.dis.txt`. To regenerate them:

```
$ cd conformance
$ make                                  # the default dataset
$ make DATASET=/path/to/bitstreams      # a copy elsewhere
$ make JOBS=8 MAX_SIZE=2M               # more jobs, smaller bitstreams
```

`DATASET` defaults to
`$(HOME)/work/video/dataset/h266_conformance/202309/fdis`. The bitstreams
are available at the JVET site
(`https://www.itu.int/wftp3/av-arch/jvet-site/bitstream_exchange/`), and
through the ITU-T Test Signals Database.

What the trace checker cannot compare:

* ffmpeg does not trace EOS, EOB, FD, or reserved NAL units. h266nal parses
  EOS and EOB (they have no payload).
* ffmpeg leaves some SEI payloads raw (e.g. buffering period, picture
  timing, decoding unit information, scalable nesting), as h266nal does. It
  parses some that h266nal keeps raw (film grain characteristics, frame
  packing, display orientation, frame-field information): the checker
  counts those values instead.
* The derived values (e.g. the slice layout, NumEntryPoints, the OLS
  values of the VPS) are not traced. They are checked indirectly (every
  field that depends on them is compared), and by the unit tests.


# 9. Limitations

* The slice data is not parsed.
* SEI payloads other than the ones listed above are kept raw.
* RTP: no DONL/DOND (`sprop-max-don-diff` greater than 0).


# 10. License

h266nal is BSD licensed, as found in the [LICENSE](LICENSE) file.


# Appendix 1: cmake Preparation Notes

If you want to build with clang, then you need to specify the c/cpp
compilers:

```
$ CC=clang CXX=clang++ cmake ..
```

If you want to build in debug mode, set the build type. Debug builds use
the warning flags in CMakeLists.txt and treat warnings as errors (`make
check-debug` runs Debug builds with gcc and clang, and the tests):

```
$ cmake -DCMAKE_BUILD_TYPE=DEBUG -DCMAKE_VERBOSE_MAKEFILE=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ..
```


# Appendix 2: MacOS Preparation Notes

1. Install gtests:

```
$ brew install googletest
```

2. Install llvm:

```
$ brew install llvm
$ brew install clang-format
```
