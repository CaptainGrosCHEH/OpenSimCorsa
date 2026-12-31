# Everything here is installed as is in the data folder of the game :
#   cars/categories/<category>.xml, cars/models/<car>/, tracks/<category>/<track>/, config/...
# Adding a car or a track is adding its folder, nothing else has to be changed.
IF(SD_DATADIR)
	SET(_DATADIR ${SD_DATADIR})
ELSE()
	SET(_DATADIR ${CMAKE_INSTALL_DATADIR}/games/speed-dreams-2)
ENDIF()

FOREACH(_DIR cars config drivers tracks)
	IF(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${_DIR})
		INSTALL(DIRECTORY ${_DIR} DESTINATION ${_DATADIR})
	ENDIF()
ENDFOREACH()

# Variants of cars, built from their base car once installed.
INSTALL(CODE "
	SET(VARIANTS_DIR \"${CMAKE_CURRENT_SOURCE_DIR}/variantes\")
	SET(MODELS_DIR \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${_DATADIR}/cars/models\")
	INCLUDE(\"${CMAKE_CURRENT_SOURCE_DIR}/variantes/installer.cmake\")
")
