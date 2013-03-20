INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB VERT_FILES *.vert)
FILE(GLOB FRAG_FILES *.frag)

SD_INSTALL_FILES(DATA data/shaders FILES ${VERT_FILES})
SD_INSTALL_FILES(DATA data/shaders FILES ${FRAG_FILES})

