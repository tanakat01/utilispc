bin_PROGRAMS = utilisp
lib_LIRARIES = libutilisp.a
bindir = @bindir@
UTILISP = $(bindir)/utilisp
libdir = @libdir@
UTILISP_LIB_PATH = ${libdir}/utilisp/
UTILISP_HEADER_PATH = ${libdir}/utilisp/
LISPSYS = lispsys.l

utilisp_SOURCES = main.c alloc.c eval.c init.c input.c output.c sysfnfix.c sysfnlist.c err.c sysfnspec.c sysfnmis.c sysfncd.c sysfnpred.c sysfnio.c sysfnvec.c sysfnmap.c sysfnhash.c sysfneval.c sysfnstg.c sysfnsym.c sysfnerr.c sysfnsys.c sysfnnum.c gc.c version.c sysdep.c makecode.c proglink.c sysfnflo.c bignum.c
DEFS = -DUTILISP_LIB_PATH=\"$(UTILISP_LIB_PATH)\" -DUTILISP_HEADER_PATH=\"$(UTILISP_HEADER_PATH)\" -DLISPSYS=\"$(LISPSYS)\" -DUTILISP=\"$(UTILISP)\"
utilisp_LDADD = -lm
