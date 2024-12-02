include(${CMAKE_SOURCE_DIR}/cmake/macros.cmake)

set(dirs
    36gp-ettore-t59
    36gp-milano-12c36
    36gp-silber-w25b
    36gp-tridenti-6c34
    36gp-tridenti-v8ri
    67gp-cavallo-123
    67gp-guthrie-eagle
    67gp-kuiper-t81
    67gp-mango-ms7
    67gp-upping-ut19
    lp1-pescy-p60
    lp1-vieringe-vr8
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
    mp5-fmc
    mp5-fmc-drift
    mp5-fmc-speedy
    ref-sector-p4
    sc-boxer-96
    sc-cavallo-360
    sc-fmc-gt4
    sc-lynx-220
    sc-murasama-nsx
    sc-spirit-300
    srw-boxer-ts
    srw-kanagawa-gtr
    srw-kongei-kk8s
    srw-sector-p4
    stock-deckard-72montecristo
    stock-fmc-71tortilla
    stock-mercurial-71coldfront
    stock-patriot-72bullfighter
    stock-plethora-71rumrunner
    stock-taipan-71chaparral
    trb1-boxer-trbrs
    trb1-cavallo-360rb
    trb1-sector-rb1
    trb1-silber-rblk
    trb1-spirit-rb1lt
    trb1-taipan-rb1
    trb1-vieringe-5rb
    trb1-zaxxon-rb
)

set(files
    readme.txt
    default.xml
    logo.rgb
)

ROBOT_DATA(
    NAME simplix
    FILES ${files}
    SUBDIRS ${dirs}
    PATTERNS *.xml
)
