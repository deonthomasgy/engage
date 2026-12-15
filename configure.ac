AC_INIT([engage], [1.0.2], [hannes.janetzek@gmail.com])
AC_CONFIG_SRCDIR([src/e_mod_main.c])
AC_CONFIG_MACRO_DIR([m4])
AM_INIT_AUTOMAKE([1.11 silent-rules])
AM_SILENT_RULES([yes])
AC_CONFIG_HEADERS([config.h])
AC_PROG_CC
LT_INIT([disable-static])

AM_GNU_GETTEXT_VERSION([0.19.8])
AM_GNU_GETTEXT([external])
AM_CONDITIONAL([ENGAGE_NLS], [test "x$USE_NLS" = xyes])

PKG_CHECK_MODULES([E], [enlightenment])
PKG_CHECK_MODULES([EDJE], [edje])
PKG_CHECK_VAR([MODULE_ARCH], [enlightenment], [module_arch], [],
              [AC_MSG_ERROR([enlightenment.pc does not specify module_arch])])
PKG_CHECK_VAR([MODULES], [enlightenment], [modules], [],
              [AC_MSG_ERROR([enlightenment.pc does not specify modules])])

AC_ARG_WITH([edje-cc],
  AS_HELP_STRING([--with-edje-cc=PATH], [specify a specific path to edje_cc]),
  [EDJE_CC=$withval],
  [AC_PATH_PROG([EDJE_CC], [edje_cc], [], [`$PKG_CONFIG --variable=prefix edje`/bin:$PATH])])
AS_IF([test ! -x "$EDJE_CC"], [AC_MSG_ERROR([edje_cc is required])])
AC_SUBST([EDJE_CC])

AC_ARG_ENABLE([homedir-install],
  AS_HELP_STRING([--enable-homedir-install], [install in the user's Enlightenment module directory]))
AS_IF([test "x$enable_homedir_install" = xyes],
      [datadir="${E_HOME:-$HOME/.e}/e/modules/$PACKAGE"],
      [datadir="$MODULES/$PACKAGE"])
localedir='${datadir}/locale'

AC_CONFIG_FILES([
Makefile
data/Makefile
data/themes/Makefile
src/Makefile
module.desktop
e_modules-engage.spec
po/Makefile.in
])
AC_OUTPUT
AC_MSG_NOTICE([Installing $PACKAGE $VERSION in $datadir ($MODULE_ARCH)])
