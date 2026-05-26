{
  description = "LLVM libc — full-build, cross-compiled, static";

  inputs.nixpkgs.url = "github:nixos/nixpkgs/master";

  outputs = { self, nixpkgs }:
    let
      lib = nixpkgs.lib;
      buildSystems = [ "aarch64-darwin" "x86_64-darwin" "x86_64-linux" "aarch64-linux" ];
      forEachSystem = lib.genAttrs buildSystems;

      darwinTargets = {
        aarch64-darwin = { triple = "aarch64-apple-darwin"; arch = "arm64"; };
        x86_64-darwin  = { triple = "x86_64-apple-darwin";  arch = "x86_64"; };
      };

      mkLibc = pkgs: targetName: targetCfg:
        let
          llvm = pkgs.llvmPackages_21;
        in
        pkgs.stdenv.mkDerivation {
          pname = "llvm-libc-${targetName}";
          version = "21-dev";
          src = self;

          nativeBuildInputs = [
            pkgs.cmake
            pkgs.ninja
            llvm.clang
            llvm.lld
            (pkgs.python3.withPackages (ps: [ ps.pyyaml ]))
          ];

          cmakeDir = "../runtimes";

          cmakeFlags = [
            "-DLLVM_ENABLE_RUNTIMES=libc"
            "-DLLVM_LIBC_FULL_BUILD=ON"
            "-DCMAKE_C_COMPILER=clang"
            "-DCMAKE_CXX_COMPILER=clang++"
            "-DCMAKE_C_COMPILER_TARGET=${targetCfg.triple}"
            "-DCMAKE_CXX_COMPILER_TARGET=${targetCfg.triple}"
            "-DLIBC_TARGET_TRIPLE=${targetCfg.triple}"
            "-DLLVM_ENABLE_LLD=ON"
            "-DCMAKE_BUILD_TYPE=Release"
            "-DLIBC_CONF_ERRNO_MODE=LIBC_ERRNO_MODE_SHARED"
          ];

          buildFlags = [ "libc" ];

          installPhase = ''
            mkdir -p $out/lib $out/include
            find . -name 'libc.a' -exec cp {} $out/lib/ \;
            find . -name 'libm.a' -exec cp {} $out/lib/ \; 2>/dev/null || true
            find . -name 'crt1.o' -exec cp {} $out/lib/ \; 2>/dev/null || true
            cp -r include/* $out/include/ 2>/dev/null || true
          '';
        };

      mkInit = pkgs: targetName: targetCfg: libc:
        let
          llvm = pkgs.llvmPackages_21;
          clangUnwrapped = llvm.clang-unwrapped;
        in
        pkgs.stdenv.mkDerivation {
          pname = "init-${targetName}";
          version = "0.1";
          src = ./libc/test-harness;

          nativeBuildInputs = [ clangUnwrapped llvm.lld ];

          buildPhase = ''
            ${clangUnwrapped}/bin/clang -target ${targetCfg.triple} \
              -nostdlib -ffreestanding -fno-stack-protector -fuse-ld=lld \
              -Wl,-e,_start \
              -o init init.c ${libc}/lib/libc.a
          '';

          installPhase = ''
            mkdir -p $out/bin
            cp init $out/bin/init-${targetName}
          '';
        };
    in
    {
      packages = forEachSystem (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          libcs = lib.mapAttrs (name: cfg: mkLibc pkgs name cfg) darwinTargets;
          inits = lib.mapAttrs (name: cfg: mkInit pkgs name cfg libcs.${name}) darwinTargets;
        in
        libcs // (lib.mapAttrs' (name: drv: lib.nameValuePair "init-${name}" drv) inits)
        // { default = libcs.aarch64-darwin; }
      );

      apps = lib.genAttrs [ "aarch64-darwin" "x86_64-darwin" ] (system:
        let
          init = self.packages.${system}."init-${system}";
        in
        {
          default = {
            type = "app";
            program = "${init}/bin/init-${system}";
          };
        }
      );

      devShells = forEachSystem (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
          llvm = pkgs.llvmPackages_21;
        in
        {
          default = pkgs.mkShell {
            packages = [
              pkgs.cmake
              pkgs.ninja
              llvm.clang
              llvm.lld
              llvm.llvm
              (pkgs.python3.withPackages (ps: [ ps.pyyaml ]))
            ];

            shellHook = ''
              echo "LLVM libc dev shell — clang $(clang --version | head -1)"
              echo "Configure: cmake -B build -S runtimes -G Ninja -DLLVM_ENABLE_RUNTIMES=libc -DLLVM_LIBC_FULL_BUILD=ON"
            '';
          };
        }
      );
    };
}
