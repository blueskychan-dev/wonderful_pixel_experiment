{ pkgs ? import <nixpkgs> { } }:

let
  fhs = pkgs.buildFHSEnv {
    name = "wonderful-pixel-fhs";

    targetPkgs = p: with p; [
      bc bison flex gnumake perl python3 openssl openssl.dev elfutils
      ncurses ncurses.dev zlib zlib.dev zstd libxml2 cpio lz4 kmod dtc
      gcc binutils glibc glibc.dev stdenv.cc.cc.lib pkg-config
      git curl wget gnutar gzip xz zip unzip which file rsync ccache
    ];

    profile = ''
      export WONDERFUL_FHS=1
    '';

    runScript = "bash";
  };
in
pkgs.mkShell {
  packages = [ fhs ];
  shellHook = ''
    export WONDERFUL_FHS_CMD=${fhs}/bin/wonderful-pixel-fhs
    if [[ $- == *i* ]]; then
      echo "Wonderful Kernel (Pixel 9 / zumapro) build shell. Run ./run.sh to build."
    fi
  '';
}
