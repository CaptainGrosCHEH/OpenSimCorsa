INCLUDE(../../cmake/macros.cmake)

# OpenSimRacing launcher : a separate application, which only writes the settings files
# read by the game, and then runs it.
SET(_TARGET_NAME opensimracing)

SET(_IMGUI imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp
           imgui/imgui_widgets.cpp imgui/imgui_impl_sdl2.cpp imgui/imgui_impl_opengl2.cpp)

SET(_SOURCES main.cpp config.cpp race.cpp pages.cpp settings.cpp wheel.cpp process.cpp content.cpp ${_IMGUI})
SET(_HEADERS launcher.h)

IF(WIN32)
	configure_file(${CMAKE_SOURCE_DIR}/cmake/opensimracing-game.rc.in.cmake
		${CMAKE_CURRENT_BINARY_DIR}/opensimracing.rc)
	SET(_SOURCES ${_SOURCES} ${CMAKE_CURRENT_BINARY_DIR}/opensimracing.rc)
ENDIF(WIN32)

ADD_INTERFACE_INCLUDEDIR()
ADD_SDLIB_INCLUDEDIR(tgf tgfclient tgfdata math portability)
ADD_SDL2_INCLUDEDIR()
ADD_OPENGL_INCLUDEDIR()
ADD_PLIB_INCLUDEDIR()
ADD_MINIZIP_INCLUDEDIR()
ADD_ZLIB_INCLUDEDIR()

IF(WIN32)
	SD_ADD_EXECUTABLE(${_TARGET_NAME} WIN32 ${_SOURCES} ${_HEADERS})
ELSE(WIN32)
	SD_ADD_EXECUTABLE(${_TARGET_NAME} ${_SOURCES} ${_HEADERS})
ENDIF(WIN32)

target_include_directories(${_TARGET_NAME} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/imgui)

ADD_SDLIB_LIBRARY(${_TARGET_NAME} portability tgf tgfclient tgfdata)
ADD_SDL2_LIBRARY(${_TARGET_NAME})
ADD_OPENGL_LIBRARY(${_TARGET_NAME})
ADD_MINIZIP_LIBRARY(${_TARGET_NAME})
ADD_ZLIB_LIBRARY(${_TARGET_NAME})

IF(MINGW)
	TARGET_LINK_LIBRARIES(${_TARGET_NAME} ${MINGW32_LIBRARY} imm32)
ENDIF(MINGW)

SD_INSTALL_FILES(BIN TARGETS ${_TARGET_NAME})
