INCLUDE(../../../cmake/macros.cmake)

IF(COMMAND CMAKE_POLICY)
    CMAKE_POLICY(SET CMP0003 NEW)
ENDIF()

IF(WIN32)
    # DLL export stuff under Windows (to avoid .def file)
    ADD_DEFINITIONS(-DHTTP_DLL)
ENDIF()

SET(SD_HTTP_SOURCES
    dispatcher.cpp
    ptransfer.cpp
    sink.cpp
    transfer.cpp
    writebuf.cpp
    writefile.cpp
)

SET(SD_HTTP_HEADERS
    dispatcher.h
    httpdeclspec.h
    ptransfer.h
    sink.h
    transfer.h
    writebuf.h
    writefile.h
)

SD_ADD_LIBRARY(http SHARED ${SD_HTTP_SOURCES} ${SD_HTTP_HEADERS})

target_include_directories(http PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_compile_features(http PRIVATE cxx_std_11)
set_target_properties(http PROPERTIES CXX_STANDARD 11 CXX_EXTENSIONS OFF)

ADD_INTERFACE_INCLUDEDIR()

ADD_SDL2_INCLUDEDIR()

ADD_SDLIB_INCLUDEDIR(http tgf)

ADD_CURL_INCLUDEDIR()
ADD_SDLIB_LIBRARY(http tgf)
ADD_CURL_LIBRARY(http)

IF(WIN32)
	SD_INSTALL_FILES(BIN TARGETS http)
ELSE(WIN32)
	SD_INSTALL_FILES(LIB lib TARGETS http)
ENDIF(WIN32)
