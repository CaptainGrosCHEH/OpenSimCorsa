include(${CMAKE_SOURCE_DIR}/cmake/macros.cmake)

set(dirs
    67gp-cavallo-123
    67gp-guthrie-eagle
    67gp-kuiper-t81
    67gp-upping-ut19
    ls1-archer-r9
    ls1-cavallo-570s1
    ls1-marisatech-gt4r
    ls1-newcastle-fury
    ls1-taipan-ltsr
    ls1-toro-rgt
    ls1-vulture-v5r
    ls1-vulture-v6r
    ls1-zentek-z7r
    mpa12-murasama
    sc-boxer-96
    sc-cavallo-360
    sc-deckard-conejo
    sc-fmc-gt4
    sc-kanagawa-z35gts
    sc-kongei-kk8s
    sc-lynx-220
    sc-murasama-nsx
    sc-spirit-300
)

set(files
    36GP.xml
    default.xml
    logo.rgb
    LS-GT1.xml
    LS-P1.xml
    LS-P2.xml
    MPA11.xml
    RS.xml
    SRW.xml
    TRB1.xml
)

ROBOT_DATA(
    NAME dandroid
    FILES ${files}
    SUBDIRS ${dirs}
    PATTERNS *.xml
)
