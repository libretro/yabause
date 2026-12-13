# CD image reader regression test (CHD layout, lent sectors). Needs python3 and chdman (mame-tools).
SRC     := ../../..
CHDR    := $(SRC)/libchdr
LRC     := ../../libretro-common
CC      ?= cc
SAN     ?= -fsanitize=address,undefined
CFLAGS  += -g -O1 $(SAN) -w -D__LIBRETRO__ -DNO_CLI -DHAVE_STDINT_H=1 \
	-DENABLE_CHD=1 -DENABLE_ZLIB=1 -DHAVE_LROUND -D_7ZIP_ST \
	-DFLAC__HAS_OGG=0 -DFLAC__NO_DLL -DPACKAGE_VERSION=\"1.3.3\" \
	-I$(SRC) -I.. -I$(LRC)/include -I$(CHDR)/include \
	-I$(CHDR)/deps/lzma-19.00/include -I$(CHDR)/deps/flac-1.3.3/include \
	-I$(CHDR)/deps/flac-1.3.3/src/include -I$(CHDR)/deps/zlib-1.2.11

SOURCES := chd_read_test.c $(SRC)/cd-libretro.c $(SRC)/junzip.c \
	$(addprefix $(CHDR)/src/libchdr_,chd.c bitstream.c huffman.c flac.c cdrom.c) \
	$(addprefix $(CHDR)/deps/flac-1.3.3/src/,stream_decoder.c format.c bitreader.c crc.c memory.c lpc.c cpu.c md5.c fixed.c) \
	$(addprefix $(CHDR)/deps/lzma-19.00/src/,LzmaEnc.c LzFind.c LzmaDec.c) \
	$(addprefix $(CHDR)/deps/zlib-1.2.11/,adler32.c crc32.c inffast.c inflate.c inftrees.c zutil.c) \
	$(addprefix $(LRC)/,streams/file_stream.c streams/file_stream_transforms.c \
	vfs/vfs_implementation.c file/file_path.c compat/compat_strl.c \
	compat/compat_strcasestr.c string/stdstring.c encodings/encoding_utf.c \
	time/rtime.c compat/fopen_utf8.c compat/compat_posix_string.c)

CASES := nights_s nights_m pgcmd_s pgcmd_m postg_s postg_m cooked_s cooked_m mono_s mono_m

all: chd_read_test

chd_read_test: $(SOURCES)
	$(CC) $(CFLAGS) -o $@ $(SOURCES) -lm -lpthread

discs.stamp: gen_disc.py
	mkdir -p work && cd work && python3 ../gen_disc.py
	for c in $(CASES); do chdman createcd -f -i work/$$c.cue -o work/$$c.chd >/dev/null 2>&1 || exit 1; done
	cd work && python3 -c "import zipfile,glob; z=zipfile.ZipFile('nights_m.zip','w',zipfile.ZIP_DEFLATED); [z.write(f) for f in ['nights_m.cue']+sorted(glob.glob('nights_m_*.bin'))]"
	touch $@

check: chd_read_test discs.stamp
	ASAN_OPTIONS=detect_leaks=0 ./chd_read_test $(foreach c,$(CASES),work/$(c).chd work/$(c).truth) --lend work/nights_m.zip

clean:
	rm -rf chd_read_test work discs.stamp

.PHONY: all check clean
