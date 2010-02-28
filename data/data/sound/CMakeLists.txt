INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB sounds *.wav)

TORCS_INSTALL_FILES(DATA data/sound FILES ${sounds})
