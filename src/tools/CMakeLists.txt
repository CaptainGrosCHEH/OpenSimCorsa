INCLUDE(../../cmake/macros.cmake)

SD_ADD_SUBDIRECTORY(accc)

# Reads relief files with the ssg library of PLib
FIND_PACKAGE(PLIB)
IF(PLIB_FOUND)
	SD_ADD_SUBDIRECTORY(trackgen)
ELSE()
	MESSAGE(STATUS "PLib not found: skipping trackgen")
ENDIF(PLIB_FOUND)

IF(OPTION_TRACKEDITOR)
	SD_ADD_SUBDIRECTORY(trackeditor)
ENDIF(OPTION_TRACKEDITOR)

# Not needed by the player, hence not delivered
IF(OPTION_EXTRA_TOOLS)
	SD_ADD_SUBDIRECTORY(nfs2ac)
	SD_ADD_SUBDIRECTORY(nfsperf)
	SD_ADD_SUBDIRECTORY(translate)
	SD_ADD_SUBDIRECTORY(menuview)
ENDIF(OPTION_EXTRA_TOOLS)
