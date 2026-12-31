INCLUDE(../../../../cmake/macros.cmake)

SET(_SOURCES snddefault.cpp
                       CarSoundData.cpp
                       Sound.cpp OpenalSound.cpp
                       SoundInterface.cpp
                       OpenalSoundInterface.cpp
                       EngineSynth.cpp
                       grsound.cpp)
SET(_HEADERS snddefault.h
                       CarSoundData.h
                       Sound.h OpenalSound.h
                       SoundInterface.h
                       OpenalSoundInterface.h
                       EngineSynth.h
                       grsound.h)
FIND_PACKAGE(PLIB)
IF(PLIB_FOUND AND OPTION_SSGGRAPH)
   SET(_SOURCES ${_SOURCES} PlibSound.cpp PlibSoundInterface.cpp)
   SET(_HEADERS ${_HEADERS} PlibSound.h PlibSoundInterface.h)
   ADD_PLIB_INCLUDEDIR()
ENDIF(PLIB_FOUND AND OPTION_SSGGRAPH)

SET(_OTHER_SOURCES )

ADD_INTERFACE_INCLUDEDIR()
ADD_SDLIB_INCLUDEDIR(portability math tgf tgfclient robottools)

ADD_SDL2_INCLUDEDIR()

ADD_OPENAL_INCLUDEDIR()

IF(COMMAND CMAKE_POLICY)
    CMAKE_POLICY(SET CMP0003 NEW)
ENDIF(COMMAND CMAKE_POLICY)

IF(WIN32)
    # DLL export stuff under Windows (to avoid .def file)
    ADD_DEFINITIONS(-DSNDDEFAULT_DLL)
ENDIF(WIN32)

IF(MSVC)
    # Ignore some run-time libs to avoid link time warnings and sometimes even crashes.
    SET(CMAKE_MODULE_LINKER_FLAGS_DEBUG
        "${CMAKE_MODULE_LINKER_FLAGS_DEBUG} /NODEFAULTLIB:msvcrt.lib /NODEFAULTLIB:libcmtd.lib")
    SET(CMAKE_MODULE_LINKER_FLAGS_RELEASE
        "${CMAKE_MODULE_LINKER_FLAGS_RELEASE} /NODEFAULTLIB:libcmt.lib")
ENDIF(MSVC)

# The engine simulation needs C++17, and real time: optimised in any case, and
# with SSE2 in 32 bits, where the default is the much slower x87.
IF(NOT MSVC)
    SET(_SYNTH_FLAGS "-std=c++17 -O2 -fno-math-errno")
    IF(CMAKE_SIZEOF_VOID_P EQUAL 4)
        SET(_SYNTH_FLAGS "${_SYNTH_FLAGS} -msse2 -mfpmath=sse -mstackrealign")
    ENDIF()
    SET_SOURCE_FILES_PROPERTIES(EngineSynth.cpp PROPERTIES COMPILE_FLAGS "${_SYNTH_FLAGS}")
ELSE()
    SET_SOURCE_FILES_PROPERTIES(EngineSynth.cpp PROPERTIES COMPILE_FLAGS "/std:c++17 /O2")
ENDIF()

# Note: Headers and other source files needed for having them available in IDEs.
SD_ADD_LIBRARY(snddefault MODULE ${_SOURCES} ${_HEADERS} ${_OTHER_SOURCES})

# Might not work with GCC 4.5 or + (non-robot modules crash at 1st reload = after 1 dlclose)
#SET_TARGET_PROPERTIES(snddefault PROPERTIES VERSION ${VERSION} SOVERSION 0.0.0)

ADD_PLIB_LIBRARY(snddefault sl)

ADD_SDL2_LIBRARY(snddefault)

ADD_SDLIB_LIBRARY(snddefault portability tgf tgfclient robottools)

ADD_OPENAL_LIBRARY(snddefault)

IF(WIN32)
    TARGET_LINK_LIBRARIES(snddefault ole32 uuid)
ENDIF(WIN32)

IF(OPENGL_FOUND)
    TARGET_LINK_LIBRARIES(snddefault ${OPENGL_LIBRARY})
ENDIF(OPENGL_FOUND)

SD_INSTALL_FILES(LIB modules/sound TARGETS snddefault)
