{ pkgs ? import <nixpkgs> {} }:

pkgs.mkShell {
  # List of packages to be available in the shell environment
  buildInputs = with pkgs; [
    cmake
    gcc-arm-embedded
    picotool
    # Add other packages as needed
  ];
  shellHook = "
  export PICO_SDK_PATH=/home/leon3/pico-sdk
  ";
}