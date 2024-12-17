include(${CMAKE_SOURCE_DIR}/cmake/macros.cmake)

set(dirs)

set(files
    readme.txt
    default.xml
    logo.rgb
)

ROBOT_DATA(
    NAME urbanski
    FILES ${files}
    SUBDIRS ${dirs}
    PATTERNS *.xml
)
