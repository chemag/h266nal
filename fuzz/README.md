---
type: readme
title: "h266nal fuzzing"
description: "How the h266nal fuzzers and their seed corpus are generated
  from the unit tests, and how to run them."
tags: [h266, vvc, fuzzing, libfuzzer]
author: "Chema Gonzalez"
generated_by: "Metamate"
date: "2026-12-11"
---


# Auto-Generating Fuzzers and Corpus from Unittests

We decided to use the unittests (which show how to test each of the
parsers, and even provides some interesting input cases) to auto-generate
both the fuzzers (the cpp files that contain the fuzzing glue) and to
jump-start the corpus.

We provide a script (`converter.py`) that parses unittests in order to
auto-generate both the fuzzers (in the libfuzzer's case this means the
`LLVMFuzzerTestOneInput()` function), and the corpus used as fuzzing
seed. The idea is to allow the user to signal the parts of the unittest
that are useful for fuzzing, including code that needs to be fuzzed
(in order to generate fuzzers), and the unittest buffers (which can be
used for the corpus).

* In order to signal the code that needs to be fuzzed, the unittest writer
can use the following syntax:

```
$ cat test/h266_aud_parser_unittest.cc
...
  // fuzzer::conv: begin
  auto aud = H265AudParser::ParseAud(buffer, arraysize(buffer));
  // fuzzer::conv: end
...
```

This tells the autogen script to put all the code between the
"fuzzer::conv: begin" and "fuzzer::conv: end" tags into a fuzzer
function (libfuzzer's `LLVMFuzzerTestOneInput()` function). The
script does a couple of other fixes, including copying the include
files, fixing the parameter names, and doing some minor namespace
adjustments. The latter should be formalizable if there is interest
in reusing the infra for another project.

* In order to signal the buffer(s) that can be used as seed, the unittest
writer can use the following syntax:

```
$ cat test/h266_dci_parser_unittest.cc
...
  // fuzzer::conv: data
  const uint8_t buffer[] = {
      // clang-format off
      0x00, 0x02, 0x20, 0x80, 0x00, 0x40
      // clang-format on
  };
...
```

The script will look for C++-defined buffers, extract all the hexadecimal
constants, and put them into a binary file.


Any setup the parser call needs (e.g. the SPS and PPS a slice header refers
to) goes inside the "begin" and "end" markers too, with its buffers sized
with `sizeof()`: converter.py rewrites `buffer, arraysize(buffer)` into the
fuzzer's `data, size`, so a setup buffer passed with `arraysize()` would be
replaced by the fuzzer input as well.

`h266_common__unescape_rbsp_fuzzer.cc` is hand-written (see its header).


# Operation

(0) Get the fuzz/corpus submodule, which holds the 
[h266nal-fuzzcorpus](https://github.com/chemag/h266nal-fuzzcorpus) repo (the
seeds plus the coverage the fuzzing campaigns found). The submodule is not
checked out by default. You need to explicitly request it:

```
$ cd h266nal
$ git submodule update --init --checkout --depth 1 -- fuzz/corpus
```

(1) In order to re-generate the fuzzers and their seed corpus, run make:

```
$ cd fuzz
$ make
```

This runs `converter.py` on each unit test, which generates a similarly-named
fuzzer (e.g. `h266_vps_parser_fuzzer.cc`) and its seed corpus
(`corpus/h266_vps_parser_fuzzer/unittest.*.bin`).

(2) Build the fuzzers (clang only):

```
$ mkdir build && cd build
$ CC=clang CXX=clang++ cmake -DBUILD_CLANG_FUZZER=ON ..
$ make
```

(3) Replay each seed corpus once (no fuzzing), as a quick check:

```
$ cd fuzz
$ make replay
```

(4) In order to run the fuzzers, use:

```
$ cd fuzz
$ make fuzz
...
```

This will run each of the generated fuzzers a fixed number of times, and
produce new cases in the per-fuzzer corpus directory. Failing inputs go to
`artifacts/`, and the logs to `logs/` (`make fuzz-report` summarizes them).


# UBSan Suppressions

The fuzz build (`-DBUILD_CLANG_FUZZER=ON`) enables UBSan's
unsigned-integer-overflow and implicit-conversion checks, which are
recoverable: a report is printed, and the run goes on. libstdc++ has some
unsigned arithmetic that wraps on purpose, and the checks flag it inside
its own headers, e.g. `std::__do_uninit_fill_n()` (`stl_uninitialized.h`),
which every `std::vector(n, value)` and `assign(n, value)` reaches. These
are not h266nal bugs. [ubsan.supp](ubsan.supp) suppresses them (one entry
per libstdc++ header, with the reason). Run the fuzzers, and the
instrumented unit tests, with it:

```
$ UBSAN_OPTIONS=suppressions=fuzz/ubsan.supp build/fuzz/<name>_fuzzer ...
```

The path is relative to the current directory: from `fuzz/`, use
`UBSAN_OPTIONS=suppressions=ubsan.supp`. Add other options with `:` (e.g.
`suppressions=fuzz/ubsan.supp:halt_on_error=1` to stop at the first
report). UBSan applies suppressions to recoverable checks only. Add a
header to the file only after checking that the report is inside the
library's own code, not a wrap in h266nal passed in.
