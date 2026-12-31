# Composants et licences

Les adaptations de Ramp et Ducker de Confine et les adaptations du filtre demi-bande de Oversampler.h et des conventions CMake de Contort suivent AGPL-3.0-only (voir LICENSE). Les licences des dépendances restent dans leurs sous-modules. La notice de police figure dans la maquette.

| Component | Version | Licence | Used in |
| --- | --- | --- | --- |
| [JUCE](https://github.com/juce-framework/JUCE) | 9.0.7 (`ae9ad0d7bc5f7a96d11c69b23c1560132aadb99a`) | AGPL-3.0 (dual-licensed; Convect uses the AGPL terms) | `libs/JUCE`, plug-in |
| [VST 3 SDK](https://github.com/steinbergmedia/vst3sdk), bundled with JUCE | 3.8.0 | MIT, Copyright (c) 2025 Steinberg Media Technologies GmbH | VST3 format |
| [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) | `main` at `cacbc07d54a86f35c2c4430ab37cdb57b6b746da` | MIT, Copyright 2019-2020 Paul Walker | CLAP format |
| [clap](https://github.com/free-audio/clap), submodule of clap-juce-extensions | 1.2.10 (`195b42a004144fab0b3cf95e9c067187d15365b7`) | MIT | CLAP format |
| [clap-helpers](https://github.com/free-audio/clap-helpers), submodule of clap-juce-extensions | `a380c978f429103e08afc1d17e9efbf3e3c96ee2` | MIT, Copyright (c) 2021 Alexandre Bique | CLAP format |
| [IBM Plex Sans](https://github.com/IBM/plex) | Fontsource 5.3.1 | OFL-1.1, Copyright IBM Corp., Reserved Font Name "Plex" | `docs/ui/mockup.html` |
| IBM Plex Sans Regular et SemiBold | 2.0.0, copies de Confine | OFL-1.1, Copyright IBM Corp., nom réservé Plex | Police intégrée à la vue JUCE, notice dans ui/fonts/OFL.txt |
| Confound: `.github/workflows/`, `tests/check_spdx.cmake` | `4590911` | AGPL-3.0-only | Mêmes chemins, adaptés |
