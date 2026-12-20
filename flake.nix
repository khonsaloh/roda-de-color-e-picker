{
  description = "Selector de color y cuentagotas minimalista para X11 en C puro";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      supportedSystems = [ "x86_64-linux" "aarch64-linux" ];
      forAllSystems = nixpkgs.lib.genAttrs supportedSystems;
    in
    {
      packages = forAllSystems (system:
        let
          pkgs = nixpkgs.legacyPackages.${system};
        in
        {
          default = pkgs.stdenv.mkDerivation {
            pname = "rueda_color";
            version = "1.0.0";
            src = ./.;

            buildInputs = [ pkgs.xorg.libX11 ];

            installPhase = ''
              make PREFIX=$out install
            '';

            meta = with pkgs.lib; {
              description = "Selector de color y cuentagotas minimalista para X11 en C puro";
              license = licenses.mit;
              platforms = platforms.linux;
              mainProgram = "rueda_color";
            };
          };
        });
    };
}

