INCLUDE(../../../cmake/macros.cmake)

ADD_MINIZIP_INCLUDEDIR()
ADD_ZLIB_INCLUDEDIR()

SET(ZIP_SOURCES unzip.cpp)
SET(ZIP_HEADERS unzip.h)

IF(WIN32)
	# DLL export stuff under Windows (to avoid .def file)
	ADD_DEFINITIONS(-DZIP_DLL)
ENDIF(WIN32)

IF(MSVC)
	# Ignore some run-time libs to avoid link time warnings and sometimes even crashes.
    SET(CMAKE_SHARED_LINKER_FLAGS_DEBUG "${CMAKE_SHARED_LINKER_FLAGS_DEBUG} /NODEFAULTLIB:msvcrt.lib")
ENDIF(MSVC)

# Disable developer warning
IF (COMMAND CMAKE_POLICY)
	CMAKE_POLICY(SET CMP0003 NEW)
ENDIF(COMMAND CMAKE_POLICY)

# Note: Headers needed for having them available in IDEs.
SD_ADD_LIBRARY(zip SHARED ${ZIP_SOURCES} ${ZIP_HEADERS})

target_include_directories(zip PUBLIC ${CMAKE_CURRENT_LIST_DIR})

ADD_SDLIB_LIBRARY(zip tgf minizip::minizip)
ADD_ZLIB_LIBRARY(zip)
ADD_MINIZIP_LIBRARY(zip)

IF(WIN32)
	SD_INSTALL_FILES(BIN TARGETS zip)
ELSE(WIN32)
	SD_INSTALL_FILES(LIB lib TARGETS zip)
ENDIF(WIN32)
