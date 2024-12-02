include(${CMAKE_SOURCE_DIR}/cmake/macros.cmake)

set(dirs
    36gp-century-r11b
    36gp-ettore-t59
    36gp-milano-12c36
    36gp-milano-tipop3
    36gp-motorunion-typec
    36gp-silber-w25b
    36gp-tridenti-6c34
    36gp-tridenti-v8ri
    67gp-cavallo-123
    67gp-guthrie-eagle
    67gp-kuiper-t81
    67gp-mango-ms7
    67gp-murasama-37a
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
    ls2-bavaria-g3gtr
    ls2-bavaria-nb
    ls2-boxer-96rsr
    ls2-cavallo-360r
    ls2-morley-r900
    ls2-vulture-v6rs2
    mp1-aichi-ej15
    mp1-aichi-tf105
    mp1-bavaria-fw27
    mp1-cavallo-f2005
    mp1-diamond-r25
    mp1-kuala-c24
    mp1-midland-ps05
    mp1-midland-rb1
    mp1-murasama-007
    mp1-sector-mp420
    mpa11-murasama
    mpa12-deckard
    mpa12-murasama
    mpa12-spirit
    mpa1-ffr
    mpa1-furia
    mpa1-hartbill-2002
    mpa1-murasama
    mpa1-team-lynx
    sc-boxer-96
    sc-cavallo-360
    sc-deckard-conejo
    sc-fmc-gt4
    sc-kanagawa-z35gts
    sc-kongei-kk8s
    sc-lynx-220
    sc-murasama-nsx
    sc-spirit-300
    trb1-cavallo-360rb
)

set(files
    default.xml
    logo.rgb
)

ROBOT_DATA(
    NAME shadow
    FILES ${files}
    SUBDIRS ${dirs}
    PATTERNS *.xml
)
