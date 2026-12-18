#!/bin/sh -e
source $stdenv/setup
mkdir -p $out/bin

cp -R $src $TMP/sbtools
chmod 755 -R $TMP/sbtools
cd $TMP/sbtools
CRYPTOPP_PKG=$(pkg-config --exists libcryptopp && echo libcryptopp || echo libcrypto++)
LIBUSB_CFLAGS=$(pkg-config --cflags libusb-1.0)
CRYPTOPP_CFLAGS=$(pkg-config --cflags "$CRYPTOPP_PKG")
LIBS="$(pkg-config --libs libusb-1.0) $(pkg-config --libs "$CRYPTOPP_PKG")"
$CC -O3 -g -std=c99 -Wall $LIBUSB_CFLAGS -c elftosb.c crc.c elf.c dbparser.c misc.c sb.c sbloader.c
$CXX -O3 -g -Wall $CRYPTOPP_CFLAGS -c crypto.cpp
$CXX -o $out/bin/elftosb elftosb.o crc.o crypto.o elf.o dbparser.o misc.o sb.o $LIBS
$CXX -o $out/bin/sbloader sbloader.o $LIBS
