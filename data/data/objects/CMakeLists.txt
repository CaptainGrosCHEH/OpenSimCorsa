INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB objects *.ac)
FILE(GLOB objects *.acc)

SD_INSTALL_FILES(DATA data/objects FILES ${objects})
