lib_LTLIBRARIES = libbroad.la

libbroad_la_SOURCES = \
	BP_C-api.cpp \
	BP_Endpoint.cpp \
	BP_Proxy.cpp \
	BP_Scene.cpp

CPPFLAGS = -DGEN_INLINED
INCLUDES = -I../libmoto

pkginclude_HEADERS = \
	BP_Endpoint.h \
	BP_Proxy.h \
	BP_Scene.h 

EXTRA_DIST = broad.dsp
