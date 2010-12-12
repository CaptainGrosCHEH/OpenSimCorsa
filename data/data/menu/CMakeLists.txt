INCLUDE(../../../cmake/macros.cmake)

FILE(GLOB MENU_FILES *.xml)

SD_INSTALL_FILES(DATA data/menu FILES ${MENU_FILES})
