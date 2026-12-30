INCLUDE(../../../cmake/macros.cmake)

SET(HASH_SOURCES sha256.cpp)
SET(HASH_HEADERS hash.h sha256.h)

IF(WIN32)
	# DLL export stuff under Windows (to avoid .def file)
	ADD_DEFINITIONS(-DHASH_DLL)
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
SD_ADD_LIBRARY(hash SHARED ${HASH_SOURCES} ${HASH_HEADERS})

target_include_directories(hash PUBLIC ${CMAKE_CURRENT_LIST_DIR})

find_package(rhash REQUIRED)

ADD_SDLIB_LIBRARY(hash rhash::rhash)

IF(WIN32)
	SD_INSTALL_FILES(BIN TARGETS hash)
ELSE(WIN32)
	SD_INSTALL_FILES(LIB lib TARGETS hash)
ENDIF(WIN32)
