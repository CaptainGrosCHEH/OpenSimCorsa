Bibliothèques déjà compilées pour Windows 32 bits (mingw-w64, Ubuntu 24.04), utilisées par
`outils/windows.sh` de la branche `launcher`. Les sources sont celles des paquets Ubuntu 24.04 :
OpenSceneGraph 3.6.5, SDL2 2.30.0, SDL2_mixer 2.8.0, SDL2_ttf 2.22.0, OpenAL Soft 1.23.1, PLIB 1.8.5,
curl 8.5.0, ENet 1.3.17, expat 2.6.1, FreeType 2.13.2, GLM 0.9.9.8, libjpeg-turbo 2.1.5, libogg 1.3.5,
libvorbis 1.3.7, libpng 1.6.43, zlib 1.3, cJSON 1.7.17, RHash 1.4.3, utf8proc 2.9.0.
Chacune garde sa propre licence. Pour les recompiler : `ci/build-windows.sh`.

`bibliotheques-64.tar.xz` : les mêmes, mêmes versions, pour Windows 64 bits. Pour les refaire : `outils/bibliotheques-windows.sh` (branche `64bits`).
