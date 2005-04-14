noinst_PROGRAMS = sample x_wing teapot torus

sample_SOURCES = sample.cpp
x_wing_SOURCES = x_wing.cpp
teapot_SOURCES = teapot.cpp
torus_SOURCES = torus.cpp

sample_LDFLAGS = -L@TOPDIR@/libsolid -lFreeSOLID
x_wing_LDFLAGS = -L@TOPDIR@/libsolid -lFreeSOLID
teapot_LDFLAGS = -L@TOPDIR@/libsolid -lFreeSOLID
torus_LDFLAGS = @SDL_LIBS@ @GL_LIBS@ -L@TOPDIR@/libsolid -lFreeSOLID
torus_CPPFLAGS = -ggdb @SDL_CFLAGS@
