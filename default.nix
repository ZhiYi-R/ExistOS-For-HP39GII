{ pkgs ? import <nixpkgs> {} }:

with pkgs;

stdenv.mkDerivation {
  pname = "existos-for-hp39gii";
  version = "unstable";
  src = ./.;

  nativeBuildInputs = [
    cmake
    gnumake
    pkg-config
    python3
    uv
  ];

  buildInputs = [
    gcc-arm-embedded
    cryptopp
    libusb1
  ];

  configurePhase = ''
    export UV_CACHE_DIR="$TMPDIR/uv-cache"
    export UV_PROJECT_ENVIRONMENT="$TMPDIR/uv-venv"
    cmake -S . -B build -DEXISTOS_ENABLE_USB_CHARGING=OFF
  '';

  buildPhase = ''
    cmake --build build --parallel ''${NIX_BUILD_CORES:-1}
  '';

  checkPhase = ''
    cmake --build build --target reg_verify
    cmake --build build --target check-memory-layout
    cmake --build build --target check-mmu-asm
  '';

  doCheck = true;

  installPhase = ''
    mkdir -p "$out"
    install -m0644 build/Bootloader/OSLoader.sb "$out/OSLoader.sb"
    install -m0644 build/System/ExistOS.sys "$out/ExistOS.sys"
  '';
}
