# Process this file with autoconf to produce a configure script.
AC_INIT(FreeSOLID, 0.1, gino@dtecta.com)
AM_INIT_AUTOMAKE(FreeSOLID, 0.1)
AM_CONFIG_HEADER([include/config.h])

# Checks for programs.
AC_PROG_CXX
AC_PROG_CC
AC_PROG_INSTALL
AC_PROG_RANLIB
AC_PROG_LIBTOOL

# Checks for libraries.
AC_CHECK_HEADERS(qhull/qhull_a.h)
AC_CHECK_LIB(qhull, main, s_have_qhull=yes)

if test "X${s_have_qhull}" = Xyes; then
  QHULL_LIBS="-lqhull"
else
  QHULL_LIBS=""
fi
AC_SUBST([QHULL_LIBS])

# Checks for header files.
AC_HEADER_STDC
AC_CHECK_HEADERS([float.h limits.h stddef.h stdlib.h string.h])

# Checks for typedefs, structures, and compiler characteristics.
AC_C_CONST
AC_C_INLINE

# Checks for library functions.
AC_CHECK_FUNCS([sqrt])

AC_CONFIG_FILES([Makefile
                 doc/Makefile
				 libmoto/Makefile
                 libbroad/Makefile
                 libsolid/Makefile
                 sample/Makefile])
AC_OUTPUT
