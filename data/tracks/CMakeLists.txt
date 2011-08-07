INCLUDE(../../cmake/macros.cmake)

# Official track sets.
ADD_SUBDIRECTORY(dirt)
ADD_SUBDIRECTORY(circuit)
ADD_SUBDIRECTORY(speedway)
ADD_SUBDIRECTORY(road)

# Work-in-progress track sets.
IF(NOT OPTION_OFFICIAL_ONLY)

	ADD_SUBDIRECTORY(gprix)
	ADD_SUBDIRECTORY(development)
	ADD_SUBDIRECTORY(karting)

ENDIF()
