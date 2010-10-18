INCLUDE(../../../cmake/macros.cmake)

# Official track sets.
ADD_SUBDIRECTORY(aalborg)
ADD_SUBDIRECTORY(brondehach)
ADD_SUBDIRECTORY(chemisay)
ADD_SUBDIRECTORY(Corkscrew)
ADD_SUBDIRECTORY(espie)
ADD_SUBDIRECTORY(forza)
ADD_SUBDIRECTORY(goldstone-sand)
ADD_SUBDIRECTORY(karwada)
ADD_SUBDIRECTORY(migrants)
ADD_SUBDIRECTORY(ruudskogen)

# Work-in-progress track sets.
IF(NOT OPTION_OFFICIAL_ONLY)

	ADD_SUBDIRECTORY(bueno)

ENDIF()