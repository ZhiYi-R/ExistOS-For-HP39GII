{ pkgs ? import <nixpkgs> {} }:

with pkgs;

mkShell {
  packages = [
    scons
    gcc-arm-embedded
    pkg-config
    python3
    uv
    cryptopp
    libusb1
  ];
}
