lib_LTLIBRARIES = libFreeSOLID.la

libFreeSOLID_la_CPPFLAGS = -I../include -I./include -I. -I../libbroad -I../libmoto

libFreeSOLID_la_SOURCES = \
	Transform.cpp Convex.cpp Box.cpp Cone.cpp Cylinder.cpp Sphere.cpp \
	Ellipsoid.cpp Simplex.cpp Polygon.cpp Polyhedron.cpp Complex.cpp \
	BBoxTree.cpp Object.cpp Response.cpp RespTable.cpp \
	C-api.cpp 	\
	@TOPDIR@/libbroad/BP_C-api.cpp \
	@TOPDIR@/libbroad/BP_Endpoint.cpp \
	@TOPDIR@/libbroad/BP_Proxy.cpp \
	@TOPDIR@/libbroad/BP_Scene.cpp \
	@TOPDIR@/libmoto/GEN_random.cpp \
	@TOPDIR@/libmoto/MT_Matrix3x3.cpp \
	@TOPDIR@/libmoto/MT_Point2.cpp \
	@TOPDIR@/libmoto/MT_Point3.cpp \
	@TOPDIR@/libmoto/MT_Quaternion.cpp \
	@TOPDIR@/libmoto/MT_Transform.cpp \
	@TOPDIR@/libmoto/MT_Vector2.cpp \
	@TOPDIR@/libmoto/MT_Vector3.cpp \
	@TOPDIR@/libmoto/MT_Vector4.cpp

libFreeSOLID_la_LDFLAGS = -no-undefined -version-info @FREESOLID_CURRENT@:@FREESOLID_REVISION@:@FREESOLID_AGE@ -release @VERSION@

LIBS = -lm

if QHULL

libFreeSOLID_la_CPPFLAGS+= -I@TOPDIR@/qhull/src
libFreeSOLID_la_LDFLAGS+= -L@TOPDIR@/qhull/src
libFreeSOLID_la_SOURCES+= 	@TOPDIR@/qhull/src/user.c \
				@TOPDIR@/qhull/src/global.c \
				@TOPDIR@/qhull/src/stat.c \
				@TOPDIR@/qhull/src/io.c \
				@TOPDIR@/qhull/src/geom2.c \
				@TOPDIR@/qhull/src/poly2.c \
				@TOPDIR@/qhull/src/merge.c \
				@TOPDIR@/qhull/src/qhull.c \
				@TOPDIR@/qhull/src/geom.c \
				@TOPDIR@/qhull/src/poly.c \
				@TOPDIR@/qhull/src/qset.c \
				@TOPDIR@/qhull/src/mem.c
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
	VertexBase.h \
	@TOPDIR@/libbroad/BP_Endpoint.h \
	@TOPDIR@/libbroad/BP_Proxy.h \
	@TOPDIR@/libbroad/BP_Scene.h \
	@TOPDIR@/libmoto/GEN_List.h \
	@TOPDIR@/libmoto/GEN_MinMax.h \
	@TOPDIR@/libmoto/GEN_Optimize.h \
	@TOPDIR@/libmoto/GEN_random.h \
	@TOPDIR@/libmoto/GEN_Stream.h \
	@TOPDIR@/libmoto/MT_Matrix3x3.h \
	@TOPDIR@/libmoto/MT_Point2.h \
	@TOPDIR@/libmoto/MT_Point3.h \
	@TOPDIR@/libmoto/MT_Point.h \
	@TOPDIR@/libmoto/MT_Quaternion.h \
	@TOPDIR@/libmoto/MT_Scalar.h \
	@TOPDIR@/libmoto/MT_Transform.h \
	@TOPDIR@/libmoto/MT_Tuple2.h \
	@TOPDIR@/libmoto/MT_Tuple3.h \
	@TOPDIR@/libmoto/MT_Tuple4.h \
	@TOPDIR@/libmoto/MT_Vector2.h \
	@TOPDIR@/libmoto/MT_Vector3.h \
	@TOPDIR@/libmoto/MT_Vector4.h


