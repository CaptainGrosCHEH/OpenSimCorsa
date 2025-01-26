lib_LTLIBRARIES = libFreeSOLID.la

libFreeSOLID_la_CPPFLAGS = -I../include -I./include -I. -I../libbroad -I../libmoto

libFreeSOLID_la_SOURCES = \
	Transform.cpp Convex.cpp Box.cpp Cone.cpp Cylinder.cpp Sphere.cpp \
	Ellipsoid.cpp Simplex.cpp Polygon.cpp Polyhedron.cpp Complex.cpp \
	BBoxTree.cpp Object.cpp Response.cpp RespTable.cpp \
	C-api.cpp
libFreeSOLID_la_LDFLAGS = -L@TOPDIR@/libmoto -lmoto -L@TOPDIR@/libbroad -lbroad -no-undefined -version-info @FREESOLID_CURRENT@:@FREESOLID_REVISION@:@FREESOLID_AGE@ -release @VERSION@

LIBS = -lm

if QHULL
libFreeSOLID_la_CPPFLAGS+= -I@TOPDIR@/qhull/src
libFreeSOLID_la_LDFLAGS+= -L@TOPDIR@/qhull/src -lqhull
endif

pkginclude_HEADERS = \
	AlgoTable.h \
	BBox.h \
	BBoxTree.h \
	Box.h \
	Complex.h \
	Cone.h \
	Convex.h \
	Cylinder.h \
	Encounter.h \
	IndexArray.h \
	Object.h \
	Polygon.h \
	Polyhedron.h \
	Polytope.h \
	RespTable.h \
	Response.h \
	Shape.h \
	Simplex.h \
	Sphere.h \
	Ellipsoid.h \
	Transform.h \
	VertexBase.h

