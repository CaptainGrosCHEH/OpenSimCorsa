install(FILES
chemisay.xml
default.xml
	DESTINATION ${datadir}/drivers/axiom/sc-vieringe-4s
)
add_subdirectory(qualif)
add_subdirectory(race)
