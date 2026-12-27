# Nomi dei programmi

## Why
`interpreter`, `compiler`, `verify`, `asm` sono nomi troppo generici per stare in un `PATH`: `asm` e `verify` possono gia' essere altro, e da `compiler` non si capisce di che linguaggio. Da `cartella-lib` cpl2 si usa davvero dal `PATH` e da un collegamento. Cambiare adesso, prima di distribuirlo, non rompe niente a nessuno.

## What Changes
- **BREAKING** I programmi cambiano nome:

| oggi | nuovo |
|---|---|
| `interpreter` | `cpl2` |
| `compiler` | `cpl2-comp` |
| `verify` | `cpl2-verify` |
| `elaborate` | `cpl2-elaborate` |
| `asm` | `cpl2-asm` |

- I vecchi nomi spariscono: niente alias.
- `runtest` resta com'e': prova il progetto, non si distribuisce.
- Testi d'uso, prove, manuali, skill e specifiche usano i nomi nuovi.
- I messaggi tengono il prefisso corto: `verify: 3 proved, 0 refuted`, `elaborate: ...`, `jit: ...`.
- Linguaggio, p-code, opzioni, librerie native e nomi dei sorgenti (`interpreter.cpp`, `parser.c`...) non cambiano.

## Capabilities

### New Capabilities
- `program-names`: come si chiamano i programmi di cpl2, come si trovano fra loro, che cosa resta dei nomi di prima.

### Modified Capabilities
- `jit-compilation`: il compilatore cercato e' `cpl2-comp`.
- `interactive-session`: lo stesso, nel messaggio di `-i`.
- `message-language`: il testo d'uso comincia con il nome nuovo.
- `module-search`: gli scenari con il nome dell'eseguibile.
- `native-build`: il comando, e la prima riga dei file generati.

## Impact
- Codice: `Makefile`, `ricerca.cpp`, `interpreter.cpp`, `verify.cpp`, `elaborate.cpp`, `asm.c`, `parser.c`, `runtest.c`, `.gitignore`.
- Testo: circa 460 comandi `./interpreter`, `./compiler`, `./verify`, `./elaborate`, `./asm` in un centinaio di file fra prove, manuali, specifiche e `AGENTS.md`. Le change archiviate non si toccano.
- Gli script di chi usa cpl2 vanno aggiornati a mano.
