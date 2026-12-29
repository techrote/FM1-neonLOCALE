# FM1-neonLOCALE

An independent development fork of [Aaron Grando's LOCAL](https://github.com/aarongrando/LOCAL) for the M-VAVE FM-1. The intended direction is a cyberpunk take on LOCAL’s playable generative places. No synthesis, timing, storage, updater or firmware identity changes have been made in this import.

## Baseline

- Upstream: LOCAL **1.01**, build **9386**, [v1.01 / 61b0a9545d42](https://github.com/aarongrando/LOCAL/tree/61b0a9545d42b794aa76048407f3703162a6efd1). The `upstream-local-v1.01` tag marks an exact source tree import: 560 files, Git tree `5d8c5dc754a127668ddc8fe682cdf76a522da8ca`. This repository is a source import, not a GitHub fork-network link.
- The supplied `LOCAL-build-9386-source.tar.gz` (SHA-256 `8301d572c9f1019ddd71b8f7f25ff9fa56f3ba159b950426015513575c801003`) also includes 21 browser emulator files not on upstream Git. They are preserved separately under `web/`; see [browser build notes](web/BUILD.txt). This is source, not a deploy of the hosted attic.
- [Upstream README](README.md), [device build recipe](BUILD-REPRODUCIBILITY.txt), [component notices](docs/legal/THIRD-PARTY-NOTICES.md), [firmware license](LICENSE). Nothing here overrides the upstream notices or third-party terms.
- No flash package is published. The checked-in firmware metadata, USB identifiers and recovery behavior are upstream baseline values. Use separately assigned USB identifiers before distributing a forked binary. Back up a test device before doing physical validation.

## First experiment

Replace one place while preserving the original for A/B. Treat scene art, ambience, instrument roles, presets and the conversation model as separate changes. Begin with a grungy maintenance district: deep room tone, traction machinery and a clear silhouette instead of recolouring the entire interface. Keep the player’s notes recognizable in the reply. Use original samples and model inputs. Asset placement, the shared flash bank, autosave recovery and FM-1 audio timing must be verified independently of the browser build.
