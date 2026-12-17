AM_CFLAGS = -Wall -g \
        -Wundef \
        -Wstrict-prototypes \
        -Wno-trigraphs

ACLOCAL_AMFLAGS = -I m4

bin_PROGRAMS = uefi_sec_mink

uefi_sec_mink_SOURCES = uefi_sec_mink.c
uefi_sec_mink_CPPFLAGS = $(MINKADAPTOR_CFLAGS) -I$(builddir)
uefi_sec_mink_CFLAGS = $(AM_CFLAGS)
uefi_sec_mink_LDADD = $(MINKADAPTOR_LIBS)

EXTRA_DIST = Readme.md idl/IClientEnv.idl idl/IIO.idl idl/ICredentials.idl idl/IUEFISecApp.idl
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
systemdunit_DATA = uefi_sec_mink.service
endif
