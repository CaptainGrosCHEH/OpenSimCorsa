include(${CMAKE_SOURCE_DIR}/cmake/macros.cmake)

set(dirs
    36gp-ettore-t59
    36gp-milano-12c36
    36gp-milano-tipop3
    36gp-motorunion-typec
    36gp-tridenti-6c34
    36gp-tridenti-v8ri
    67gp-cavallo-123
    67gp-guthrie-eagle
    67gp-kuiper-t81
    67gp-murasama-37a
    67gp-upping-ut19
    lp1-karasu-ksp101
    lp1-luxura-lp02
    lp1-pescy-p60
    lp1-sprite-p1rs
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
    ls2-boxer-96rsr
    ls2-cavallo-360r
    ls2-condor-c400r
    ls2-lynx-xkr
    ls2-morley-r900
    ls2-sprite-gts
    ls2-vortex-gt
    mpa11-murasama
    mpa12-deckard
    mpa12-murasama
    mpa12-spirit
    mpa1-ffr
    mpa1-furia
    mpa1-hartbill-2002
    mpa1-murasama
    mpa1-team-lynx
    rs1-kenji-08
    sc-boxer-96
    sc-cavallo-360
    sc-deckard-conejo
    sc-fmc-gt4
    sc-kanagawa-z35gts
    sc-lynx-220
    sc-murasama-nsx
    sc-spirit-300
    trb1-boxer-trbrs
    trb1-cavallo-360rb
    trb1-sector-rb1
    trb1-silber-rblk
    trb1-spirit-rb1lt
    trb1-taipan-rb1
    trb1-zaxxon-rb
)

set(files
    default.xml
    logo.rgb
)

ROBOT_DATA(
    NAME usr
    FILES ${files}
    SUBDIRS ${dirs}
    PATTERNS *.xml
)
