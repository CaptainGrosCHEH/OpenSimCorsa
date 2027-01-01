# Run at install time : the texts shown by the menus. Comments, hence copyrights, are not changed :
# only what is between quotes after val= is.
FILE(GLOB _FILES ${DATA_DIR}/data/menu/*.xml ${DATA_DIR}/config/*.xml ${DATA_DIR}/config/raceman/*.xml)

FOREACH(_FILE ${_FILES})
	FILE(READ ${_FILE} _TEXT)
	SET(_BEFORE "${_TEXT}")

	STRING(REPLACE "All people behind Speed Dreams" "The people behind this game" _TEXT "${_TEXT}")
	STRING(REPLACE "Tous les gens derrière Speed Dreams" "Les auteurs du jeu" _TEXT "${_TEXT}")
	STRING(REPLACE " Come and join us!" "" _TEXT "${_TEXT}")
	STRING(REPLACE " ¡Ven y únete a nosotros!" "" _TEXT "${_TEXT}")
	STRING(REPLACE " Apunteu-vos-hi!" "" _TEXT "${_TEXT}")
	STRING(REPLACE " Присоединяйтесь к нам!" "" _TEXT "${_TEXT}")

	# No replays any more
	FOREACH(_LABEL "Replay Quality:" "Calidad de la repetición:" "Qualitat de la repetició:" "Качество повтора:")
		STRING(REPLACE "val=\"${_LABEL}\"" "val=\"\"" _TEXT "${_TEXT}")
	ENDFOREACH()

	SET(_LAST "")
	WHILE(NOT _LAST STREQUAL _TEXT)
		SET(_LAST "${_TEXT}")
		STRING(REGEX REPLACE "(val=\"[^\"<>]*)[lL]'Speed[ -]Dreams" "\\1OpenSimRacing" _TEXT "${_TEXT}")
		STRING(REGEX REPLACE "(val=\"[^\"<>]*)Speed[ -]Dreams" "\\1OpenSimRacing" _TEXT "${_TEXT}")
	ENDWHILE()
	STRING(REPLACE "data/img/sd-logo" "data/img/logo" _TEXT "${_TEXT}")

	IF(NOT _BEFORE STREQUAL _TEXT)
		FILE(WRITE ${_FILE} "${_TEXT}")
	ENDIF()
ENDFOREACH()

# Whose work the game is made of
FILE(READ ${DATA_DIR}/data/credits.xml _TEXT)
STRING(REPLACE "val=\"Development team\"" "val=\"Based on Speed Dreams and TORCS - Speed Dreams team\"" _TEXT "${_TEXT}")
FILE(WRITE ${DATA_DIR}/data/credits.xml "${_TEXT}")

FILE(REMOVE ${DATA_DIR}/data/img/sd-logo.png ${DATA_DIR}/data/img/sd-logo-big.png ${DATA_DIR}/data/icons/icon.xpm)

# Files of what was removed from the game: the robot urbanski, the former graphics engine and its pages
FILE(REMOVE_RECURSE ${DATA_DIR}/drivers/urbanski)
FILE(REMOVE ${DATA_DIR}/data/menu/graphicsconfigmenu.xml ${DATA_DIR}/data/menu/ssggraphinfomenu.xml ${DATA_DIR}/data/menu/osggraphinfomenu.xml
	${DATA_DIR}/data/img/ssggraph-demo.jpg ${DATA_DIR}/data/img/ssggraph-multiscreen.jpg ${DATA_DIR}/data/img/osggraph-demo.jpg ${DATA_DIR}/data/img/osggraph-demo2.jpg)

# Close the holes left in the former menus by the "Graphics" button and the line of the replays
SET(_MENU ${DATA_DIR}/data/menu/optionsmenu.xml)
FILE(READ ${_MENU} _TEXT)
STRING(REPLACE "name=\"y\" val=\"340\"" "name=\"y\" val=\"290\"" _TEXT "${_TEXT}")
FILE(WRITE ${_MENU} "${_TEXT}")

SET(_MENU ${DATA_DIR}/data/menu/simuconfigmenu.xml)
FILE(READ ${_MENU} _TEXT)
FOREACH(_Y 318 319 322 324)
	# The line of the replays goes out of the screen, the one above takes its place
	MATH(EXPR _ABOVE "${_Y} + 30")
	STRING(REPLACE "name=\"y\" val=\"${_Y}\"" "name=\"y\" val=\"-100\"" _TEXT "${_TEXT}")
	STRING(REPLACE "name=\"y\" val=\"${_ABOVE}\"" "name=\"y\" val=\"${_Y}\"" _TEXT "${_TEXT}")
ENDFOREACH()
FILE(WRITE ${_MENU} "${_TEXT}")
