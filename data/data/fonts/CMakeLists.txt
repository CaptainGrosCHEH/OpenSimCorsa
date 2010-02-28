INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB fonts *.glf)

TORCS_INSTALL_FILES(DATA data/fonts FILES ${fonts})
