# Cross-check h266nal against ffmpeg trace_headers on the H.266 conformance
# bitstreams (Rec. ITU-T H.266.1).
#
# The bitstreams are not part of this repository (see README.md): point
# DATASET at a directory that holds them (the .bit files, at any depth).
# The traces are produced on the fly (check_trace.py --ffmpeg), so nothing
# is written next to the bitstreams.
#
#   make                                  # check every bitstream
#   make DATASET=/path/to/vectors         # point at a different copy
#   make MAX_SIZE=2M                      # only the smaller bitstreams
#   make JOBS=8                           # streams checked in parallel
#
# The results go to conformance.<name>.txt (one line per bitstream, then the
# totals), where <name> is the last component of DATASET.

DATASET ?= $(HOME)/work/video/dataset/h266_conformance/202309/fdis
H266NAL ?= ../build/tools/h266nal
CHECK_TRACE ?= ../media/check_trace.py
FFMPEG ?= ffmpeg
JOBS ?= 4
# skip the bitstreams of this size or larger (find -size units)
MAX_SIZE ?= 100M

NAME = $(notdir $(patsubst %/,%,$(DATASET)))
RESULT = conformance.$(NAME).txt

.PHONY: all check clean

all: check

check: $(H266NAL)
	@test -d "$(DATASET)" || \
	    { echo "error: no such directory: $(DATASET)"; exit 1; }
	cd $(DATASET) && find . -name '*.bit' -size -$(MAX_SIZE) | sort | \
	    xargs $(abspath $(CHECK_TRACE)) --h266nal $(abspath $(H266NAL)) \
	    --ffmpeg $(FFMPEG) -j $(JOBS) | tee $(abspath $(RESULT))

# there is nothing here that knows how to build the binary, so just explain
# how to get one
$(H266NAL):
	@test -x "$@" || { \
	    echo "error: cannot find $@"; \
	    echo "build it first: (cd .. && mkdir -p build && cd build &&" \
	        "cmake .. && make)"; \
	    echo "or point at another one: make H266NAL=/path/to/h266nal"; \
	    exit 1; \
	}

clean:
	rm -f conformance.*.txt
