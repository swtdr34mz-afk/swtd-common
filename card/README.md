# The plugin's card

A plugin says itself what it is. D4WN reads it when it looks for plugins and again after an update: a new instrument stands on the
right shelf, in its colours, with the right pitch bend, and D4WN needs no update for it.

## Into a plugin

1. Copy `common/card/swtd-card.json` to the top folder of the plugin's repository and fill it in.
2. The CMakeLists.txt ends with `include(common/tools/standard.cmake)` (most have it already).

That is all. `tools/card.cmake` puts the file into the VST3, `Contents/Resources/swtd-card.json`, on every system.
A plugin gets its card with its next normal update. There is no round over all repositories.

## The file

| Line | What | Needed |
|---|---|---|
| `swtdCard` | `1`, the version of this format | yes |
| `plugin` | the plugin's name, exactly as the DAW shows it (so a copied card is noticed) | yes |
| `shelf` | `SYNTH`, `INSTR`, `DRUM`, `FX`, or a new one: 2 to 8 capitals or digits, D4WN makes a tab for it. An effect stands on FX or on a new one | yes |
| `kind` | `keys` `wind` `brass` `strings` `guitar` `bass` `voice` `drums` `pad` `synth` `modular` `effect` | yes |
| `tile.code` | the big letters on the tile, 1 to 4 | yes |
| `tile.name` | the name under them, up to 24 letters. Longer than 11: a space where the line may break (`TRAUER KLOSS`) | yes |
| `tile.body`, `tile.accent` | the panel's colour and its light, `#rrggbb` | yes |
| `tile.steps` | a drum machine: the colour of the steps in BEAT (else `accent`) | no |
| `pitch` | `mpe` (every note bends for itself), `mpe-switch` (it can, after a switch in the plugin), `bend` (one bend for all), `none` (no pitch bend) | instruments |
| `beat` | `true`: a drum machine that speaks SWTD Link (`SwtdLink.h`), D4WN makes it the BEAT machine | no |
| `tip.text` | what Dawn says about it in D4WN, one line up to 200 letters, English | no |
| `tip.roles` | when she says it: `bass` `pad` `lead` `keys` `brass` `arp` `pluck` `strings` `drone` `drums` `weird` | with `tip` |
| `tip.genres` | `techno` `hiphop` `weird` | no |

New lines may be added later: D4WN leaves alone what it doesn't know. Never rename one or change what it means.

## The check

It runs whenever CMake sets a plugin up, on every system, and needs no job of its own:

- **misspelled** (no JSON, an unknown line or word, a colour that is none, another plugin's name): the build stops and says which line.
- **missing**: a pull request goes red. Not in branches `common/...` (the shared code moves by itself there), in releases and at home,
  there it is only a warning.

By hand: `cmake -DCARD=swtd-card.json -DPLUGIN="MY PLUGIN" -P common/tools/card.cmake`. The check's own test: `tools/card_test.sh`.

## A plugin without a card

D4WN knows the older ones from its own lists. They stay as they are, nothing is added to them any more.
