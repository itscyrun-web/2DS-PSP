# PSP Homebrew Starter Library

This is a curated list of free PSP homebrew projects and demos to investigate for future compatibility testing.

**Important:** 2DS-PSP is not able to run PSP software yet. These entries are recommendations for a future test library, not games bundled in this repository. Check each project's current download page and redistribution terms before downloading or sharing files.

## Starter picks

| Game | What it is | Why it's a useful pick |
|---|---|---|
| Cave Story (PSP homebrew port) | A well-known exploration platform game | A substantial 2D game to use as a future compatibility target |
| Mega Drops | Arcade-style falling-block puzzle game | A smaller, simpler game for early testing |
| Mega Drops 2 | Follow-up puzzle game | Another relatively focused 2D test |
| Ozone | PSP homebrew game | A community-made title listed by PPSSPP as freely downloadable |
| Kosmodrones | PSP homebrew game | A space-themed homebrew project listed by PPSSPP |
| Webfest | PSP homebrew game | Another free homebrew entry listed by PPSSPP |

## Where to learn more

- PPSSPP's official [Demos & homebrew guide](https://www.ppsspp.org/docs/getting-started/how-to-get-demos-and-homebrew/) explains its built-in Homebrew Store and homebrew options.
- PPSSPP also documents [homebrew distribution terms](https://www.ppsspp.org/docs/reference/homebrew-store-distribution/).
- GameBrew maintains a broad [PSP homebrew games list](https://www.gamebrew.org/List_of_PSP_homebrew_games/).

Only use files that are clearly offered for free by their creators or otherwise licensed for your use. This list intentionally does not include commercial PSP game downloads.

## Future 2DS-PSP testing plan

1. Add support for the standard PSP homebrew folder layout: PSP/GAME/<game>/EBOOT.PBP.
2. Display homebrew titles and icons in the launcher.
3. Start with small 2D homebrew tests once a PSP executable loader and CPU interpreter exist.
4. Record which titles boot, render, play audio, and remain playable.

A title appearing in the library does not mean it is compatible yet.
