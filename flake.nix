{
  description = "MixNet Hoops: basketball for Logos Basecamp (the view; core/ has the core module)";

  # libp2p comes prebuilt from Logos' own cache; building it takes half an hour.
  nixConfig = {
    extra-substituters = [ "https://cache.nix.logos.co/public" ];
    extra-trusted-public-keys = [ "public:zaDAOkd+E3cQyFm9J7qejQYd9HoLJc1SJvnk68hNWeI=" ];
  };

  inputs = {
    logos-module-builder.url = "github:logos-co/logos-module-builder/0.3.1";
    around_the_world_core.url = "path:./core";
    around_the_world_core.inputs.logos-module-builder.follows = "logos-module-builder";
  };

  outputs = inputs@{ logos-module-builder, ... }:
    logos-module-builder.lib.mkLogosQmlModule {
      src = ./ui;
      configFile = ./ui/metadata.json;
      flakeInputs = inputs;
    };
}
