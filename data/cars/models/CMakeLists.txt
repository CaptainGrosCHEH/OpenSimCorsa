INCLUDE(../../../cmake/macros.cmake)

# Official car sets.
ADD_SUBDIRECTORY(36gp-century-r11b)
ADD_SUBDIRECTORY(36gp-ettore-t59)
ADD_SUBDIRECTORY(36gp-milano-12c36)
ADD_SUBDIRECTORY(36gp-milano-tipop3)
ADD_SUBDIRECTORY(36gp-motorunion-typec)
ADD_SUBDIRECTORY(36gp-silber-w25b)
ADD_SUBDIRECTORY(36gp-tridenti-6c34)
ADD_SUBDIRECTORY(36gp-tridenti-v8ri)

ADD_SUBDIRECTORY(trb1-boxer-trbrs)
ADD_SUBDIRECTORY(trb1-cavallo-360rb)
ADD_SUBDIRECTORY(trb1-sector-rb1)
ADD_SUBDIRECTORY(trb1-silber-rblk)
ADD_SUBDIRECTORY(trb1-spirit-rb1lt)
ADD_SUBDIRECTORY(trb1-taipan-rb1)
ADD_SUBDIRECTORY(trb1-vieringe-5rb/)
ADD_SUBDIRECTORY(trb1-zaxxon-rb)

ADD_SUBDIRECTORY(sc-boxer-96)
ADD_SUBDIRECTORY(sc-cavallo-360)
ADD_SUBDIRECTORY(sc-fmc-gt4)
ADD_SUBDIRECTORY(sc-lynx-220)
ADD_SUBDIRECTORY(sc-murasama-nsx)
ADD_SUBDIRECTORY(sc-spirit-300)

ADD_SUBDIRECTORY(ls1-archer-r9)
ADD_SUBDIRECTORY(ls1-newcastle-fury)
ADD_SUBDIRECTORY(ls1-taipan-ltsr)
ADD_SUBDIRECTORY(ls1-toro-rgt)
ADD_SUBDIRECTORY(ls1-vulture-v6r)
ADD_SUBDIRECTORY(ls1-zentek-z7r)

ADD_SUBDIRECTORY(ls2-bavaria-g3gtr)
ADD_SUBDIRECTORY(ls2-boxer-96rsr)
ADD_SUBDIRECTORY(ls2-cavallo-360r)
ADD_SUBDIRECTORY(ls2-condor-c400r)
ADD_SUBDIRECTORY(ls2-morley-r900)
ADD_SUBDIRECTORY(ls2-sprite-gts)
ADD_SUBDIRECTORY(ls2-vortex-gt)
ADD_SUBDIRECTORY(ls2-lynx-xkr)

ADD_SUBDIRECTORY(mp5-fmc)
ADD_SUBDIRECTORY(mp5-fmc-drift)
ADD_SUBDIRECTORY(mp5-fmc-speedy)

ADD_SUBDIRECTORY(rs1-citrus-cs4)
ADD_SUBDIRECTORY(rs1-fmc-centre)
ADD_SUBDIRECTORY(rs1-kenji-08)
ADD_SUBDIRECTORY(rs2-fai-dot)
ADD_SUBDIRECTORY(rs2-lion-2m)

# Work-in-progress car sets.
IF(NOT OPTION_OFFICIAL_ONLY)

	ADD_SUBDIRECTORY(sc-kanagawa-z35gts)

	ADD_SUBDIRECTORY(ls1-cavallo-570s1)
	ADD_SUBDIRECTORY(ls1-marisatech-gt4r)

	ADD_SUBDIRECTORY(gtc-aichi-aidoru)

	ADD_SUBDIRECTORY(mp1-diamond-d25)
	ADD_SUBDIRECTORY(mp1-cavallo-tr06)
	ADD_SUBDIRECTORY(mp1-vicente)

	ADD_SUBDIRECTORY(mpa1-murasama)
	ADD_SUBDIRECTORY(mpa1-hartbill-2002)
	ADD_SUBDIRECTORY(mpa1-ffr)
	ADD_SUBDIRECTORY(mpa1-furia)
	ADD_SUBDIRECTORY(mpa1-team-lynx)

	ADD_SUBDIRECTORY(lp1-lolita-exr57)
	ADD_SUBDIRECTORY(lp1-luxura-lp02)
	ADD_SUBDIRECTORY(lp1-pescy-p60)
	ADD_SUBDIRECTORY(lp1-spire-s101)
	ADD_SUBDIRECTORY(lp1-sprite-p1rs)
	ADD_SUBDIRECTORY(lp1-vieringe-vr8)

	ADD_SUBDIRECTORY(lp2-bravery-brc6)
	ADD_SUBDIRECTORY(lp2-lolita-exr57)
	ADD_SUBDIRECTORY(lp2-spire-s101)

	ADD_SUBDIRECTORY(mp10-agl-kart)
	ADD_SUBDIRECTORY(mp10-sdr-kart125)
	ADD_SUBDIRECTORY(mp10-tuxkart)
	
	ADD_SUBDIRECTORY(lancer09-wr)

	ADD_SUBDIRECTORY(ref-boxer-gt3-rs-2010)

ENDIF()
