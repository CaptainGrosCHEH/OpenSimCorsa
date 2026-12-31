# Name, logo and icons of OpenSimRacing, on top of the base data, which come from Speed Dreams
# and are left untouched in their submodule. Authors and licences are kept everywhere.
INSTALL(DIRECTORY data/ DESTINATION ${SD_DATADIR})

INSTALL(CODE "
	SET(DATA_DIR \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${SD_DATADIR}\")
	INCLUDE(\"${CMAKE_CURRENT_SOURCE_DIR}/renommer.cmake\")
")
