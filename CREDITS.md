# Credits

SPIRALED by blisterpop (Jimmy Lem): a fork of MONSUN with the Spiral voice from Jimmy's own Max for Live device (2025),
in place of MONSUN's oscillators; MONSUN's sequencer, GROOVE, STORM and HOLD are removed. The Spiral voice was inspired
by the logarithmic spiral on a "Mathematical Curves" page in one of the Wooden Books compendiums. Everything below is MONSUN's.

MONSUN by swtdr34mz. All of its own code (the voice, the sequencer, the screens) is written for this project. All sounds
are synthesized in the firmware: no samples. The concept follows the Dreadbox Typhon
(with its effects by Sinevibes); no code, sound or artwork of theirs is used. The ladder filter follows Antti
Huovilainen's published model.

## Built on

| Project | Author | Licence | Used for |
| --- | --- | --- | --- |
| [fm1-base](https://github.com/charlesvestal/fm1-base) | Charles Vestal | MPL-2.0 | the platform: screen, panel, audio, MIDI, storage, simulator, build tools, the Terminus pixel fonts it carries (SIL OFL 1.1) |
| [felucca-bsp](https://github.com/hugelton/felucca-bsp) | Leo Kuroshita (Hügelton Instruments) and contributors | MPL-2.0 | the hardware layer, update loader, packaging |
| JieLi's AC79 SDK | JieLi Technology | Apache-2.0 | three files in every `.fwsc` package (fetched at build time, never copied here) |
