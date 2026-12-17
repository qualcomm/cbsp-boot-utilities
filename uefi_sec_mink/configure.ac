AC_PREREQ(2.61)
AC_INIT([cbsp-boot-utilities],1.1.0)
AM_INIT_AUTOMAKE([-Wall gnu foreign])
AM_MAINTAINER_MODE
AC_CONFIG_HEADERS([config.h])
AC_CONFIG_MACRO_DIR([m4])

AC_PROG_CC
AM_PROG_CC_C_O
AM_PROG_AR
AC_PROG_LIBTOOL
AC_PROG_AWK
AC_PROG_CPP
AC_PROG_INSTALL
AC_PROG_LN_S
AC_PROG_MAKE_SET

PKG_PROG_PKG_CONFIG

PKG_CHECK_MODULES(MINKADAPTOR, minkadaptor, ,
        AC_MSG_ERROR([minkadaptor is required]))
AC_SUBST(MINKADAPTOR_CFLAGS)
AC_SUBST(MINKADAPTOR_LIBS)

AC_PATH_PROG(IDLC, idlc, no)
if test "x$IDLC" = "xno"; then
        AC_MSG_ERROR([mink-idl-compiler-native is required])
fi
AC_SUBST(IDLC)

AC_ARG_WITH(systemdunitdir,
        AS_HELP_STRING([--with-systemdunitdir=DIR],
        [Path of systemd unit directory @<:@default=LIBDIR/systemd/system@:>@]),
        [path_systemdunit=$withval],
        [path_systemdunit="`$PKG_CONFIG --variable=systemdsystemunitdir systemd`"])

if (test -n "${path_systemdunit}"); then
        SYSTEMD_UNITDIR="${path_systemdunit}"
        AC_SUBST(SYSTEMD_UNITDIR)
fi
AM_CONDITIONAL(USE_SYSTEMD, test -n "${path_systemdunit}")

AC_CONFIG_FILES([Makefile])

LT_INIT
AC_OUTPUT
