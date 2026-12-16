{ pkgs ? import <nixpkgs> {} }:

with pkgs;

mkShell {
  packages = [
    cmake
    gnumake
    gcc-arm-embedded
    pkg-config
    python3
    uv
    cryptopp
    libusb1
  ];
}
