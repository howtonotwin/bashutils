{ lib, stdenv, pkg-config, bash, libcap }:
stdenv.mkDerivation (finalAttrs: {
  pname = "bashutils";
  version = "0.8.0-unstable-2026-12-26";
  __structuredAttrs = true;

  src = lib.fileset.toSource {
    root    = ./.;
    fileset = lib.fileset.difference
      (lib.fileset.gitTracked ./.)
      (lib.fileset.unions [
        ./.gitignore ./README.md ./flake.lock
        (lib.fileset.fileFilter (file: file.hasExt "nix") ./.)
      ]);
  };
  nativeBuildInputs      = [ pkg-config ];
  buildInputs            = [ bash libcap ];
  enableParallelBuilding = true;
  separateDebugInfo      = true;
  configurePhase         = ''
    runHook preConfigure
    makeFlags+=("PREFIX = ''${out@Q}")
    runHook postConfigure
  '';

  meta = {
    platforms = lib.platforms.linux;
    license   = lib.licensesSpdx."GPL-3.0-or-later";
  };
  passthru.bashLoadables = {
    propagated = [ "${finalAttrs.finalPackage}/lib/bash" ];
    target     = lib.getExe bash;
  };
})
