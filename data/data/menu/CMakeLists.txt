INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB menu *.xml)

SD_INSTALL_FILES(DATA data/menu FILES ${menu})
