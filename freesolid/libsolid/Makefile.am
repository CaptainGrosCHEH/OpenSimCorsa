lib_LTLIBRARIES = libsolid.la

libsolid_la_SOURCES = \
	Transform.cpp Convex.cpp Box.cpp Cone.cpp Cylinder.cpp Sphere.cpp \
	Simplex.cpp Polygon.cpp Polyhedron.cpp Complex.cpp \
	BBoxTree.cpp Object.cpp Response.cpp RespTable.cpp \
	C-api.cpp

CPPFLAGS = -DGEN_INLINED
INCLUDES = -I../libmoto
LIBS = @QHULL_LIBS@ -lm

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
	Transform.h \
	VertexBase.h

