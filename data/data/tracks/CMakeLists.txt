INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB tracks *.xml)

TORCS_INSTALL_FILES(DATA data/tracks FILES ${tracks})
