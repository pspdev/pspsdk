SUBDIRS = PrxEncrypter
bin_PROGRAMS = bin2s bin2c bin2o pack-pbp unpack-pbp mksfo mksfoex psp-config psp-build-exports psp-prxgen psp-fixup-imports

bin2s_SOURCES = bin2s.c
bin2c_SOURCES = bin2c.c
bin2o_SOURCES = bin2o.c

pack_pbp_SOURCES = pack-pbp.c
unpack_pbp_SOURCES = unpack-pbp.c

check_PROGRAMS = test-unpack-pbp test-psp-prxgen test-mksfoex test-heap-size test-pspgup
TESTS = $(check_PROGRAMS)
test_unpack_pbp_SOURCES = test-unpack-pbp.c
test_psp_prxgen_SOURCES = test-psp-prxgen.c
test_mksfoex_SOURCES = test-mksfoex.c
EXTRA_DIST = tests/param-sfo/CMakeLists.txt tests/param-sfo/check-invalid.cmake
test_heap_size_SOURCES = test-heap-size.c
test_pspgup_SOURCES = test-pspgup.c
test_pspgup_CPPFLAGS = -I$(top_srcdir)/src/gu -isystem $(top_srcdir)/src/base

mksfo_SOURCES = mksfo.c

mksfoex_SOURCES = mksfoex.c

psp_config_SOURCES = psp-config.c getopt_long.c

psp_build_exports_SOURCES = psp-build-exports.c getopt_long.c sha1.c

psp_prxgen_SOURCES = psp-prxgen.c getopt_long.c

psp_fixup_imports_SOURCES = psp-fixup-imports.c getopt_long.c sha1.c

noinst_HEADERS = elftypes.h getopt.h prxtypes.h sha1.h types.h

psp_create_license_directorydir = @PSPDEV_BINDIR@
psp_create_license_directory_SCRIPTS = psp-create-license-directory
