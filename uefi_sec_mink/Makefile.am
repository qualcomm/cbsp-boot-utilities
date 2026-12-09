pkgconfigdir = $(libdir)/pkgconfig

AM_CFLAGS = -Wall -g \
        -Wundef \
        -Wstrict-prototypes \
        -Wno-trigraphs

ACLOCAL_AMFLAGS = -I m4

AM_CPPFLAGS = -D__packed__= \
    -DFEATURE_LE_DIAG \
    -DOE

bin_PROGRAMS = uefi_sec

uefi_sec_SOURCES = uefi_sec.c
uefi_sec_CPPFLAGS = $(AM_CPPFLAGS) $(MINKADAPTOR_CFLAGS) -I$(builddir)
uefi_sec_CFLAGS = $(AM_CFLAGS)
uefi_sec_LDADD = $(MINKADAPTOR_LIBS)

EXTRA_DIST = idl/IClientEnv.idl idl/IIO.idl idl/ICredentials.idl idl/IUEFISecApp.idl
BUILT_SOURCES = IClientEnv.h IIO.h ICredentials.h IUEFISecApp.h
CLEANFILES = $(BUILT_SOURCES)

IDLC = @IDLC@

IIO.h: $(srcdir)/idl/IIO.idl
	$(IDLC) -I $(srcdir)/idl $< -o $@

ICredentials.h: $(srcdir)/idl/ICredentials.idl
	$(IDLC) -I $(srcdir)/idl $< -o $@

IClientEnv.h: $(srcdir)/idl/IClientEnv.idl IIO.h ICredentials.h
	$(IDLC) -I $(srcdir)/idl $< -o $@

IUEFISecApp.h: $(srcdir)/idl/IUEFISecApp.idl
	$(IDLC) -I $(srcdir)/idl $< -o $@

if USE_SYSTEMD
systemdunitdir = @SYSTEMD_UNITDIR@
systemdunit_DATA = uefi_sec.service
endif
