INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB tracks *.xml)

SD_INSTALL_FILES(DATA data/tracks FILES ${tracks})
