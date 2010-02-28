INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB menu *.xml)

TORCS_INSTALL_FILES(DATA data/menu FILES ${menu})
