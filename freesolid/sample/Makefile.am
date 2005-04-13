noinst_PROGRAMS = sample x_wing teapot torus

sample_SOURCES = sample.cpp
x_wing_SOURCES = x_wing.cpp
teapot_SOURCES = teapot.cpp
torus_SOURCES = torus.cpp

CPPFLAGS = @CPPFLAGS@

sample_LDADD = ../libsolid/libFreeSOLID.la
x_wing_LDADD = ../libsolid/libFreeSOLID.la
teapot_LDADD = ../libsolid/libFreeSOLID.la
torus_LDADD = ../libsolid/libFreeSOLID.la
torus_LDFLAGS = @SDL_LIBS@ @GL_LIBS@
torus_CPPFLAGS = -ggdb @SDL_CFLAGS@