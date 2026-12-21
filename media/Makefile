# Small H.266/VVC test streams (Annex B byte stream format).
#
# All the streams are a few frames (at most 16) of 176x144 (or similar)
# testsrc. They are kept tiny on purpose: their bytes feed the unit tests and
# the fuzzing corpus. Each comment says which syntax paths the stream reaches
# (see FEATURES.txt for the trace evidence).
#
# Encoders:
# * VVENC: vvenc 1.15.0-dev (~/proj/vvenc/bin/release-static), the default.
# * VVENC16: vvenc 1.6.0 (~/proj/vvenc/install), only for the LMCS stream
#   (the LMCS options are gone from the 1.15 command line).
# * UVG266: uvg266 0.2.3.
# * VVENC_GCI: vvenc 1.15.0-dev patched to write general_constraints_info()
#   (vvenc_gci.patch), only for the GCI stream: no available encoder writes
#   gci_present_flag 1. See the vvenc-gci target.

VVENC ?= $(HOME)/proj/vvenc/bin/release-static/vvencFFapp
VVENC16 ?= $(HOME)/proj/vvenc/install/bin/vvencFFapp
UVG266 ?= $(HOME)/proj/uvg266/build/uvg266
VVDEC ?= $(HOME)/proj/vvdec/bin/release-static/vvdecapp

# raw source: $(call yuv,<lavfi source>,<size>,<frames>,<pix_fmt>,<file>)
yuv = ffmpeg -loglevel error -y -f lavfi -i $(1)=size=$(2):rate=30 \
    -frames:v $(3) -pix_fmt $(4) -f rawvideo $(5)
SRC420 = $(call yuv,testsrc,176x144,$(1),yuv420p,$@.yuv)
SRC420P10 = $(call yuv,testsrc,176x144,$(1),yuv420p10le,$@.yuv)

# vvenc: fastest preset, single thread (deterministic output, and no
# thread-dependent automatic WPP), QP 37
VV = -s 176x144 --fps 30 --preset faster -q 37 -t 1 -v 1
# uvg266: fastest preset, single thread, QP 37
UV = --input-res 176x144 --input-fps 30 --preset ultrafast -q 37 --threads 0

STREAMS = \
    vvc.420.8bit.vvenc.266 \
    vvc.420.10bit.vvenc.266 \
    vvc.400.8bit.vvenc.266 \
    vvc.420.8bit.uvg266.266 \
    vvc.400.8bit.uvg266.266 \
    vvc.intra.vvenc.266 \
    vvc.lowdelay.vvenc.266 \
    vvc.ra.uvg266.266 \
    vvc.tiles.vvenc.266 \
    vvc.tiles.uvg266.266 \
    vvc.wpp.vvenc.266 \
    vvc.alf.ccalf.vvenc.266 \
    vvc.lmcs.vvenc.266 \
    vvc.lmcs.uvg266.266 \
    vvc.hdr10.vvenc.266 \
    vvc.hlg.vvenc.266 \
    vvc.bt709.vvenc.266 \
    vvc.aud.vvenc.266 \
    vvc.hrd.vvenc.266 \
    vvc.rpr.vvenc.266 \
    vvc.idr.dci.vvenc.266 \
    vvc.fgc.vvenc.266 \
    vvc.tools.vvenc.266 \
    vvc.scc.vvenc.266 \
    vvc.qp.vvenc.266 \
    vvc.deblock.vvenc.266 \
    vvc.eos.vvenc.266 \
    vvc.gci.vvenc.266

BSF = $(STREAMS:=.bsf)

# vvcC box payloads (FullBox version and flags, then the
# VvcDecoderConfigurationRecord, without the 8-byte box header), from
# muxing a stream into MP4 with ffmpeg, except vvc.gci.vvenc.vvcc, which
# make_vvcc.py writes (ffmpeg's vvcC writer is not a reference for the
# general_constraint_info field)
VVCC = \
    vvc.420.8bit.vvenc.vvcc \
    vvc.ra.uvg266.vvcc \
    vvc.gci.vvenc.vvcc


all: $(STREAMS) $(BSF) $(VVCC)

.PHONY: all check check-vvcc verify clean


# random access (GOP 32), 8-bit: IDR_W_RADL, RADL, STSA, TRAIL, 6 temporal
# sublayers (nuh_temporal_id_plus1 up to 6), dpb_parameters() per sublayer
vvc.420.8bit.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --InternalBitDepth 8 -b $@
	\rm -f $@.yuv

# random access, 10-bit input and coding (sps_bitdepth_minus8 2), ALF APS
vvc.420.10bit.vvenc.266:
	$(call SRC420P10,10)
	$(VVENC) $(VV) -i $@.yuv --InputBitDepth 10 -f 10 -b $@
	\rm -f $@.yuv

# monochrome (sps_chroma_format_idc 0): no chroma syntax anywhere
vvc.400.8bit.vvenc.266:
	$(call yuv,testsrc,176x144,10,gray,$@.yuv)
	$(VVENC) $(VV) -i $@.yuv -f 10 --InputChromaFormat 400 \
	    --ChromaFormatIDC 400 --InternalBitDepth 8 -b $@
	\rm -f $@.yuv

# uvg266 defaults (low-delay B, lp-g4d3t1): IDR_N_LP + TRAIL, B slices,
# prefix user data unregistered SEI (5), suffix picture checksum SEI (132)
vvc.420.8bit.uvg266.266:
	$(call SRC420,10)
	$(UVG266) $(UV) -i $@.yuv -n 10 -o $@
	\rm -f $@.yuv

# uvg266 monochrome
vvc.400.8bit.uvg266.266:
	$(call yuv,testsrc,176x144,10,gray,$@.yuv)
	$(UVG266) $(UV) -i $@.yuv -n 10 --input-format P400 -o $@
	\rm -f $@.yuv

# all intra: IDR_N_LP then CRA pictures, one sublayer, an ALF APS per picture
vvc.intra.vvenc.266:
	$(call SRC420,3)
	$(VVENC) $(VV) -i $@.yuv -f 3 --IntraPeriod 1 -b $@
	\rm -f $@.yuv

# low delay (no reordering, GOP 8): IDR_N_LP + TRAIL, 4-entry ref pic lists
vvc.lowdelay.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --PicReordering 0 -g 8 -dr none -b $@
	\rm -f $@.yuv

# uvg266 random access (GOP 8, open GOP): CRA with RASL pictures, I/P/B
vvc.ra.uvg266.266:
	$(call SRC420,10)
	$(UVG266) $(UV) -i $@.yuv -n 10 --gop 8 --bipred -p 8 -o $@
	\rm -f $@.yuv

# 15 tiles (non-uniform explicit columns 2,1,.. and rows 2,..; CTU 32), one
# rectangular slice, pps_*_info_in_ph flags, slice entry points
vvc.tiles.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --CTUSize 32 --EnablePicPartitioning 1 \
	    --TileColumnWidthArray 2,1 --TileRowHeightArray 2 --Level 6.2 -b $@
	\rm -f $@.yuv

# uvg266 3x2 tiles (pps_num_exp_tile_columns_minus1 2, rows 1), one slice
# per subpicture (pps_single_slice_per_subpic_flag 1). 192x128 is a whole
# number of 64x64 CTUs: uvg266 0.2.3 asserts on partial CTUs with tiles.
vvc.tiles.uvg266.266:
	$(call yuv,testsrc,192x128,4,yuv420p,$@.yuv)
	$(UVG266) --input-res 192x128 --input-fps 30 --preset ultrafast -q 37 \
	    --threads 0 -i $@.yuv -n 4 --tiles 3x2 -o $@
	\rm -f $@.yuv

# entropy coding sync (sps_entropy_coding_sync_enabled_flag 1, CTU 32):
# one entry point per CTU row
vvc.wpp.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --CTUSize 32 --WaveFrontSynchro 1 -b $@
	\rm -f $@.yuv

# ALF APS (aps_params_type 0) with a CC-ALF Cr filter
# (alf_cc_cr_filter_signal_flag 1, sh_alf_cc_cr_enabled_flag 1): vvenc only
# picks CC-ALF on chroma-rich content (mandelbrot, all intra, QP 22; the
# choice is fragile: other QPs, frame counts, or thread counts lose it)
vvc.alf.ccalf.vvenc.266:
	$(call yuv,mandelbrot,176x144,3,yuv420p,$@.yuv)
	$(VVENC) $(VV) -i $@.yuv -f 3 -q 22 --IntraPeriod 1 --ALF 1 --CCALF 1 \
	    -b $@
	\rm -f $@.yuv

# LMCS APS (aps_params_type 1), ph_lmcs_enabled_flag, chroma residual scale
vvc.lmcs.vvenc.266:
	$(call SRC420,10)
	$(VVENC16) -s 176x144 -fr 30 --preset faster -q 32 -t 1 -v 1 \
	    -i $@.yuv -f 10 --LMCS 1 --LMCSSignalType 0 -b $@
	\rm -f $@.yuv

# uvg266 LMCS (hidden --lmcs option): aps_params_type 1
vvc.lmcs.uvg266.266:
	$(call SRC420,10)
	$(UVG266) $(UV) -i $@.yuv -n 10 --lmcs -o $@
	\rm -f $@.yuv

# HDR10: 10-bit, VUI BT.2020 PQ (9/16/9), chroma location, mastering display
# colour volume SEI (137), content light level SEI (144), cu_qp_delta
vvc.hdr10.vvenc.266:
	$(call SRC420P10,10)
	$(VVENC) $(VV) -i $@.yuv --InputBitDepth 10 -f 10 --Hdr pq_2020 \
	    --MasteringDisplayColourVolume 13250,34500,7500,3000,34000,16000,15635,16450,10000000,1 \
	    --MaxContentLightLevel 1000,400 -b $@
	\rm -f $@.yuv

# HLG: VUI BT.2020 (transfer 14), alternative transfer characteristics SEI
# (147, preferred_transfer_characteristics 18)
vvc.hlg.vvenc.266:
	$(call SRC420P10,10)
	$(VVENC) $(VV) -i $@.yuv --InputBitDepth 10 -f 10 --Hdr hlg_2020 -b $@
	\rm -f $@.yuv

# SDR BT.709 VUI (1/1/1), MD5 decoded picture hash SEI (132, hash type 0)
vvc.bt709.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --Sdr sdr_709 -dph md5 -b $@
	\rm -f $@.yuv

# access unit delimiters (aud_irap_or_gdr_flag, aud_pic_type), CRC decoded
# picture hash SEI (hash type 1)
vvc.aud.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 -dph crc --AccessUnitDelimiter 1 -b $@
	\rm -f $@.yuv

# HRD: general_timing_hrd_parameters() and ols_timing_hrd_parameters() in
# the SPS, buffering period SEI (0), picture timing SEI (1), rate control
vvc.hrd.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --SEIBufferingPeriod 1 \
	    --SEIPictureTiming 1 --TargetBitrate 100k -b $@
	\rm -f $@.yuv

# RPR: sps_ref_pic_resampling_enabled_flag 1, sps_res_change_in_clvs_allowed
# flag 1, max size 176x144; two segments (176x144, then 88x72 starting with
# an IDR) sharing the SPS: pps_pic_width_in_luma_samples 176 then 88
vvc.rpr.vvenc.266:
	$(call yuv,testsrc,176x144,8,yuv420p,$@.1.yuv)
	ffmpeg -loglevel error -y -f lavfi -i testsrc=size=176x144:rate=30 \
	    -frames:v 16 -vf scale=88:72 -pix_fmt yuv420p -f rawvideo $@.2.yuv
	$(VVENC) $(VV) -i $@.1.yuv -f 8 -dr cra_cre --RPR 2 \
	    --MaxPicSize 176x144 -g 16 --IntraPeriod 8 --segment first -b $@.1
	$(VVENC) $(VV) -s 88x72 -i $@.2.yuv -fs 8 -f 8 -dr cra_cre --RPR 2 \
	    --MaxPicSize 176x144 -g 16 --IntraPeriod 8 --segment last -b $@.2
	cat $@.1 $@.2 > $@
	\rm -f $@.1.yuv $@.2.yuv $@.1 $@.2

# DCI NAL unit (13), IDR_N_LP without leading pictures, ref pic lists in IDR
# slice headers (sps_idr_rpl_present_flag 1), STSA pictures
vvc.idr.dci.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --EnableDecodingParameterSet 1 \
	    -dr idr_no_radl --IDRRefParamList 1 -b $@
	\rm -f $@.yuv

# film grain characteristics SEI (19), from the encoder's grain analysis
vvc.fgc.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --fga 1 -b $@
	\rm -f $@.yuv

# coding tool flags: no dependent quantization, sign data hiding
# (sh_sign_data_hiding_used_flag 1), explicit intra MTS, SBT, ISP, JCCR,
# LFNST
vvc.tools.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --DepQuant 0 --SignHideFlag 1 --MTS 1 \
	    --LFNST 1 --SBT 1 --ISP 1 --JointCbCr 1 -b $@
	\rm -f $@.yuv

# screen content tools: IBC (sps_six_minus_max_num_ibc_merge_cand), transform
# skip (sps_log2_transform_skip_max_size_minus2, sps_min_qp_prime_ts), BDPCM
vvc.scc.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --ForceSCC 3 --IBC 1 --TransformSkip 1 \
	    --BDPCM 1 --ChromaTS 1 -b $@
	\rm -f $@.yuv

# QP syntax: separate chroma QP mapping tables (sps_same_qp_table_for_chroma
# flag 0), PPS Cb/Cr offsets, chroma QP offset list, slice chroma QP offsets,
# cu_qp_delta and cu_chroma_qp_offset subdivisions in the picture header
vvc.qp.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --SameCQPTablesForAllChroma 0 \
	    --QpInValCb 17,22,34,42 --QpOutValCb 17,23,35,39 \
	    --QpInValCr 17,22,34,42 --QpOutValCr 17,24,36,40 \
	    --QpInValCbCr 17,22,34,42 --QpOutValCbCr 17,25,35,41 \
	    --CbQpOffset 2 --CrQpOffset -2 --MaxCuChromaQpOffsetSubdiv 2 \
	    --SliceChromaQPOffsetPeriodicity 1 \
	    --SliceCbQpOffsetIntraOrPeriodic 1 \
	    --SliceCrQpOffsetIntraOrPeriodic -1 --MaxCuDQPSubdiv 2 \
	    --PerceptQPA 1 -b $@
	\rm -f $@.yuv

# deblocking control in the PPS: override enabled, luma beta/tc offsets,
# chroma tool offsets (pps_chroma_tool_offsets_present_flag 1)
vvc.deblock.vvenc.266:
	$(call SRC420,10)
	$(VVENC) $(VV) -i $@.yuv -f 10 --LoopFilterOffsetInPPS 0 \
	    --LoopFilterBetaOffset_div2 2 --LoopFilterTcOffset_div2 -2 \
	    --LoopFilterCbBetaOffset_div2 1 -b $@
	\rm -f $@.yuv

# two coded video sequences (IDR, POC restarts) with an end of sequence NAL
# unit (21) between them and an end of bitstream NAL unit (22) at the end,
# both written by hand (00 00 00 01 + 2-byte NAL unit header)
vvc.eos.vvenc.266:
	$(call SRC420,6)
	$(VVENC) $(VV) -i $@.yuv -f 3 -b $@.1
	$(VVENC) $(VV) -i $@.yuv -fs 3 -f 3 -b $@.2
	{ cat $@.1; printf '\000\000\000\001\000\251'; cat $@.2; \
	    printf '\000\000\000\001\000\261'; } > $@
	\rm -f $@.yuv $@.1 $@.2

# general_constraints_info() present in the SPS profile_tier_level()
# (gci_present_flag 1: the constraint flags, gci_num_additional_bits 0), from
# the patched vvenc (vvenc-gci): random access, 3 frames
vvc.gci.vvenc.266: | $(VVENC_GCI)
	$(call SRC420,3)
	$(VVENC_GCI) $(VV) -i $@.yuv -f 3 --InternalBitDepth 8 -b $@
	\rm -f $@.yuv

# a vvcC built from the parameter sets by make_vvcc.py (ISO/IEC 14496-15,
# Section 11.2.4.2), with the general_constraint_info field of the GCI stream
vvc.gci.vvenc.vvcc: vvc.gci.vvenc.266 make_vvcc.py
	./make_vvcc.py $< $@

%.vvcc: %.266 extract_box.py
	ffmpeg -loglevel error -y -i $< -c:v copy -f mp4 $@.mp4
	./extract_box.py vvcC $@.mp4 $@
	\rm -f $@.mp4

%.266.bsf: %.266
	ffmpeg -i $^ -c:v copy -bsf:v trace_headers -f null - > $@ 2>&1

# decode every stream with vvdec and ffmpeg, and check the size limit
verify: $(STREAMS)
	@for f in $(STREAMS); do \
	  sz=$$(stat -c %s $$f); \
	  $(VVDEC) -b $$f -o /dev/null > /dev/null 2>&1; vd=$$?; \
	  ff=$$(ffmpeg -v error -i $$f -f null - 2>&1 | wc -l); \
	  st=ok; [ $$vd -ne 0 -o $$ff -ne 0 -o $$sz -ge 30720 ] && st=FAIL; \
	  printf '%-28s %6d bytes  vvdec_rc=%d ffmpeg_errors=%d  %s\n' \
	      $$f $$sz $$vd $$ff $$st; \
	done

# vvenc patched to write general_constraints_info() (vvenc_gci.patch).
# VVENC_SRC is copied to VVENC_GCI_DIR, patched, and built there (out of
# this tree, and without touching the vvenc checkout).
VVENC_SRC ?= $(HOME)/proj/vvenc
VVENC_GCI_DIR ?= /tmp/vvenc-gci
VVENC_GCI ?= $(VVENC_GCI_DIR)/src/bin/release-static/vvencFFapp
JOBS ?= 8

.PHONY: vvenc-gci

vvenc-gci: $(VVENC_GCI)

$(VVENC_GCI): vvenc_gci.patch
	\rm -rf $(VVENC_GCI_DIR)
	mkdir -p $(VVENC_GCI_DIR)
	rsync -a --exclude build --exclude bin --exclude lib --exclude .git \
	    $(VVENC_SRC)/ $(VVENC_GCI_DIR)/src/
	patch -d $(VVENC_GCI_DIR)/src -p1 < vvenc_gci.patch
	cmake -S $(VVENC_GCI_DIR)/src -B $(VVENC_GCI_DIR)/build \
	    -DCMAKE_BUILD_TYPE=Release
	cmake --build $(VVENC_GCI_DIR)/build --parallel $(JOBS) \
	    --target vvencFFapp

# cross-check the h266nal dump of every stream against its trace
H266NAL ?= ../build/tools/h266nal

check: $(BSF)
	./check_trace.py --h266nal $(H266NAL) $(STREAMS)

# build a vvcC from the parameter sets of every stream (make_vvcc.py), and
# check that h266nal parses all of it, and parses the same
# general_constraints_info() out of its general_constraint_info field as out
# of the SPS profile_tier_level() (see ../conformance for the conformance
# bitstreams)
check-vvcc: $(STREAMS)
	./check_vvcc.py --h266nal $(H266NAL) $(STREAMS)

clean:
	\rm -f $(STREAMS) $(BSF) $(VVCC)
