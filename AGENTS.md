# AGENTS.md

Compiler + interpreter for a new language (`cpl2`). Flat single project: no packages, no CI,
no README, no formatters. Sources at the repo root; code comments, grammar notes and commit
messages are in Italian — keep them that way. Every message a user sees (compiler diagnostics,
runtime errors, usage, `--jit`, `runtest`, `cpl2-asm`) is in **English**; a new message must be too.

The user manuals are in `docs/`, in Italian, one per topic: `tipi`, `parametri`, `classi`, `tui`, `delega`, `thread` (every ```` ```cpl2 ```` block is a whole program, followed by its output),
`generici`, `generatori`, `eventi`, `moduli`, `eccezioni`, `contratti`, `leggi`, `verify`, `elaborazione`, `socket`, `ipc`, `zip`, `os`, `term`, `librerie native` (`docs/<topic> in cpl2.md`; the examples of
the last one are `docs/native/`, run by `native_test.sh`). `docs/traduzione in C++ in cpl2.md` explains how `native auto` works (the steps, pure and mixed bodies, generated code, fingerprint). `docs/esempi di leggi.cpl` is a commented, runnable tour of `pre`/`post`/`assert`/`assume`/invariants/laws/tests and what `verify` does with them (its output at the end). `docs/tipi con with.md` describes `with` types in full (declaration, when the predicate runs, what it sees, `nil`, unions, containers, subtypes, classes, generics, `verify`); `docs/stati nelle classi.md` (named by the project owner) is an introduction to class states: `with`, partial methods and attributes, the state as a type in the class and a predicate in the instance, state subtypes, transitions with the contract arrow. `docs/cpl2 per LLM.md` is a compact, self-contained
syntax reference with examples for language models that must write cpl2 (rules, syntax by topic, library, functions to
copy, typical errors with their real messages): update it too when the syntax, a built-in or one of the quoted messages
changes. To recheck it: every ```` ```cpl2 ```` block is a whole program whose stdout with `./cpl2 -c --jit` is the
` ```output ` block after it (`file=geo.cpl` marks a module to save beside it), and every row of the table in section 15
is a source (`⏎` = newline) whose compile or run must print the quoted message; last done on 2026-12-25. Each manual describes
the language as it runs today, with examples whose outputs were produced by running them, and ends
with a "Cosa non c'è ancora" section. A change that alters documented behaviour, or does an item of
those lists, updates the manual too. To recheck them, run the examples: compile each fenced block,
compare a block followed by `verify` output (`$ ./cpl2-verify ...` or `m:<line>: ...` lines) with what
`./cpl2-verify` prints, and the `? x -- value` comments and "Output" blocks with `./cpl2` (with and
without `-c`); many blocks are fragments continuing an earlier one, schemas (`<istruzioni>`) or
intended errors. Last done on 2026-12-23 (after with-verify: three `verify` summaries, the output of
`esempi di leggi.cpl` and the limits listed for `verify` were stale); before that on 2026-12-19 (after invarianti, const-profondo, risultato-assegnato): all
`verify` outputs and 33 commented blocks matched once three stale points were fixed.

## Constraint: the interpreter runs p-code of every earlier version

**Suspended by default (project owner, 2026-12-26): cpl2 is not distributed yet. For every change that would need compatibility with earlier `.pcd`s or native libraries, ask the
owner explicitly whether it must be kept, before spending a pcode number, a version branch or a test on it.** What exists stays until the owner says otherwise. The rules below apply
when the answer is yes. No free pcode number is left (change recupero-pcode freed 4, now `DELEGATE`, and 75, now `PROMISED`): a `.pcd` holding one of these without an operand is
`<file>: unknown pcode 4: recompile the source`, exit 1. In `test/native_v4/conti.pcd` the one `DIV` was replaced by `IDIV` by hand. The change is archived as `2026-12-26-recupero-pcode`.

A `.pcd` compiled by any earlier compiler, from version `0.0.2` on, **must run** with
`./cpl2 prog.pcd`, without `--jit` and without recompiling, with the behaviour it had
when it was compiled. Rejecting it (`p-code version X, expected Y`) is no longer allowed, and
`--jit` is not the answer: it needs the source, which a user may not have. So, for every change:

- **A change that alters the p-code format** — a different operand of an existing pcode, a pcode
  that changes meaning, a removed pcode, a different header — must bump `PCODE_VERSIONE` in
  `pcodes.h` **and** teach the interpreter to load the previous versions: `loadPcd` accepts a
  table of known versions and translates the old forms at load time (an old operand parsed the old
  way, an old pcode mapped to its new equivalent), so `run()` and the hot paths never see
  versions. `verify` should accept them too, or at least reject them with a clear message.
- **Only adding** new pcodes (as `stati-classi` did with 149-151) or a new `CALL` flag letter
  (`funzioni-pure`: `PURE` 152 and `P`) needs no bump: old p-code never contains them and runs
  unchanged. If in doubt whether a change alters the format, it does: bump.
- The design of the change must say how each earlier version is loaded, and the change must
  **test** it: keep a `.pcd` compiled with the previous version (written by the old compiler, not
  regenerated) among the fixtures and check that the new interpreter runs it with the same output.
  `runtest` runs such a kept `.pcd` from `test/pcd_vecchi/` (with its `.out`, never recompiled:
  see "Tests"); put the new one there.
- **Compiled native libraries follow the same rule** (change librerie-native): a `.so`/`.dll` of version 1 (hand-written bodies
  only) must keep working; those of versions 2-6 (`native auto` of an earlier compiler) are refused (owner's decisions, 2026-12-31: changes thread-insieme and start-max-veloce). Never change the structs of `cpl2_native.h`; additions bump the
  version and `libreriaCarica` keeps accepting the earlier ones. `test/native_v1/` holds a library's sources with
  the header and generated files of version 1: never regenerate them, add a `native_v<n>` for a new version.
- The only exception was `0.0.1` -> `0.0.2` (change formato-call), done while cpl2 was unpublished:
  `0.0.1` p-code is still rejected and must be recompiled (`--jit` does it when the `.cpl` is
  there). An old `fib.pcd` failing that way is this exception, not a bug.

## Build

```sh
make                # -> cpl2, cpl2-comp, cpl2-asm, runtest, cpl2-verify, cpl2-elaborate   + lib/*.pcd   (no clean/test target)
```

- `cpl2` = `c++ -g -O2 -pthread -Izlib interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib/libzcpl2.a` (needs C++; `rete.cpp` is the network code, see "`socket`" and "`ipc`"; `archivio.cpp` the zip
  archives, see "`zip`"; `sistema.cpp` files, directories and launched programs, see "`os`"; `terminale.cpp` the full screen terminal, see "`term`"; `make` builds `zlib/libzcpl2.a` from the sources in `zlib/`, zlib 1.4 and minizip, **never edited**: `zlib/LEGGIMI.txt` says where they come from)
- `cpl2-comp` = `cc parser.c`
- `cpl2-asm` = `cc asm.c`
- `runtest` = `cc runtest.c` (the test runner, see "Tests")
- `cpl2-verify` = `c++ -g -O2 verify.cpp` (the contract verifier, see "`verify`"; needs `z3` only to run)
- `cpl2-elaborate` = `c++ -std=c++17 -g -O2 elaborate.cpp` (`-?` and `=?` through an assistant, see "Questions")
- **Names** (change nomi-dei-programmi, 2026-12-27; they were `interpreter`, `compiler`, `verify`, `elaborate`, `asm`: no aliases, owner's decision; archived changes keep the old ones). "The interpreter", "the compiler", `verify` and
  `elaborate` in this file and in the manuals are the tools `cpl2`, `cpl2-comp`, `cpl2-verify`, `cpl2-elaborate`; the source files keep their names. In C++ the names are only in `ricerca.cpp` (`INTERPRETE`, `COMPILATORE`, `VERIFICATORE`), in C in `runtest.c`.
  Messages keep the short prefixes (`verify: 3 proved...`, `elaborate:`, `jit:`), only `usage:` has the command. `raccordoApri` accepts the first line `// Generated by "compiler --native` too: files generated before must stay rewritable. The rule of `cpl2` in the
  Makefile must keep its recipe, or `make` would build it from `cpl2.c`. Spec: `openspec/specs/program-names` (plus requirements in `jit-compilation`, `interactive-session`,
  `message-language`, `module-search`, `native-build`); the change is archived as `2026-12-27-nomi-dei-programmi` with one open task, the check on Windows.
- `lemon` must be installed; **any version will do.** The project pins no lemon version and never
  will — regenerate with whatever `lemon` is installed. Differences in the generated template
  boilerplate are not a problem: a newer lemon rewrites ~300 unrelated lines of `cpl2.c` and that's
  expected. Never hand-edit or hand-reconcile `cpl2.c` to make the diff smaller; commit the output
  as-is. The only hard requirement is that the generated parser still builds and parses the grammar
  with no conflicts (lemon exits 0 — currently true).
- `cpl2.c` **and** `cpl2.h` **and** `cpl2.out` are all generated from `cpl2.gram`; only `cpl2.c` has a
  Makefile rule. `cpl2.c`/`cpl2.h` are committed — regenerate and commit them whenever you touch the
  grammar.

## Compiler — sources in argv, one `.pcd` per source

```sh
./cpl2-comp fib.cpl primo.cpl    # cpl2 sources -> fib.pcd, primo.pcd
./cpl2-comp < fib.cpl > fib.pcd  # no args: still reads stdin, still writes stdout
./cpl2-asm fib.pcd               # binary p-code -> readable text (inspect only)
./cpl2-asm fib                   # name with no dot: tries fib, then fib.pcd
./cpl2-asm < fib.pcd             # same, reading the p-code from stdin
```

- With file arguments the compiler writes **nothing on stdout**: each source produces its own p-code
  next to itself, extension replaced by `.pcd` (`fib.cpl` -> `fib.pcd`, `test/a.cpl` ->
  `test/a.pcd`, no extension -> append `.pcd`). With no arguments it keeps the old stdin/stdout
  behaviour, so the `< fib.cpl > fib.pcd` pipeline is unchanged.
- **Input path resolution** (`openSource()` in `parser.c`): the typed path is tried first and wins
  if it opens. Only when it fails **because it doesn't exist** (`ENOENT`) *and* the **base name**
  carries no dot is `".cpl"` appended as a fallback (`fib` -> `fib.cpl`, `dir.d/x` -> `dir.d/x.cpl`
  — the dot in the directory is not an extension). A name that already has an extension is never
  rewritten (`sorg.txt` tries `sorg.txt` and nothing else, not `sorg.txt.cpl` nor `sorg.cpl`), and
  a failure other than "absent" (permissions) is **not** a fallback: `fib` unreadable reports `fib`,
  never silently compiles `fib.cpl`.
- The **resolved** path — not the typed one — is what `srcFile` and `pcodePath()` receive, so
  `./cpl2-comp fib` resolving to `fib.cpl` gives diagnostics prefixed `fib.cpl:` and still writes
  `fib.pcd` (same stem, so the output name never changes). The `cannot open source: ...`
  diagnostic has no prefix and names every path that was actually tried, i.e. both `fib` and
  `fib.cpl` only when the fallback ran (`cannot open source: fib, fib.cpl: <reason>`); an
  unwritable `.pcd` is `<source>: cannot open p-code: <reason>`.
- **Compiler exit code == error count**, summed over every source given, including sources
  that couldn't be opened or whose `.pcd` couldn't be written (those are reported and skipped, the
  run continues). Scanner errors (`unterminated string`, `malformed number`, `malformed date
  literal`) count too; notes and hints never do. **Exception: `--repl`** (for the
  interactive session; the other options, `--native` and `--build`, write the C++ glue and build the library: see "Native libraries"): exit 0 = compiled, 1 = errors, 2 = the input ended inside an
  open block or bracket (`erroreSintassi` at end of file with `nBlocchi`/`nPar` > 0 and no earlier
  error: nothing printed, nothing counted). The p-code is the same with or without it.
- Diagnostics are in **English** and go to **stderr**. One about a point of the source has the form
  `<source>:<line>:<column>: <message>` (`<line>:<column>: ` in stdin mode; the column starts at 1
  and counts UTF-8 characters), followed — when the point is on the line being read — by the line
  as `N | <text>` and a `^` under the column (tabs of the prefix are copied, so it stays aligned).
  They are no longer baked into the `.pcd`, so the file only ever holds p-code. A failed compile
  ends it with `PCODEEND <n>` (`n` = errors, so `loadPcd` reports `<file> has errors!`) when the
  parse reaches the end of the source, otherwise without `PCODEEND`.
- All diagnostics go through `diag()` (no position) or `diagPos()` + `mostraRiga()` in `parser.c`;
  the p-code destination is the global `emit_out` in `emit.c`. Positions: the scanner records the
  start byte of each token (`scannerStatus::inizio`, counted from `base`, the real line start);
  `passaToken()` copies line and byte into `parserState` (`tokRiga`/`tokByte`; the end of line is
  the byte after the text without `\r\n`, end of file the same on the last line read) together with
  the current line text, the last two tokens and the position of the last `DATE_CONST`/`THIS`
  (their diagnostics come from grammar actions, i.e. at the reduction, one token later).
- **Syntax errors**: the `%syntax_error` action calls `erroreSintassi()`, which prints
  `syntax error: unexpected <found>, expected <list>`. The found token is described in words
  (`'='`, `end of line`, `end of file`, `reserved word 'class'`, `name 'x'`, `number 12`,
  `string "ab"`, `date literal #...#`). The expected tokens come from a simulation on lemon's
  tables (`atteso()`: shift/reduce through `yy_find_shift_action`, `yy_find_reduce_action`,
  `yyRuleInfoLhs`/`yyRuleInfoNRhs`, no actions run) starting from a copy of the parser stack taken
  by `passaToken()` **before** the token — the stack at `%syntax_error` time has already done the
  default reductions. The block compiles only if lemon defines `YY_MIN_SHIFTREDUCE`,
  `YY_MIN_REDUCE`, `YY_ACCEPT_ACTION` and `YYNRULE_WITH_ACTION` (`ATTESI_DISPONIBILI`); otherwise
  the message stops at the found token. The list is summarized by category (`an expression`,
  `a type`, `a name`: `nucleoEspr`/`membriEspr`, `nucleoTipo`/`membriTipo`), in fixed order, at
  most six entries then `, ...`. Each token's text is in `testiToken[]` in `parser.c`: **a new
  token must get a row there**, otherwise it prints as `token <n>`.
- Notes after a syntax error: the scanner keeps a **stack of open brackets** (`scannerStatus::par`,
  it replaced the `nPar` counter): the end of line is suspended while it is non-empty, a closing
  bracket with an empty stack changes nothing (it used to switch the end of line off for the rest
  of the file), a closing bracket of the wrong kind pops and is remembered until the end of the
  statement (`note: '(' opened here is closed by ']'`); the innermost open one gives `note: '('
  opened here is still open`. A **stack of blocks** (`tracciaBlocchi()`: the first token of a
  statement — `if`, `for`, `while`, `switch`, `try`, `func`, `proc`, `class`, a class body's
  `with`, closed by `end`; `repeat` closed by `until`; `abstract` in the same statement closes it)
  is used only for `note: 'if' opened here has no matching 'end'` on an error at end of file. Then
  at most one `hint:` line: `use ':=' to assign`, `'<word>' is a reserved word and cannot be used
  as a name`, `a declaration needs a type, e.g. var any <name> := ...`. Inside lemon's
  three-token silence window after an error nothing is printed. The grammar has no `error` rule,
  but lemon (with no error symbol) drops the offending token and goes on, so later errors are
  reported and counted too: a source with two `var int x = 3` lines prints two errors and exits 2.
- A last line without its newline is compiled like the others (`leggiRigaSorgente` adds the newline; until 2026-12-24 it
  was silently dropped). Fixture: `test/ultima_riga.cpl`, which must keep having no final newline.
- **`??`** (change stampa-senza-a-capo) prints like `?` without the newline: `TOK_STAMPACONT`, recognized only at the start
  of a statement like `=?` (elsewhere two `?`, the type `any`), emits `PRINT_CONT n` (166, not in `pcodejump[]`, no
  version bump); it flushes like `?` does with `endl`. Wherever `P_PRINT` is handled (`traduci.c`, `misto.c`, `verify.cpp`)
  `P_PRINT_CONT` is beside it. In a C string write `"'?\?'"`: `??'` is a trigraph. In the interactive session the prompt
  follows the text on the same line. Fixture: `test/stampa_cont.cpl`. Spec:
  `openspec/specs/print-statement`; the change is archived as `2026-12-24-stampa-senza-a-capo`.
- **Line continuation** (change continuazione-riga): `\` at the end of a line, followed only by blanks and
  comments closed on that line (`restoVuoto` in `parser.c`), removes that line's `EOL`; anywhere else outside strings
  and comments it is `'\' must be at the end of the line` (counted, skipped). It cancels one end of line only: a blank or
  comment line after it closes the statement. The scanner sets `scannerStatus::continua`, `parse()` skips the `EOL` and
  the next line's `LINE`, so the p-code is that of the statement written on one line and a runtime error reports its first
  line (inside brackets every line keeps its own `LINE`, and `\` changes nothing). With `--repl` an input ending after `\`
  is incomplete (exit 2). `\` is now a separator: a name can no longer contain it. `analizza` in `elaborate.cpp` follows the
  same rule. No p-code change. Fixtures: `test/continuazione.cpl`, cases in `repl_test.sh`, `elaborate_test.sh`. Spec:
  `openspec/specs/line-continuation`; the change is archived as `2026-12-24-continuazione-riga`.
- The emit functions don't write straight to `emit_out`: they append to an in-memory buffer that
  `parse()` writes out with `emit_flush()` at the end of each source. `emit_pos()` and
  `emit_rotate(from,mid)` let a grammar action move already-emitted p-code (the array
  comprehension uses it). Anything that writes to `emit_out` directly would land out of order.
- `.pcd` header is `#cpl2` + the p-code version, `#cpl20.0.5` (`0.0.2` from change formato-call,
  `0.0.3` from change const-profondo, `0.0.4` from change write-a-capo, `0.0.5` from change import-con-punti). The version
  is one macro, `PCODE_VERSIONE` in `pcodes.h`, used by `parse()` (`emit_ver`), `loadPcd`, `verify`
  and `--jit`: change it there only. A first line starting with `#cpl2` but naming another version
  is `<file>: p-code version 0.0.1, expected 0.0.5` (interpreter: exit 1, `import failed` for a
  module; `verify`: `verify: <file>: ...`, exit 2); any other first line is `<file>: not a compiled
  cpl2 file` (interpreter) / `is not cpl2 p-code` (`verify`). **Rule from 0.0.2 on: whoever changes the p-code format bumps
  `PCODE_VERSIONE` and the interpreter must keep running the earlier versions** — see "Constraint:
  the interpreter runs p-code of every earlier version" at the top. The only exception was
  0.0.1 -> 0.0.2, done while cpl2 was unpublished: 0.0.1 p-code is rejected (`--jit` recompiles it).
  Spec: `openspec/specs/pcode-format` (plus a requirement in `jit-compilation`); the change is
  archived as `2026-12-13-formato-call`. **Known versions** (change const-profondo, the first bump
  under the rule): `loadPcd` accepts `#cpl20.0.2` too (`v002`) and loads its `CONST`/`STORE_INIT`
  with `profondo=false` (the shallow const of 0.0.2), so `run()` sees no versions; `verify` accepts
  both; up to `0.0.3` (`v003`) `LOADX Write` is loaded as `pcodeLoadXWrite003` (see "`Write` and its newline"). `--jit` expects the current header, so it recompiles a 0.0.2 that has its `.cpl`. A future
  bump adds its version to that check and translates what changed.
- File format: one p-code per line, first char = `pcode + 31`, rest of line = operand (int or
  string). Note `P_PLUS` (1) encodes as a leading space.
- Last line must be `PCODEEND 0`, otherwise `loadPcd` prints `<file> has errors!` and runs nothing.
- `emit_asm` is hardcoded to `0` in `parse()`; `./cpl2-asm` is the only way to get readable p-code.

## `cpl2-asm` is a checker, not a pipeline stage

`asm.c` is only there to eyeball a `.pcd`: `./cpl2-asm fib.pcd` prints the readable listing. It takes
**at most one path** and reads from it instead of stdin; with no argument (or the lone `-`) the old
`./cpl2-asm < fib.pcd` pipeline still works, and the listing goes to stdout in both modes — `cpl2-asm` never
writes a file. It declares no options, so `./cpl2-asm -b fib.pcd` reports `-b` as unknown on stderr and
exits 1; `--` ends option recognition, so `./cpl2-asm -- -file.pcd` reads the file named `-file.pcd`. A
path it cannot open is reported on stderr and exits 1, naming the path **as typed**. As a second
chance — like the interpreter's D2 rule, but as a fallback and not a derivation — when the typed
path doesn't exist (ENOENT only) and its base name carries no dot, `cpl2-asm` retries the same path with
`.pcd` appended; the dot is looked for **in the base name only**, so `dir.d/x` still tries
`dir.d/x.pcd`. An existing typed path always wins: `./cpl2-asm x` reads `x`, never `x.pcd`.
It still contains the reverse pass (readable ->
binary, keyed off the first line) and that round trip is byte-exact today, but nothing needs it — the
interpreter reads the binary `.pcd` the compiler just wrote, so don't build anything on top of it.
The conversion exit codes are unchanged from the stdin-only days: 2 = binary -> listing, 1 = listing
-> binary, 0 = input that is neither.

## Running a program — one path, plus options

`./cpl2 [options] <path> [arguments]`: **options go before the path**; everything after it, `-c` and `--` included, belongs to
the program (`param`, change modulo-param). Options have a long and a short spelling: `--bench`/`-b` (misura), `--help`/`-h` (uso), `--gc`/`-g`
(report GC), `--check`/`-c` (all the checks: types, contracts, tests), `--typecheck` and `--contracts` (long only, one kind each), `--jit` (only the long
spelling: recompile stale sources, see below), `--no-native` (long only: ignore the native libraries), `--interactive`/`-i` (the session, see below), `--laws`/`-l`
(run the program's `test` statements, with the contracts, see "Laws and tests"; not with `-b` or `-i`). `-b` e `-c` si possono
combinare (`./cpl2 -b -c fib.pcd` misura con tipi e contratti controllati, senza i test; lo stesso con `-i`).

**Checks** (change opzioni-check): **without options nothing is checked**, neither types nor contracts (owner's decision, 2026-12-26); `-c` checks everything. Contracts are `pre`, `post` (inherited too), `assert`, `assume`,
`invariant`, `state`, class states. Wherever this file says that a contract is checked, it means with `--contracts`, `-l` or `-c`; errors of operations, built-in arguments and the rules at `ENDCLASS` are always there. The compiler emits
`CHECK` (180, no operand, no version bump) before every piece of contract and every `old` save; the piece ends at its `PRE`, `POST`, `ASSERT`, `ASSUME`, `INVARIANT`, `STATE`, `STATE_PRE`, `GUARD`, `CLASS_INVARIANT`, `POSTS`, or at the `POP` after
`VAR_STORE old.x`. `sistemaControlli` (end of `loadPcd`) removes the mark when contracts are on, the whole piece when they are off, so `run()` never sees it; `STATE_PRE` stays, turned off (`protetto` needs it), and in the cpl2 body of a `native` the
piece is jumped over, because `numeraCorpo` counts the pcodes. **A new contract pcode needs a `CHECK` before it and a row in `sistemaControlli`.** A `.pcd` without `CHECK` (compiled earlier) always checks its contracts. `verify` drops `CHECK` in
`leggiPcd`; `hashIstr` and `pcodeLeggi` skip it, so fingerprints and libraries of before stay good. A body translated to C++ always checks types and contracts. Callgrind, `fib(23)` with a `pre` and a `post`: 136.814.988 -> 91.005.455 without
options (88.581.947 without contracts written), 164.920.972 with `-c` as before. Tests: `make && ./check_test.sh [<interpreter>]`, `test/pcd_vecchi/contratti_0_0_4.pcd`. Spec: `openspec/specs/runtime-checks` (plus requirements in
`interpreter-cli`, `pcode-format`, `assert-statement`, `assume-statement`, `state-statement`, `inherited-contracts`, `test-suite`);
the change is archived as `2026-12-26-opzioni-check`.

```sh
./cpl2-comp mio.cpl     # writes mio.pcd next to the source
./cpl2 mio.pcd          # single run; the .pcd can be omitted: ./cpl2 mio
./cpl2 -b mio.pcd       # nanobench loop instead of a single run — ~30-60s for fib(34)
./cpl2 --bench mio.pcd  # same thing, long spelling
./cpl2 -c mio.pcd       # esegue controllando tutto: tipi, contratti, test
./cpl2 --help           # usage on stdout, exit 0
```

`--help` and `-h` print the usage — the same text as the error path, the options included — on
**stdout** and exit **0**, running and measuring nothing. They win over the path, so
`./cpl2 -h mio.pcd` prints the help and ignores `mio.pcd`; they don't win over a malformed
line, so `./cpl2 -h -z mio.pcd` still reports `-z` as unknown. Usage printed because of an
error stays on **stderr** with exit **1**.

Neither running nor benchmarking your own file requires editing `main()` any more. `main()`
derives the path once with `pcodePathFor()` and passes it to one of:

```cpp
runModule("mio.pcd");  // single run: sys::caricaModulo(nomeModulo(fn), fn)
benchPcd("mio.pcd");   // nanobench loop around eseguiELibera() = runModule() + unloadModules()
```

`runModule()` loads the main program **from that path, as is**, through
`sys::caricaModulo(name, path)` — the same routine an `import` reaches after the cache, the
native modules and `modulePathFor()` in `sys::loadModule(name)`. So the main program is never
looked up by name: `./cpl2 time.pcd` runs the file, not the native module `time`.
(`runPcd()` still exists but nothing calls it.) The main program's module name —
the prefix of runtime errors, what `thismodule` prints, its key in the module cache — is
`nomeModulo(fn)`: the base name without the part from the last dot (`dir/prog.pcd` -> `prog`,
`pp.pc` -> `pp`). Native modules are looked up first and cached apart
(`sys::nativi`), so `import time` in `time.pcd` gives the native module.

**Full module names** (change identita-moduli): a module's identity, `prg->nome`, `moduleObj::getName()` and its key in
`sys::modules` are its **full name**: the path from the main program's directory, with dots (`geo/base.pcd` is `geo.base` also
for `geo/api`, which writes `import base`). `sys::prefisso` goes with `sys::currentDir` (`guardiaCartella` sets and restores
both); `loadModule` looks for the written name among the natives, then for `prefisso`+name. Imports only go down into
subdirectories, so the full name always exists. `import failed: <name>` and the errors of `from` keep the written name.
`Save` writes full names; `Retrieve` looks from `sys::dirProgramma` (cache, natives, file), then falls back on the one loaded
module ending with `.`+name (files written before), else `module dati is ambiguous: a.dati, b.dati`. `verify`:
`Modulo::nomeQ`/`prefisso`, the same rule; an import of the main program is `principale`. Before, the key was the name as
written: two `util` in two directories were one module, one file imported with two names ran twice. The p-code is
unchanged, so old `.pcd`s in those cases behave differently: an exception to the rule on earlier p-code, accepted by the
project owner on 2026-12-24. Tests: `make && ./moduli_test.sh` (`test/moduli/`: `runtest` does not copy subdirectories). Spec:
`openspec/specs/interpreter-modules` (plus requirements in `native-modules`, `value-serialization`, `contract-verifier`); the change is
archived as `2026-12-24-identita-moduli`.

`caricaModulo` checks the cache **first** (before `--jit`): a name already cached returns that
module, never reads, recompiles or re-runs the file, and is never overwritten — overwriting left
the old module locked and unreachable (that was the `-t` leak). So running the same file twice
needs the cache emptied in between: every `-b` iteration and every run of `-t` goes through
`eseguiELibera()` (`runModule` + `theSys.unloadModules()`, which frees main program, imported and
native modules alike), and each run starts with an empty cache, imports included.

A name with no extension gets `.pcd` appended, and the dot is looked for **in the base name
only**, so `dir.d/x` stays `dir.d/x.pcd`. A name that already has an extension is used verbatim:
`./cpl2 fib.cpl` tries to load `fib.cpl` and says it is not compiled p-code, and
`./cpl2 y.txt` reports `cannot open p-code file: y.txt`.

Options are recognized before the path, long (`--bench`, `--help`) or short (`-b`, `-h`),
and `--` ends option recognition so the next argument is the path. An argument starting with `-`
that is not the lone `-` is an **option**, not a path: an unrecognized one is reported as unknown
on stderr and nothing runs — that includes `-bench`, the old single-dash spelling that no longer
exists (`./cpl2 -bench mio.pcd` is an error now). `./cpl2 -b -- mio.pcd` measures
`mio.pcd`. A path that really starts with `-` needs `./` (`./cpl2 ./-b`) or the `--`
terminator.

A file that can't be opened, isn't compiled p-code, or has compile errors prints the reason on
stderr and exits 1 without running anything. The same holds with the benchmark flag: `benchPcd()`
first loads the file once with `pcodeProgram::loadPcd` (outside the measure, without running it)
and returns 1 if that fails, so an unloadable file prints its diagnostic **once**, no nanobench
table, exit 1; a loadable one is measured and exits 0. `main()` does
**not** print the GC report by default: it is behind `--gc`/`-g` (`if (gcOpzione) { ... }`, just
before `return rc`), and without that option the standard output is only the program's. With `--gc`
it is printed afterwards in both modes, so `> out.txt` then captures the program output, the
nanobench table *and* that report.

**`--interactive`/`-i`** (change repl) opens an interactive session: `./cpl2 -i` on an empty
module named `stdin`, `./cpl2 -i prog.pcd` after running `prog` in `prog`'s module (also when
`prog` stopped on a runtime error: the module is cached before it runs; a file that doesn't load is
exit 1, no session). Zero or one path, then the program's arguments; `-i -b` is `-i and -b cannot be combined` + usage, exit 1;
it combines with `-c`, `--jit`, `--gc`. `sessione()` reads stdin a line at a time into a **piece**
and after every line runs `cpl2-comp --repl < pezzo.cpl > pezzo.pcd` in a temporary directory
(`jitCompilaPezzo` in `jit.cpp`, the compiler found like `--jit`'s, checked before anything runs:
`jit: compiler not found: ...`, exit 1): 2 = read another line, 1 = drop the piece (the compiler
already printed `<line>:<col>:` diagnostics), 0 = `eseguiPezzo`: a new `pcodeProgram` with `nome`/
`modulo` of the session module, run through `eseguiProgramma` — the **same** noinline function
`caricaModulo` uses, because a second `interp::run()` call site made gcc stop inlining `run` into
`procObj::call` (+1% `Ir` on `fib(22)`, measured). Runtime errors go through `riportaErrore`
(shared with `main`, resets `thePosizioneErrore`); the piece's effects before the error stay. Piece
programs live in `theProgrammiSessione` until the end (funcs/classes point to them) and are released
before `releaseSysObjs`. No echo (print with `?`), language rules unchanged (`name already in
context`), lines count from 1 in each piece, `import` relative to the program's directory (or `.`),
prompts `cpl2> `/`...> ` on stdout only when stdin is a terminal (`isatty`/`_isatty`), so
`./cpl2 -i < script.cpl` prints only the program's output; end of input ends the session with
0 (a pending incomplete piece is compiled without `--repl` to print its error). No line editing: use
`rlwrap`. **Leaving** (change repl-uscita): `:quit` exits with 0. A line read with an empty piece
whose first non-blank character is `:` is a **session command**, never compiled (`unknown session
command: :x` for anything else); a line continuing a piece always goes to the compiler (inside an
open bracket a line may start with `:`). On a terminal the session first prints `cpl2 interactive
session: type :quit or Ctrl-D to exit` on **stderr** (`Ctrl-Z` on Windows). Ctrl-C: `sessione()`
installs a SIGINT handler (`sigaction` without `SA_RESTART`, restored at the end, so runs without
`-i` are untouched) that knows the phase (`theFaseSessione`): while reading it sets `theInterrotto`
(the read fails with `EINTR`: `cin.clear()`, `clearerr(stdin)`) and the piece is dropped, back to
`cpl2> `; while compiling `std::system` ignores SIGINT and the killed compiler makes
`jitCompilaPezzo` return -2 (same drop); while a piece runs the handler removes the session files
with `unlink`/`rmdir` (paths prepared in `theFileSessione`) and `_exit(130)`. On Windows the handler
runs in another thread and always cleans up and exits with 130. Names from earlier pieces compile to `LOAD`/`STORE` by name, and a class only blocks
(`CLASSUSE`) the module names of its own piece. `repl_test.sh` (in the repository, committed in
`c8c0c73`) tests it: `make && ./repl_test.sh`.

**`--jit`** recompiles, before loading, every `.pcd` whose `.cpl` beside it is **strictly newer**
(equal dates: no compilation), whose `.pcd` is missing or whose first line is not the current
header (another p-code version: `jitPrepara` gets the expected header and reads the line only when
the dates would not recompile; without a `.cpl` nothing is compiled and the load reports the
version) — the main program and every module an
`import` loads from a file (native modules such as `time` are never looked up). The main program
may then be named `fib`, `fib.pcd` or `fib.cpl` (all run `fib.pcd`); another extension is used
verbatim and has no source. The compiler is `cpl2-comp` (`cpl2-comp.exe` on Windows) **in the
directory of the interpreter**, the real executable (`ricerca::programma`, see "Module search"). Its own diagnostics reach stderr; a successful compilation prints nothing. Messages
(stderr, exit 1, nothing run): `cannot open p-code file: manca.pcd (nor manca.cpl)`, `jit:
compiler not found: <dir>/cpl2-comp`, `jit: compilation of fib.cpl failed` (for a module
the import then fails as usual: `p:1: import failed: q1`). Each path is checked once per process
(`theJitVerificati`, never emptied by `unloadModules`), and with `-b` the main program is prepared
before `benchPcd`, so compilation is never measured. Without `--jit` nothing changes: a stale
`.pcd` runs as is and `fib.cpl` is not accepted.

Open work, see `todo.md`. Design notes (comments only, not fixtures, never run by `runtest`): `verify.cpl` (what `verify`
does not check yet compared with the interpreter and `-c`, with examples and priorities),
`typedhole.cpl` and `stati.cpl` (object states/typestate: decisions and open questions; the
`with` in a class is implemented, see "Class states"), `purefunctions.cpl` (pure functions and effects: `pure` is implemented, see "Pure
functions"; `reads`/`modifies` are done, see "`reads` and `modifies`"; ghost functions are an idea; its `-?` hole for
`euclidea` was filled on 2026-12-20: the hole turned into `--?`, the developed block closed by
`--? end` (the convention of these "vibe" holes), the body `result := math.Hypot(x.x - y.x, x.y -
y.y)` (the file imports `math`; a first version used Newton's square root), `euclidea` is `pure`; then
tests with 5 points (`punto(x, y)`, a pure helper building a `point`; `test euclidea for each [p1 ...
p5]` plus six exact distances): `./cpl2 -c -l purefunctions` gives `test: 7 passed, 0
failed`). Plain `./cpl2` is **not** a smoke test: with no arguments and with the benchmark flag and no path it prints usage on stderr and exits 1
without running or measuring anything.

Il check di tipo (`STORE`/`STOREX`/`VAR_STORE`, parametri, `result`) e' **spento di default** e si
accende solo con `--typecheck`/`-c`: senza l'opzione un'assegnazione incompatibile non viene
rifiutata. I rami di rifiuto stanno in fondo a `test/type_check.cpl` dentro `try`/`catch`, e
`runtest` passa `--check` ai test completi (modalita' rigorosa); i casi manuali rimasti in
`test/type_check_err.cpl` richiedono `-c` nella riga.

**An unassigned `result`** (change risultato-assegnato): with `-c`, a func reaching `ENDFUNC` with
`result` still `nil` is checked as `result := nil` (`funcVars::controllaFineFunc`, a virtual of `obj`
in `cplobject.h`, `noinline`/`cold`, called from the `p_endfunc` jump of `run()` and from
`pcodeEndFunc::exec` only `if (tipocheckOpzione)`): with a result type that rejects nil it is `result:
value nil is not compatible with type int!` on the line of the `end` (methods, generic instantiations
and implementations of abstracts too); an exit by exception is not checked. No p-code change: it is a
type check like the others (decided by the project owner, 2026-12-19), so an old `.pcd` run with `-c`
gets it too. Callgrind: `fib(22)` 54.858.512 -> 55.031.674 `Ir` without `-c` (~3 per call: the flag
test), 65.119.061 -> 66.553.078 with `-c` (~25 per call: the virtual call); method loop 490.506.453 ->
490.866.466. `verify`: `risultatoAllaFine()` gives the obligation `type of result` (result not nil) at
the end of a func unit whose result is a modelled `T!` (not a type parameter's `T!`, nor an abstract);
a resolved call, and a call of a value of an abstract's type, gives a non-nil result when the declared
type excludes nil (also `T!` of a type parameter, by axiom; a `T!` parameter of a type parameter is
non-nil at entry). Fixtures: end of `test/type_check.cpl`, `test/verifica/risultato_assegnato.cpl`
(`risultato_non_nil.cpl` now refutes `unRamo`; both run in `controesempi.cpl`). Spec:
`openspec/specs/type-checking` (plus a requirement in `contract-verifier`); the change is archived as
`2026-12-19-risultato-assegnato`.

**Reading a `T!` before it has a value** (change uso-prima-assegnazione; for every `.pcd`, owner's decision, 2026-12-27): with `-c`, reading a variable, a `@` parameter or an attribute whose type excludes nil while it is still nil is `i: used before being assigned` (`i = nil` is a read, `@i` is not), and a `T!` attribute must
have a value after `Init`, before the invariants (`C: attribute a has no value`; also `Retrieve`), except inside a class `with`, where only the read is checked. No new pcode. `armaLetture` swaps the entries of `pcodejump[]` of the five read pcodes (`interp::codiciLoad`) when types are checked, so without `-c` nothing is tested:
**a new pcode that reads a variable goes in `codiciLoad`**. `classObj::senzaNil` (`calcolaSenzaNil`, at `ENDCLASS`) lists the attributes to check in `attributiAssegnati`. `native auto` checks always (`primaDiLeggere` in `traduci.c` and `misto.c`, `membro`/`oggStep`/`oggLocal` in `oggetti.cpp`).
**`verify`**: obligations `use of x` (`usoDi`, at every read) and `value of C.x` (`valoriAllaFine` at the end of `Init`, `valoriCostruzione` for a class without its own). A `T!` slot that had a value never becomes nil again (`rifatto`, used wherever a variable is forgotten: **a new place that forgets a variable must use it, not `nuovoVar`**); `certoAssegnato` is the syntactic
rule for what `Init` surely assigns, through `inherited` too; outside the construction every `T!` attribute not inside a `with` is non-nil (`proved assuming attributes`), also without an initial value. Callgrind without `-c`: `fib(18)` 10.113.641 -> 10.110.666, method loop 63.063.219 -> 63.304.695; with `-c` 12.105.597 -> 12.315.685, 72.465.933 -> 74.687.532.
Random programs against a Python model: `uso_prima_casuali.py <first seed> <count> <dir> <interpreter> [<verify>|-] [nativo]` (60 of them in `verify_test.sh`, 12 translated in `native_test.sh`). Not done: `result` read before being assigned, an element of a container, module variables read by a function (`not proved` unless initialized). Fixtures: `test/uso_prima.cpl`,
`test/uso_prima_err.cpl`, `test/verifica/uso_prima.cpl` (+ `_q`, `_modulo`). Manuals: `docs/tipi in cpl2.md` 3, `docs/classi in cpl2.md` 1.2, `docs/verify in cpl2.md` 3, 5.1. Spec: `type-checking`, `contract-verifier`, `native-translation`, `value-serialization`; the change is archived as `2026-12-27-uso-prima-assegnazione`.

**Runtime errors** are C++ exceptions and are reported **once**, by `main`: one line on
**stderr**, `<module>:<line>: <message>` (`<module>: <message>` when the p-code has no `LINE`),
then exit **1** (also with `--bench`); stdout keeps only what the program printed. Throw sites
must **not** print (no `cout << err` before a `throw`). The position is recorded by the
innermost `interp::run()` the exception crosses (`try` around `ciclo()`, the `noinline` loop:
a `try` inside the loop made `fib(32)` ~2.5% slower), in `thePosizioneErrore` (first one wins):
`prg`+`pc` of the failing instruction, line = first `LINE` going back from `pc`, module =
`pcodeProgram::nome` (set by `sys::loadModule`). So an error in a body reports the line in the
body, a parameter-binding error (incompatible value, unknown or repeated parameter, too many) the
line of the call (the call guard has already restored the caller's `pc`), an error **inside a
default expression** the line of the default and the declaring module (`valutaDefault` runs it in
a nested `run()` on the declaring `prg`, like a body), an error after a call returns the caller's
line — that is why `currentSourceLine` is not used. The compiler emits a line's `LINE` **after
passing its first token** to lemon (`parse()` in `parser.c`): a rule ending with `EOL` is reduced
only when lemon sees the next line's first token, so its p-code (`IF_FALSE` of `if`/`elseif`/
`while`/`with`, `FOR_TEST`, `CATCH`) lands under its own line; lines without tokens emit no `LINE`.
A condition that is not a bool is `the condition is not a bool: <value>` for every construct
(`condizioneNonBool`, out of line).

Debug switches in `interpreter.cpp`:
- `#define PRINT_PCODE_EXECUTION` — per-instruction `pc / sp / obj` trace. Start here.
- `#define RUN_WITH_SWITCH` — misnamed. When defined, `run()` uses a computed-goto fast path for
  17 hot pcodes (`pcodejump[]`) and falls back to virtual `pcode::exec` via `default_pcode` for
  everything else; when undefined it's a plain `prg[pc].exec()` loop. The duplicated dispatch is
  deliberate, don't "simplify" it away.

## Wiring

- `parser.c` is the compiler's single translation unit: it `#include`s `pcodes.c`, then `emit.c`,
  then the lemon-generated `cpl2.c`. `cpl2.h` holds only `TOK_*` codes; the hand-written lexer in
  `parser.c` (`getTokenCodeFromString`) assigns them.
- Grammar actions in `cpl2.gram` emit p-code directly through `emit()/emit_i()/emit_s()` in
  `emit.c`. `emit.c` and `pcodes.c` are shared with the interpreter. The `for each` loop head is
  emitted by `foreachTesta()` in `parser.c`, shared by the statement and both comprehensions.
- `interpreter.cpp` `#include`s `gc.h` (plain mark & sweep, no generations; the collect
  threshold `GC_MIN_OBJS` is in `gccommon.h`) and `pcodes.h`/`pcodes.c`. `gc.cpp` is an old
  variant that nothing includes any more. `nanobench.h` is vendored.
- Contexts (`contextObj`: modules, proc/func/method frames, classes, instances, builtins) are
  **positional**: two private vectors `valori`/`tipi` (value and declared type per position)
  plus a **layout** (`struct layout`: `posizioni` map interned name -> position, and `nomi`).
  A context uses its own layout (`proprio`), which grows at the tail in order of entry
  (declaration, `IMPORT` symbol, inherited class member); positions never move, so
  keep indices, never pointers into the vectors. Subclasses go through the API (`posizioneDi`,
  `aggiungi`, `slot`/`setSlot`, `storeSlot`, `dichiaraSlot`, `tipoSlot`, `nomeSlot`,
  `dimensione`, `svuota`, `prepara`). A parameter context holds only parameters, so position j
  is parameter j. A generic container's `print()` lists declared names in position order; an instance prints
  only `<instance of <module>.<Class>>`, never its members (change stampa-istanza).
- **Frames are pre-sized on a shared layout.** `makeProcOrFunc`, while skipping the body,
  builds the function's layout (parameters, then the names of the body's `VAR`/`VAR_STORE` in
  text order — `pcodeVarStore` reports `P_VAR`, both codes are checked) and stores it in the
  `procObj` as a `shared_ptr<layout>`, copied by `methObj`/`methFuncObj`/`unbound*`.
  `procObj::call` does `vars->prepara(layout)`: every slot exists from the start with the
  sentinel **`theUninit`** (not `nil`), and `initParms` declares parameter j by position.
  An undeclared slot is **invisible**: `posizioneDi` ignores it, so lookup by name goes on to
  the `superlevel`, `isLocal` is false and a second `var` is still `name already in context`
  — observable behaviour is unchanged (no hoisting). A name not in the shared layout
  (hand-written p-code) makes the frame switch to a private copy (`layoutModificabile`).
  The frame keeps a raw `const layout*`: fine while no frame outlives its call; closures will
  need a `shared_ptr` there. Modules still use their own layout.
- **Call frames live in a LIFO stack per type** (`pilaFrame<T>`: `thePilaProcVars`,
  `thePilaFuncVars`, `thePilaMethVars`, `thePilaMethFuncVars`), **outside the GC cycle**: a
  frame is created (and locked, once) the first time a call reaches that depth for that type,
  and reused by every later call at that depth; `mkVars()` takes it, `rilascia()` empties it
  and gives it back. `procObj::call` holds a `guardiaChiamata` (RAII) that restores
  `pc`/`prg`/`context`/`stop` and releases the frame on return **and on exceptions**. Idle
  frames are empty, so they keep nothing alive; `releaseSysObjs` unlocks them all
  (`liberaTutti`) so `--gc` lists no locked frame. There are no frame recyclers and no frame
  `reclaim` any more. **This relies on no object holding a frame after its call** (no
  closures, no func/proc/class declared inside a body): closures will have to copy the frame
  or take it out of the stack.
- **`int` is a signed 64-bit integer** (change interi-64-bit): `intObj::value` is `int64_t`,
  `-9223372036854775808..9223372036854775807`; there is no other integer type. **No wrap-around**
  (change interi-senza-trabocco): `+ - *` between ints (`__builtin_*_overflow`), unary minus of
  `INT_MIN` and `INT_MIN / -1`, `div -1` are the runtime error `integer overflow`
  (`erroreTrabocco`, `noreturn`/`noinline`/`cold`, in `basetypes.cpp`); `INT_MIN mod -1` is `0`.
  `FOR_NEXT` uses `plus`, so a `for` up to the maximum stops with `integer overflow` after its last
  turn (reported on the `end` line, where `FOR_NEXT` is). Measured: `fib(22)` +1.565 `Ir` (start-up
  only), an arithmetic loop +2 `Ir` per turn of ~7 operations, same wall-clock time. `INT_CONST` is
  read with `strtoll`; `loadPcd` rejects an operand that is not a decimal integer fitting 64 bits
  (`intConstValida`: `<file> has errors!`). The pcode's own `int` operand is only for the trace.
  **Literals** are checked by the compiler on the text (`letteraleIntero` in `parser.c`):
  beyond `9223372036854775807` it is `integer constant out of range: <literal>` (counted), except
  `9223372036854775808` as the operand of unary minus, which compiles to `INT_CONST
  -9223372036854775808` with no `UMINUS`: `emitIntConst` leaves it **pending**
  (`parserState::intMinPendente`, buffer range, position), `emitMenoUnario` (action of `fact ::=
  MINUS fact`) rewrites it with `emit_tronca` when it is the last pcode emitted, and `passaToken`
  reports a pending one still there after the `Parse` call of a later token (lemon reduces `fact
  ::= INT_CONST` as a shift-reduce, at the literal's own call: hence the token counter `nToken`).
  So `-(9223372036854775808)` is accepted, `0 - 9223372036854775808` is not. `case_const` checks
  in its own action (`emitCaseIntConst`, the minus is in the rule). A dedicated rule `fact ::= MINUS
  INT_CONST` was tried: 32 reduce/reduce conflicts. Built-in `int` parameters are `int64_t` (`BI_CTIPO_bi_int`/`bi_notint`) and each body
  checks the range it needs **before** narrowing or computing (`indiceValido(int64_t)`, `Chr`,
  `MakeDate*` check month/day before `dateValidaYmd(int...)`, `Insert`/`Remove`; date/instant shifts
  go through `spostamentoAmmesso` with `LIM_GIORNI`/`LIM_MESI`/`LIM_ANNI`, because
  `days*MS_GIORNO` would overflow `long long`; `clocktime` `Add*` reduce modulo the day first).
  Found with a temporary `-Wconversion` build: re-run it (`c++ -fsyntax-only -Wconversion
  interpreter.cpp`, look for `int64_t` to `int`) when adding a built-in with an `int` parameter.
  Measured: `sizeof(intObj)` 24 bytes before and after (the `int` already took 8 bytes of
  alignment), `fib(22)` 56.109.879 -> 56.196.819 `Ir` (+0.15%), an arithmetic loop +0.22%, same
  wall-clock time. On x86 before Ice Lake 64-bit `idiv` is slower: not measured. A float operand
  converts the int to `double`, which rounds beyond 2^53 (`9007199254740993 * 1.0` is
  `9007199254740992.0`). Fixtures: `test/int64.cpl`, `test/int_overflow.cpl`,
  `test/int_overflow_err.cpl`.
- **Integers are created only with `nuovoInt(v)`** (`basetypes.h`, `always_inline`, `int64_t`): values
  from `INT_PICCOLO_MIN` to `INT_PICCOLO_MAX` (-1..20) come from the table `theInteriPiccoli`,
  filled once at start-up (static init in `basetypes.cpp`, before anything that may call
  `nuovoInt`) and released in `releaseSysObjs`; any other value from `theIntRecycler`, then
  `new intObj`. So an `intObj` is **immutable and shared**: never write `value` of an existing one
  (only `nuovoInt` does, on an object fresh from the recycler). The only `new intObj` left are the
  table itself, `theIntSonda` and the C++ references of `-t`. Anything locked at exit that
  `releaseSysObjs` forgets makes `main` print the GC report on stdout even without `--gc`.
- Parameter binding and `result :=` skip `adattaTipo` when the declared type cannot change any
  value: `makeProcOrFunc` computes `tipoAdattabile(tipo)` (does it adapt `theIntSonda`?) per
  parameter (`procParm::adattabili`) and for a func's result (`funcObj::risultatoAdattabile`,
  copied into the frame). `checkTipo` is inline (only tests `tipocheckOpzione`) and calls the
  out-of-line `checkTipoLento`.
- **Instances use their class's layout** (`prepara(c->layoutProprio())` in the `instanceObj`
  constructor): same positions in every instance of a class — own members in body order, then
  inherited ones in base order, as `expandBaseClasses` appends them — and no per-instance map.
  Members are still **materialized lazily**: a slot is `theUninit` until the first read or
  write, then `loadDirect`/`storeDirect` fill it from the class slot at the **same position**
  (methods bound as `methObj`/`methFuncObj`), with one name lookup only. Accesses by position
  check the vector bounds (`estendiAlLayout`) in case a class layout grew after an instance was
  created — impossible from source (a class body can't see its own name). This is what makes
  the `LOADX`/`STOREX` inline cache below hit across instances.
- **Special methods `Init`, `Slice`, `Storeslice`, `Eq`** (change metodi-speciali; `Eq`: change uguaglianza-istanze; `Clone`: see "`Clone`" below): `C(args)` creates
  the instance and calls `Init` with the arguments (also by name, through
  `classObj::callPerNome`), and its value is the instance; `c[i]` on an instance calls
  `c.Slice(i)`, `c[i] := v` calls `c.Storeslice(i, v)`. At `ENDCLASS`, after
  `expandBaseClasses()` (so inherited members count), `checkMetodiSpeciali()` requires `Init` to
  be a proc, `Slice` a func with exactly one parameter, `Storeslice` a proc with exactly two
  (`class <m>.C: Init must be a proc`, ...) and stores their positions in
  `classObj::posInit`/`posSlice`/`posStoreslice` (-1 when absent): construction and indexing
  never look the name up. `legaMetodo()` binds the method to the instance **without
  materializing** the slot; an explicit `c.Init(2)` goes through
  `LOADX` like any method. Without `Init`, `C()` works as before and `C(1)`/`C(x:=1)` fail with
  `class <m>.C: without Init the constructor takes no parameters` (it used to ignore the argument
  and leave the stack unbalanced, ending in an assertion). Without the method, indexing fails with
  `class <m>.C: Slice not defined` / `Storeslice not defined`. `obj::slice`/`storeslice` get no
  interpreter, so `instanceObj` uses `interpCorrente` and pushes method and arguments on its
  stack; this needs `pcodeSlice`/`pcodeStoreSlice` to keep container and arguments **on** the
  stack during the call (`pcodeSlice` used to pop the index first). Multiple indexes: see
  "Multiple indexes" below (a tuple still works as one index, `m[|i,j|]`). Fixtures:
  `test/metodi_speciali.cpl`, `test/metodi_speciali_err.cpl`.
  **`Eq`** (change uguaglianza-istanze): `a = b` with an instance on the left calls `a.Eq(b)`
  (`instanceObj::eq`, like `instanceObj::slice`), `a <> b` is `not` that (`obj::ne`'s default);
  without `Eq` it is identity, never an error. `checkMetodiSpeciali()` stores `classObj::posEq`
  (`class <m>.C: Eq must be a func with one parameter`, `Eq cannot be generic`); a non-bool result is
  `Eq: the result is not a bool: <v>`. `Eq` need not be pure (owner's decision): like accessors and
  `Slice`, the implicit call is not checked in a pure context. The left operand decides (`1 = p` is
  still `int op = with a non int`); `nil` on either side never calls `Eq`. `pcodeEq`/`pcodeNe` now
  keep **both operands on the stack** while `eq`/`ne` runs (the method is pushed above them), then
  pop: +1 `Ir` per `=` (a loop of `i = 7`), `fib(22)` and the method loop unchanged. `verify`: an
  `EQ`/`NE` whose left operand is opaque and not of a base genre (`Val::di` not `#...`) calls
  `effetti()`; a left operand of a module class (`di` a class name) makes the `operand` obligation
  hold (tag 3 compares with anything). No p-code change: an old `.pcd` comparing instances no longer
  stops with `eq not implemented`. Not done: reflected `1 = p`, instances as dict keys, `<` between
  instances. Fixtures: `test/metodi_speciali.cpl`, `test/leggi.cpl` (law `separa`),
  `test/verifica/uguaglianza_istanze.cpl`. Spec: `class-special-methods`, `comparison-operators`,
  `contract-verifier`; the change is archived as `2026-12-19-uguaglianza-istanze`. Decided by the
  project owner (2026-12-19): the name `Eq`, identity without it, `Eq` not necessarily pure.
- **`Clone`** (change clonazione): `a.Clone()`, `d.Clone()`, `t.Clone()` (built-in methods of
  `array`/`dict`/`tuple`, pure) and `o.Clone()` give a **deep copy**. `copiaProfonda` (after
  `instanceObj::storeslice`) keeps `fatte` (original -> copy: a value reached twice is copied once, a
  cycle closes on the copy) and `bloccate` (`lockgc_ptr` of every copy until the end, also on an error:
  a copy is not reachable until it is inside its container; the GC is not paused, a written `Clone` may
  allocate a lot). Containers keep `marchio`, are never frozen (a copy of a `const` is modifiable) and
  are filled without `elemento()` (same mark); an array is walked by index and a dict's entries are
  copied first, because a written `Clone` may change the original. Anything that is not a container or
  an instance is shared. An instance: with the special method `Clone` (`classObj::posClone`,
  `checkMetodiSpeciali`: `Clone must be a func with no parameters`, `Clone cannot be generic`; a
  wrongly shaped member also fails in an old `.pcd`, accepted by the project owner) the deep copy calls
  it like `instanceObj::eq` and requires an instance of the class or a derived one (`Clone: the result
  is not an instance of m.C`); a direct `o.Clone()` is a plain method call. Without it,
  `instanceObj::load` (after accessors, `cloneDiDefault`) returns a `metodoLegato` on the built-in
  `instance.Clone` (`NATIVE_METHODS(instance)`, prints `<func any instance.Clone() -- built-in>`), whose
  `copiaDiDefault` builds an instance on the class layout and copies the materialized slots whose class
  slot is not a method/template/state, without `Init` or initializers, then
  `invariantiValgono(copy, "Clone")`. A bare `Clone()` in a method does not reach the default (use
  `this.Clone()`); `v.Dict` of an instance does not list it, of an array/dict/tuple it does. No p-code
  change. Callgrind: `fib(22)`, method loop, `o.x :=` loop +~4.300 `Ir` (start-up only). `verify`:
  opaque (`LOADX` + `CALL`). Fixtures: `test/clonazione.cpl`, `test/clonazione_err.cpl`. Manuals:
  `docs/classi in cpl2.md` 1.5, `docs/tipi in cpl2.md` 5, `docs/moduli in cpl2.md`. Spec:
  `openspec/specs/class-special-methods` (plus a requirement each in `array-methods`, `dict-methods`,
  `tuple-methods`, `constant-variables`); the change is archived as `2026-12-19-clonazione`.
- **`LoadAttr`, `StoreAttr`, `AttrType`** (change attributi-per-nome): `o.LoadAttr(n)` is `o.x`, `o.StoreAttr(n, v)` is `o.x := v`, `o.AttrType(n)` the declared type (`nil` for `any`; of an accessor, `get_x`'s result, else `set_x`'s parameter), the name
  decided at run time. Built-ins of `NATIVE_METHODS(instance)`, returned by `instanceObj::metodoDiIstanza` (it was `cloneDiDefault`) only where a name was not a member: other accesses pay nothing. They go through the virtual `load`/`store`, plus what the pcodes `LOADX`/`STOREX` add (`controllaLocale`, `lettoNil`): **a new
  check in those pcodes goes in `leggiPerNome`/`scriviPerNome` too.** `StoreAttr` always checks the type (owner's decision, 2026-12-29): `adattaPerNome` does it before `store`, with `tipocheckOpzione` on only there, following accessors and delegates; never a new `storeSlot` call site. Names are looked up with
  `StringIntern::cerca`, which adds nothing. No class may declare them, accessors included (`controllaNomeIstanza` in `parser.c`, not in a `builtin module`); no compatibility with earlier `.pcd`s. `ipc` cannot reach them. `StoreAttr` is not pure. `verify`: with a known name `attributoPerNome` runs `LOADX`/`STOREX` in place of the
  call, so obligations and precision are the same; else `pre of instance.StoreAttr` is `not proved`, every attribute of every object is forgotten, module variables stay; in a method the unknown attribute is the `Voce` `this.?`, covered only by `modifies this`. An `any` receiver is unknown code. Callgrind: start-up only
  (+4k `Ir`); a `StoreAttr` ~2.700 `Ir` against ~900 of a loop turn with `o.x :=`. Random programs written with the dot, a constant name and an unknown name: `attributi_casuali.py <first seed> <count> <dir> <interpreter> <verify>` (60 of them in `verify_test.sh`; it finds a `verify` broken on purpose). Not done: a fallback value, classes and
  modules. Fixtures: `test/attributi_per_nome.cpl`, `test/attributi_per_nome_err.cpl`, `test/verifica/attributi_per_nome.cpl`. Manuals: `docs/classi in cpl2.md` 1.9, `docs/verify in cpl2.md` 5.4. Spec: `attribute-by-name` (plus requirements in `pure-functions`, `contract-verifier`); the change is archived as `2026-12-29-attributi-per-nome`.
- **`Done` and `Call`** (change done-e-call), two special methods. `i(args)` on an instance is `i.Call(args)` (func or proc; `class m.C: Call not
  defined` without it; pure when `Call` is); an instance with a fitting `Call` is a **value** of a signature type (`firmaType::contieneValore`), but `C` is
  not a subtype of it, so a marked `array[C]` is not an `array[(int: int)]`. `proc Done()` runs when the instance is released: `registraDone` puts every
  constructed instance (also by `Clone` and `Retrieve`, not when `Init` fails) of a class with `Done` (`classObj::posDone`) in `theConDone`; after marking, the GC (`setDopoMarcatura` in
  `gc.h`, `scegliDone`) moves the unreachable ones to `theDoneInAttesa` and keeps them alive; their `Done` runs at the next `LINE`, because `armaDone` swaps `pcodejump[P_LINE]`
  with the label `p_line_done`: **`run()` tests nothing, and code without `Done` pays nothing.** The body runs once (`instanceObj::doneFatto`, set before it; `methObjDone`
  for `o.Done()`), without checking invariants. An error in an automatic one is `m:4: Done of m.C: <message>` on stderr, exit code unchanged. `eseguiDoneFinali` (end of `main`, before the modules are released, also
  after an error; each `-b` turn) runs the remaining ones; not after Ctrl-C. `Done cannot be inside a with` is a compile error. An old `.pcd` whose class has another member named `Done`/`Call`
  fails at `ENDCLASS` (accepted by the project owner, as for `Clone`). `corpoDiretto` in `oggetti.cpp` never calls `Done` directly. `verify`: `istanzaChiamata` turns `i(args)` into the `LOADX Call` it stands
  for (`call of C` refuted without it); `effettiDone`, at **every** `LINE`, after every call that may run code and at loop heads and `try`, forgets what the
  `Done`s of the modules read may modify (`effettiDeiDone`: 0 nothing, 1 variables, 2 everything, also when a module cannot be read or `Retrieve` is used). **A new pcode that modifies an object needs a case in `registraContenuto`.** `o.Done()` is never resolved. Callgrind: `fib(20)` 22.339.003 -> 22.339.786,
  method loop 35.099.108 -> 35.100.871 (start-up only), +2 `Ir` per construction. Random programs, run by an interpreter that collects at every allocation: `done_casuali.py <first seed> <count> <dir> <interpreter>` (60 of them in `verify_test.sh`; with `effettiDeiDone` always 0 it finds 15 wrong out of
  100). Fixtures: `test/done.cpl`, `test/call.cpl`, `test/done_err.cpl`, `test/verifica/done_call.cpl`, `dichiarazioni/c36`-`c39`. Manuals: `docs/classi in cpl2.md` 1.5, `docs/verify in cpl2.md` 5.4. Spec:
  `openspec/specs/instance-release` (plus requirements in `class-special-methods`, `type-checking`, `pure-functions`, `contract-verifier`); the change is archived as `2026-12-25-done-e-call`.
- **Multiple indexes** (change indici-multipli): in an expression `r[e1, ..., en]` (n >= 2) and
  `r[e1, ..., en] := v` (`ref ::= ref LSQ indice COMMA indice_list RSQ`, `aexpr ::= ... ASSIGN expr`,
  `indice ::= expr | kwt`; zero lemon conflicts) emit `MULTISLICE n` / `MULTISTORESLICE n` (160/161,
  not in `pcodejump[]`). They replaced the expression rules `ref LSQ kwt COMMA targ_list RSQ` and `ref
  LSQ expr COMMA targ_list RSQ`, which emitted `GENERIC_INST n`: a name is a type or a variable, so the
  value decides. `pcodeMultiSlice`: a `templateObj`/`templateLegato` (and a `classObj`/`procObj`, for
  the old `is not generic` messages) goes to `istanziaInPila` (the body of `GENERIC_INST`, shared);
  anything else `obj::multislice(idx)`. The value decides, not the name: `var any g := vector` then
  `g[int, 10]` instantiates, the same line indexes when `g` holds an array (example in `docs/generici
  in cpl2.md` section 5, added 2026-12-20). The indices are **copied** into a `vector` (the stack may grow
  during a method call) and stay on the stack until the end. `obj::multislice`/`multistoreslice`
  (`cplobject.h`, defined in `interpreter.cpp`) are the chain of `slice`/`storeslice` (intermediate
  values held by a `lockgc_ptr`: a `Slice` may return a fresh object); `instanceObj` overrides them
  with `Multislice(i...)`/`Multistoreslice(v, i...)` (the value first, so indices may be variadic),
  called like `instanceObj::slice`; `classObj::posMultislice`/`posMultistoreslice` from
  `checkMetodiSpeciali` (`Multislice must be a func`, `Multistoreslice must be a proc with at least two
  parameters`, `cannot be generic`), else `class m.C: Multislice not defined`. Types are unchanged
  (`btype`/`nomtipo` with `targ_list`, `GENERIC_INST`), so in an expression a computed value argument
  works (`vector[int, n+1]()`), in a type it does not; `int|str`/`T!` after the comma in an expression
  need an alias (they used to parse there as `targ`). No `PCODE_VERSIONE` bump: old `.pcd` keep
  `GENERIC_INST` (`pcd_vecchi/generici_0_0_2.pcd`). `verify`: `MULTISLICE` shares the `GENERIC_INST`
  case of `passo()` and `valutaTipi` (a module generic: resolved instantiations, value parameters),
  otherwise opaque with `riceventeOggetto`; `MULTISTORESLICE` opaque like `STORESLICE`. Callgrind:
  `fib(22)`, method loop, `o.x :=` loop, `a[i]` loop: start-up only (+3k..11k `Ir`). Fixtures:
  `test/indici_multipli.cpl`, `test/indici_multipli_err.cpl`, `test/verifica/indici_multipli.cpl` (its
  refuted `istanzia` runs in `controesempi.cpl`). Manuals: `docs/tipi in cpl2.md` 5, `docs/classi in
  cpl2.md` 1.5, `docs/generici in cpl2.md` 3 and 8. Spec: `openspec/specs/indexed-access`, `class-special-methods`,
  `generic-syntax`, `contract-verifier`; the change is archived as `2026-12-19-indici-multipli`.
- **Accessors `get_X`/`set_X`** (change accessori): on an instance, `o.X`/`this.X` with no member
  `X` calls `get_X()`, `o.X := v` calls `set_X(v)` (the expression's value stays `v`). At
  `ENDCLASS`, after `checkMetodiSpeciali()`, `checkAccessori()` scans the class layout (inherited
  members included) for names `get_<X>`/`set_<X>` (non-empty `X`) and fills `classObj::accessori`
  (intern of `X` -> `{get, set}` positions, -1 when absent); errors (`domain_error`): `class <m>.C:
  get_x must be a func with no parameters`, `set_x must be a proc with one parameter` (not
  variadic, not `@`), `x is both a member and an accessor` (also when a derived class adds `x`),
  `get_x and set_x have different types (int, int|str)` (result and parameter, `sottotipo` both ways).
  Runtime: only the branch of `instanceObj::load`/`store` where the name is not a member (it used
  to be the error) tries the table, in the `noinline` `leggiAccessore`/`scriviAccessore`, which
  call the method like `instanceObj::slice` (`legaMetodo`, stack of `interpCorrente`); a missing
  half is `class <m>.C: x is read-only` / `is write-only`. A bare `x` in a method does
  **not** use accessors (`methVars` goes through `loadDirect`/`storeDirect`, unchanged), nor does
  `C.x` on the class; `get_x()`/`set_x(v)` stay plain methods. The `LOADX`/`STOREX` inline cache
  never hits an accessor (no slot named `X`): each access is a lookup plus the call. Callgrind:
  same per-call `Ir` on `fib(22)` and a method/field loop. Fixtures: `test/accessori.cpl`,
  `test/accessori_err.cpl`.
- **Attribute initializers run per instance, before `Init`** (change inizializzatori-attributi).
  In a class body `var T x := e` emits `VAR x` in the body (so `C.x` read from the class is `nil`)
  and an interval `LINE <line>`, `<e>`, `STORE x`, `POP` that `campiInitChiudi()` (`classdecl`
  action, before `scopeChiudiClasse`) moves, in text order, into the hidden method `PROC
  campi.init` `ENDPARM` ... `ENDPROC` at the end of the class body, placed before the `LINE` of
  the `end` line (`emit_ultimaLinea` in `emit.c`) so `ENDCLASS` errors keep that line. The
  nonterminal `var_init_apri ::= ASSIGN` (`varInitApri`) opens a function scope over the class
  scope while `e` is compiled, so `e` compiles like a method body (`THIS`, module names into
  `CLASSUSE`, attributes by name); outside classes it does nothing (`VAR_STORE`, same p-code).
  A class without initializers emits the old p-code. Runtime: at `ENDCLASS`, **before**
  `expandBaseClasses`, `cercaCampi()` stores the own `campi.init` in `classObj::campi`; dotted
  names are not inherited nor required by `<I>`; `calcolaInizializzatori()` builds
  `inizializzatori` (each base's list without repeats, then the class itself: bases first, each
  class once in a diamond). `costruisci` and the no-`Init` path of `classObj::call`, with the
  instance already on the stack, call the `noinline` `eseguiInizializzatori` when the list is not
  empty (one `methObj` per class, called with 0 arguments, as `instanceObj::slice`). So
  initializers see earlier attributes (a later one is still `nil`), methods, `this` and module
  names, not `Init`'s parameters; an error stops the construction (`Init` does not run) and
  reports the initializer's line.
  Cost: one empty-vector test per construction, calls unchanged. Fixture:
  `test/attributi_init.cpl`.
- **`LOADX`/`STOREX` have an inline cache** (`purelexical.cpl` 13.3): each pcode object (one per
  p-code line) keeps a `mutable int cachePos`. If the value on the stack answers
  `contestoPosizionale()` (a virtual in `obj`, `nullptr` by default, `this` in `contextObj`)
  and `slotDichiarato(cachePos,name)` holds, the slot is read / assigned with `storeSlot`
  (promotion and `--typecheck` as `STORE`); otherwise `load`/`store` by name and the cache is
  updated (no second lookup if the remembered position already has the name — a fresh instance
  with the member just materialized). The check is the name in the slot, not the class: names
  are unique per level, so a hit is exactly what the lookup by name would find, whatever
  class, module or frame the line sees. `classObj` (its `loadDirect` wraps methods as unbound)
  and `builtInContainer` (stores without type check) return `nullptr`: **any future container
  whose `load`/`store` is not "the declared slot of this level" must do the same.** `LOADX`/
  `STOREX` are not in `pcodejump[]` (measured ~2%, within noise).
- Local names are positional in the p-code too: `LOAD_LOCAL <name> <pos>` / `STORE_LOCAL <name>
  <pos>` (pcodes 118/119, both in `pcodejump[]`). At runtime the slot is used only if it is
  declared with that very name (`slotDichiarato`), otherwise it falls back to `load`/`store` by
  name — so the result is **always** the one of `LOAD`/`STORE`, and a wrong position only
  costs speed. With pre-sized frames the compiler's positions and the layout's coincide.
  `STORE_LOCAL` goes through `storeSlot` (int -> float promotion, `--typecheck`).
- The compiler keeps a **scope stack** in `parserState` (`scopeApri`/`scopeChiudi`/
  `scopeDichiara`/`scopePosizione`/`scopePosizioneModulo` in `parser.c`). `parse()` opens a
  **module scope** (`SCOPE_MODULO`) at the bottom: the module's names in text order (`var`,
  func/proc, class, the symbol of each `import`). Each func/proc/method body is a
  `SCOPE_FUNZIONE` with its frame names (parameters, then each `var` name **after** its
  initializer); a class body and an `event`'s parameters are `SCOPE_CLASSE` (nothing counted,
  nothing positional; the grammar passes the literals 1/0). `emitLoadNome`/`emitStoreNome` emit:
  `*_LOCAL` for a name already declared in the innermost function or module scope (so module
  level code uses `LOAD_LOCAL`/`STORE_LOCAL` on the module context); `LOAD_MODULE`/
  `STORE_MODULE <name> <pos>` (pcodes 120/121) when the stack is exactly [module, function] —
  a func/proc of the module, **not a method** — and the module already declared the name;
  else plain `LOAD`/`STORE` (methods, class bodies, names declared later such as mutual
  recursion, use before declaration). `ref ::= ID`, `dottedid ::= ID`, the `for` test and
  `aexpr ::= ID ASSIGN expr` use them; `FOR_TO`/`FOR_NEXT`/`FOREACH_*` stay by name.
  `importid` carries its last component (`%type importid {char*}`). Old `.pcd` files still
  run unchanged; a new `.pcd` on an old interpreter stops on `pcode not implemented`.
- **Block scopes** (change scope-di-blocco) exist **only in the compiler**. The branches of
  `if`/`elseif`/`else` and `switch` (`case`, `else`) and the bodies of `while`, `repeat` (the
  `until` condition included), `for`, `for each`, `try`, `catch`, `finally`, `begin` are blocks: the head's
  action calls `bloccoApri`, the action after the body `bloccoChiudi` (`cpl2.gram`). A function or
  module scope keeps the stack of open blocks (`scope::blocchi`) and the pairs written name /
  hidden name of their vars (`vis`/`nas`). A `var x` in an open block (`varSenzaValore`,
  `varInitChiudi` -> `variabileDiBlocco`) gets the hidden name `x.<n>` (`n` counts per source,
  `parserState::nNascosti`), declared in the scope like any var (so it has a frame/module position)
  and emitted as `BLOCK_VAR`/`BLOCK_VAR_STORE` (140/141, not in `pcodejump[]`): like `VAR`/
  `VAR_STORE`, but a name already declared gets the new type and value (`dichiaraBlocco`), which is
  what lets a loop body declare a var on every turn (it used to be `name already in context` on the
  second turn). `nomeRisolto` maps a written name to the hidden one of the innermost open block that
  has it; `emitAccessoNome`, `FOR_TO`/`FOR_DOWNTO`/`FOR_NEXT` (`nomeRisoltoCopia` in `for_init`),
  `foreachTesta` and `LOADREF` use it, so reads and writes are the usual `LOAD_LOCAL x.1 <pos>`:
  **no runtime cost** (callgrind: same `Ir` on `fib(22)` and the method loop; the p-code of a source
  without block vars is byte-identical). A var in a loop body costs one `BLOCK_VAR_STORE` per turn
  (a lookup by name: ~100 `Ir` more than an assignment). Compile errors (counted, position of the name
  through `ultimoId`, which uses `idPrec*` when the lookahead token is itself an `ID`): `name 'x' is
  already declared in this block`, `name 'x' is already declared outside this block` (an outer open
  block or a name the same function/module scope declared so far, parameters included; inside a
  func a module name does **not** count, like a func-level `var`). A name declared after the block
  is free (`if ... var int x ... end` then `var int x`). In the interactive session the compiler does
  not see earlier pieces, so a block var named like a module var of an earlier piece silently hides
  it in the block. Runtime messages that name a variable use `nomeVisibile(intern)` (drops a
  `.<digits>` suffix: check of type, `for`/`for each`, references); `Dict` already skips dotted
  names. The value stays in the slot after the block (until the call returns; for good at module
  level). At module level a block var in a branch not taken shifts the runtime positions of later
  module names (modules have no pre-sized layout): `LOAD_LOCAL` then falls back to the lookup by name,
  correct but slower. Fixtures: `test/scope_blocco.cpl`, `test/scope_blocco_err.cpl`.
  **Loop heads** (change variabile-nella-testa) are blocks too: `for each` and the comprehensions
  always open a **head block** in `for_each ::= FOR EACH` (closed by `foreachFine`), `for` only with
  a type (`forTesta`, closed in the `for_stm` action); it wraps head, `with` and body. A variable
  declared in a head (`for int i`, `for each int v, str k`, `[e for each int v in a]`) is split in
  two steps: `variabileRiserva` (conflicts, hidden name, scope position) at the head, emitting
  `BLOCK_VAR v.<n>` + `POP` right away (it consumes the type just emitted, before the collection at
  runtime, harmless: the collection can't name it), and `bloccoAttiva` (the `vis`/`nas` pair) only
  after the collection (`foreachTesta`) or start/end/step (`forVariabile`), so those don't see it.
  `variabileDiBlocco` = both steps.
- The runtime error for a name declared twice in the same context names it: `x: name already in
  context` (`var`, `import` symbol, `from`, `type`, `enum`, parameters, materialized members, the
  old-p-code `catch`). All throw sites call `erroreGiaDichiarato(intern)`, `noinline`/`cold`, because
  `dichiaraSlot` is on the call path (callgrind: same `Ir` on `fib(22)`).
- `LOAD_MODULE`/`STORE_MODULE` use the module slot only through
  `contextObj::moduloPerPosizione`, which returns the module when **all** hold: the frame is
  not a method's (`frameDiMetodo`, set by `methVars`/`methFuncVars`: there an instance field
  can hide a module name); the frame uses a shared layout that does not contain the name
  (checked once per layout, the pcode remembers the layout's `id` — a never-reused number, not
  the pointer; a `var` later in the body can make the name local); the `superlevel` is
  positional and has the name declared at `pos`. Otherwise `load`/`store` by name, so the
  result is always the one of `LOAD`/`STORE`. **Any future frame with a different lookup
  chain (closures, `with`) must set `frameDiMetodo` or an equivalent flag.** Neither pcode is
  in `pcodejump[]`: measured, no gain on `fib(32)` (its cost is the call, not the lookup).
- **Named parameters** (`p(1, b:=2)`, `p(b:=2, 1)`): the compiler emits `NAMEDPARM b` before
  the value and `CALL <n> N`, n = stack items (values and names). **The `CALL` operand** (change
  formato-call) is `<n>` plus, when needed, a space and flag letters in any order, each at most
  once: `N` names or references, `S` spread, `V` verified call (reserved for `verify`, never
  emitted, runs as the same `CALL` without `V`), `P` call in a pure context (change funzioni-pure,
  see "Pure functions"; written last, `CALL 3 NP`). In the grammar `par_expr`/`par_list` carry the
  count in the low bits and `CALL_FLAG_NOMI`/`CALL_FLAG_RIBALTA` (`parser.c`) in high bits
  (`unisciArgomenti`), and `emitCall` writes the string; a call without flags is the plain
  `CALL <n>` of before. `leggiOperandoCall` (`pcodeinterp.h`) parses it once at load time, both
  for `makePCode` and for `loadPcd`, which marks a malformed operand (`CALL 2 X`, `CALL N`, `CALL 1
  NN`) as `<file> has errors!`. Callgrind, same programs before and after: `fib(22)` +1.657 `Ir`,
  a method loop +1.886, a loop of named calls +1.649, all start-up (nothing per call:
  `pcodeCall::exec` is unchanged). `NAMEDPARM` pushes a `nomeParmObj` marker built once at load time.
  **Positional calls must not pay for this**: `makePCode` turns a `CALL` with `N` into a
  `pcodeCallNamed` (internal code `P_CALL_NAMED` 250, never emitted, not in `pcodejump[]`,
  prints as `CALL <operand>`), which calls the non-virtual `procObj::callPerNome`; `call` and
  `callPerNome` share `chiama<bool>` (branch resolved at compile time) and the matching is in
  `procParm::initParmsPerNome`. `pcodeCall`, `p_call` and `initParms` are untouched. Rules:
  unnamed values fill parameters from the first, in order, even after a named one; named ones
  go to their parameter; the rest get default or `nil`; a parameter given twice, an unknown
  name, too many positionals, or names passed to a class without `Init` are runtime errors. Check
  any change on the call path with callgrind (`Ir` of `fib(22)` and a method-call loop);
  `contextObj::slotDichiarato` is `always_inline` because gcc stopped inlining it into
  `run()` when the file grew.
- **Spread `x!`** (change ribaltamento): as a call argument, on any expression (`par_expr ::=
  lexpr NOT`, no lemon conflict), an array or tuple becomes its elements as positional
  arguments, a dict one `key := value` named argument per entry; any number per call, mixed
  with plain, named and `@v` arguments; anything else (`nil` too) is `spread: <v> is not an array, a tuple or a dict`. The call gets the `S` flag (`CALL <n> S`, with
  names too `CALL <n> NS`; calls without `!` emit the very same p-code). `RIBALTA` (137, `MAX_PCODE` 137, no
  operand, not in `pcodejump[]`) wraps the top value in a `ribaltaObj`; `makePCode` turns a
  `CALL` with `S` into `pcodeCallRibalta` (internal code `P_CALL_RIBALTA` 251, prints as
  `CALL <operand>`), whose out-of-line `exec` copies the arguments to the top of the stack
  expanding the markers (originals stay below while new `nomeParmObj`s are allocated, so the
  GC sees them), moves the block down and calls `callPerNome(n')` if a name or a `refObj` is
  left, else `call(n')` — so `V([]!)` works on a class without `Init` and a purely positional
  spread uses the positional path. After the expansion every rule and message is that of the
  equivalent written call (`too many parameters calling p` for a positional overflow).
  `pcodeCall`/`pcodeCallNamed` are untouched (callgrind: same per-call `Ir`). Not in typed
  constructors (`array[int](a!)` is a syntax error: they take `array_list`). Fixture:
  `test/ribaltamento.cpl`.
- **Blocked names** (`purelexical.cpl` 17): a class blocks every module name its methods use,
  and no class in the hierarchy may have a member with a blocked name. The compiler's class
  scope now records its **members** (`scopeDichiara`; still no positions, `scopePosizione`
  stays -1 for a class) and, in `usati`, every bare name a method uses that is not local to
  the method (`emitAccessoNome` with a function scope directly above a class scope).
  `scopeChiudiClasse` (the `classdecl` action) drops the members and parks the rest with the
  buffer position of `ENDCLASS`; at the end of the source `inserisciFineSorgente` keeps the names
  the **module** declares (also after the class: helper funcs, `var`, `import` symbols;
  builtins are not module names) and inserts `CLASSUSE <name> <name> ...` (pcode 122) right
  before `ENDCLASS`, last class first (`inserisciFineSorgente`). A class that uses no module name
  emits exactly the old p-code. At runtime `CLASSUSE` fills `classObj::bloccati` (name ->
  blocking class); `pcodeEndClass` calls `checkNomiBloccati()` after `expandBaseClasses()`:
  it merges the bases' tables (first wins: own names, then bases in order) and fails, like
  the other class errors (a `domain_error`, reported on stderr), if a blocked name is a member, own or
  inherited. Old `.pcd` files have no `CLASSUSE`, so their classes block nothing. **Not
  covered:** builtins — a base method running on a derived instance still finds a derived
  member named like a builtin (17.3 needs lexical builtin reads); explicit reservation
  (17.5); `local` class members.
- `cli.c` is shared by **both** binaries and is `#include`d into the two translation units, the
  same way `pcodes.c` and `emit.c` are. It holds only the command-line scan loop: it knows the
  *shape* of an option (long name, short name, single-dash alias, with or without value) and
  nothing about either tool's vocabulary. Each tool declares its own `cliOpzione` table —
  `interpreter.cpp` has `--bench`/`-b` and `--help`/`-h`, `parser.c` has `--repl`, `--native` and `--build` (long spelling only). Adding a flag means adding a row to that table; the usage text
  is generated from it via `cliOpzioni()`, so it never needs a second edit. It must stay valid C
  **and** C++ (`interpreter.cpp` is C++, `parser.c` is C), and it never allocates: the caller
  supplies the options table and the positionals array. The text of the three scan errors is in
  `cliMessaggioErrore()` (written into the caller's buffer, English, the same in `cpl2-comp`,
  `cpl2`, `cpl2-asm` and `runtest`): `unknown option: -x`, `option --out requires a value`,
  `option -c does not take a value: on` (the option is named without its `=value`).
- An unknown option is an error, not a path: `./cpl2 -z` and `cpl2-comp -x fib.cpl` report
  it on stderr (`unknown option: -x`) and run nothing. The compiler stops the whole invocation for it (unlike an
  unreadable source, which is counted and skipped); the interpreter prints usage and exits 1.
- `jit.cpp` holds `--jit` and is `#include`d by `interpreter.cpp` after `cli.c` (it is in the
  Makefile prerequisites). It knows nothing about the interpreter: `jitPercorsoProgramma`
  (main program name), `jitPrepara(pcd, compiler)` returning a
  `jitEsito`; the messages are written by `jitControlla()` in `interpreter.cpp`, called at the
  top of `sys::caricaModulo` and from `main` before `benchPcd`. It must stay **portable to
  Windows (MinGW-w64)**: the C++17 standard library for everything (`std::filesystem` for
  paths and dates, `std::system` to run the compiler), and `_WIN32` branches only for the
  name `cpl2-comp.exe`, the shell quoting (cmd.exe needs the whole command wrapped in an extra
  pair of `"`) and the exit code of `std::system` (`WEXITSTATUS` on POSIX only).
- `gc_test.cpp` (like `test/gc_test.cpp`, no longer in the working tree on 2026-12-23) is standalone (its own `GCObject` copy and `main`), not in the Makefile:
  `c++ -g -O2 gc_test.cpp -o gc_test && ./gc_test`. `cli_test.c` is standalone in the same way and
  is the only place the option-with-value form is exercised, since no binary declares one:
  `cc -g -O2 cli_test.c -o cli_test && ./cli_test` (add `-x c++` to compile it as C++ and prove
  the dual-language constraint). `jit_test.cpp` is standalone too and runs `jit.cpp` against
  the real compiler in a temporary directory with a space in its name:
  `c++ -std=c++17 -g -O2 jit_test.cpp -o jit_test && ./jit_test ./cpl2-comp`. `test/gc_test.cpp` is a different, untracked variant — don't
  confuse them. `repl_test.sh` (the interactive session and `cpl2-comp --repl`) and
  `verify_test.sh` (`verify`, see "`verify`: the contract verifier") are in the repository
  (committed in `c8c0c73`, with `.gitignore`) and are not in the Makefile: `make && ./repl_test.sh`,
  `make && ./verify_test.sh` (needs `z3`).

## Type model

The type check (`--typecheck`), the int -> float promotion and `is` share one model, in
`interpreter.cpp` (section "il modello dei tipi"); there is no `dynamic_cast` in it.

- A type is an `obj` that also implements the interface `tipo` (`genere()`, `ammetteNil()`,
  `contieneValore(v, verifica&)`, `accettaSottotipo(s)`); `obj::comeTipo()` returns it, `nullptr`
  for any other object. `tipo` does not derive from `obj`, so `classObj` (a `contextObj`) is a type
  without inheriting `obj` twice. The base types are one class, `baseType` (`theIntType`, ...);
  `any` is still `theNil` and is handled before asking the type.
- Every value answers `tipoDi()`: the base type singleton (the arithmetic compares it, it replaced
  `getBaseType`), the enum of an enum value, the class of an instance. Values with no type of
  their own answer a sentinel that only tells the kind: `theArrayAperto`, `theDictAperto`,
  `theTuplaValore`. A rule that must read another object's
  structure checks `genere()` first and then `static_cast`s: each kind has exactly one class.
- `staIn(T, v, verifica&)`: the value belongs to the type. `verifica` carries the mode:
  `regolaIs` (nil before a leaf type: accepted by assignment, rejected by `is`; an `any`
  alternative of a union counts only for `is`; a
  `T` that is not a type is no check for assignment and `is: <T> is not a type` for `is`), `intp`
  (runs `with` predicates; `nullptr` = probe) and `visita` (cycles). `tipoCompatibile` and
  `pcodeIs` are thin wrappers over it. Containers are the same for both: a marked array/dict is
  judged by its type (`sottotipo`), an open one and a tuple element by element.
- `sottotipo(S, T)`: `S <= T` between declared types. It handles any, identity, unions (every
  alternative of S, some alternative of T), `T!` (S must exclude nil), `S!`, `with` (equal only by
  identity) and then asks `T->accettaSottotipo(S)` (arrays/dicts covariant, tuples per position).
- `adattaTipo` keeps the fast path (no type, `int`) inline and calls `promuoviSeFloat` (noinline:
  its `verifica` slowed the fast path by ~3 instructions per store) for "an int that the type
  does not accept but a float would" — asked through `staIn` with `theFloatSonda`.
- Classes: `classObj` implements `tipo`; `derivaDa(a)` is `this == a`, or a base (`(a)`) or a
  class in `implementClasses` (`<a>`) that `derivaDa(a)`: transitive, conformance inherited by
  derived classes and extended to the ancestors of `a`. A class name is declared with **no**
  declared type (like `enum`/`type`), otherwise `-c` would check the class against itself. Type
  errors print the class in the long form (`<class modulo.Nome>`). Fixtures:
  `test/class_types.cpl`, `test/class_types_err.cpl`.
- Typed containers: `arrayObj`/`dictObj` have `obj* marchio` (traced): `nullptr` = **open**
  (`tipoDi()` = `theArrayAperto`/`theDictAperto`, i.e. `array[any]`/`dict[any]`), otherwise the
  `arrayType`/`dictType` it was **marked** with, forever. Literals (`ARRAY n`, `DICT n`) and
  comprehensions are open. Marking happens in `adattaTipo` (so with and without `--typecheck`,
  wherever a value is adapted to a slot: names, parameters, `result`, built-in arguments and
  results): an open container meets a slot whose type has container alternatives of its kind
  (`candidatiContenitore`, through unions/`!`/`with`, in order) and is marked with the first one
  whose element type all its elements would fit after adaptation (`entra`: int -> float, nested
  open containers markable, `with` predicates under `-c`); if none fits, under `-c` it stays open
  and the slot check rejects it with the slot's message, without `-c` it is marked with the
  first. `marca` sets the mark **before** adapting the elements (promotion, nested marking), so
  a self-containing container stops. A slot `any` or untyped never marks; `array[any]` marks
  `any`. `tipoAdattabile` is true for container types, so parameters/results of those types are
  adapted. Writes go through `arrayObj::elemento`/`dictObj::elemento` (`a[i] :=`, `Append`,
  `Insert`, `COMPR_APPEND`, `d[k] :=`): on a marked container `scriviElemento` adapts the value
  and, under `-c`, checks it against the **object's** element type, message `array[int]: value x is not compatible with type int`; open or `any`: one pointer test. Built-ins: the return of
  `BUILTIN_FUNC` is `adattaTipo(ritorno, ...)`, so `Keys()` comes out marked `array[str]`,
  `Values()`/`ToArray()` `array[any]`. Tuples are never marked. Fixtures:
  `test/typed_containers.cpl`, `test/typed_containers_err.cpl`.
- Typed constructor: `array[int](1,2,3)`, `array[str]()`, `dict[int]("a":1, "b":2)`,
  `dict[int]()` build a container already marked. Grammar: `fact ::= ctor_array LPAR
  [array_list] RPAR` with `ctor_array ::= ARRAY LSQ type RSQ` (and the same with `ctor_dict`,
  `dict_list`): the intermediate nonterminal makes `ARRAY_TYPE`/`DICT_TYPE` come out before the
  arguments, then `CALL n` (array) or `CALL 2n` (dict, key and value alternated). No new pcode:
  `arrayType::call`/`dictType::call` create the container, mark it with themselves, put it in
  the type's stack slot **before** filling it (the GC sees it while `elemento()` allocates) and
  write every argument through `elemento()` (promotion always, check under `-c`: `array[int]:
  value x is not compatible with type int`). Arguments are always elements, never a
  container to copy (`array[array[int]]([1])` has one element, itself marked). An array alias is
  called like any value (`type array[int] ia` then `ia(1,2)`); a dict alias is not, because
  `k:v` is not call syntax (`di("a",1)` works but is not the documented form). The constructor
  is a `fact`, not a `ref`: `array[int](1).Len` and `dict[int]("a":1)["a"]` are syntax
  errors, `(array[int](4,5)).Len` works. Fixture: `test/typed_ctor.cpl`.
- Signatures: one class, `firmaType` (it replaced `procType`/`funcType`), is both the type written
  in the source (`(int, str)`, `(int: int x)`) and the type of a value: `makeProcOrFunc` builds one
  per proc/func (names, types, `haDefault` from `getDefaultExp`, result), stores it in
  `procObj::firmaT` (copied by `methObj`/`methFuncObj`/`unbound*`) and declares the name with it;
  `cppFunc::firma()` builds one per built-in, `metodoLegato::tipoDi()` returns its method's. The
  signature of a value prints without parameter names (`nascondiNomi`), as before; a written type
  prints them. `firmaType::accettaSottotipo(s)`: a func fits where a proc is expected (not the
  reverse); `s` has at least the type's parameters and the extra ones have a default; parameters
  are contravariant and the result covariant (with `sottotipo`, so `str` does not fit a `str!`
  parameter); a name given by the type must be the name of `s`'s parameter in that position.
  `PARMNAME <name>` (pcode 82, it used to be `pcode not implemented`) wraps the type on top of the
  stack in a `parametroNominato` that `PROC_TYPE`/`FUNC_TYPE` consume and `TUPLE_TYPE` unwraps
  (a name in a tuple type does not count). `@`, `...` and `*` parameters don't run yet and have no
  rule. Fixtures: `test/func_types.cpl`, `test/func_types_err.cpl`.

## Adding a p-code: four coordinated edits

1. `pcodes.h` — `#define P_XXX n`; bump `MAX_PCODE` if it's now the highest (used by `asm.c`'s
   `FindPCode` loop bound).
2. `pcodes.c` — add `pcodetxt[P_XXX]="XXX"` in `initpcodetxt()`.
3. `cpl2.gram` — emit it, then regenerate `cpl2.c`/`cpl2.h`.
4. `interpreter.cpp` — a `pcodeXXX` class overriding `exec()` **and** a `case P_XXX:` in
   `makePCode()`. Only add it to `pcodejump[]` if it is genuinely hot.

A new pcode whose operand names a **variable** read or written by name must also go into
`pcodeRiscritto()` in `parser.c`, or a comprehension with a typed head won't rewrite it.

Every Makefile rule lists the files its translation unit includes (checked with `cc -MM`/
`c++ -MM`; only the vendored `nanobench.h` and `ankler/` are left out), so after a `pcodes.h`/
`pcodes.c` edit a plain `make` rebuilds `cpl2`, `cpl2-comp` and `cpl2-asm` together. Keep it that
way when a new file is `#include`d: a stale `cpl2-asm` turns new mnemonics into pcode 0.

The trailing `// 78` numeric comments in `pcodes.c` are hand-written and already stale — two
entries have the values swapped (`P_ABSTRACT`=85, `P_EVENT`=78). Trust `pcodes.h`.

## Don't assume a construct runs

Only 181 of the 185 defined pcodes are implemented in `makePCode()`. The remaining 4 fall through
to `pcodeNotImpl`, which throws `domain_error` with `pcode not implemented: <PCODE> <value>`. These compile without
errors and then blow up at runtime: the `and`/`or` pcodes, `P_IF_TRUE`, and `COMMENT` — which the compiler still emits only in a
case that should not happen (`genericoFunzione` outside module and class). Generic
**classes**, module-level generic **funcs/procs** and generic **methods** run (see below; the
constraint grammar is change vincoli-generici, fixture `test/generici_vincoli.cpl`, compile-only). Recount with the `case P_` labels of
`makePCode()` when this list changes.

**Abstract funcs and procs** (change funzioni-astratte): `func int f(int i) abstract` (also `proc`,
methods, generic funcs and generic methods) has no body; its p-code is `FUNC`/`PROC`, the
parameters, `ENDPARM`, then `ABSTRACT` (85) in place of `ENDFUNC`/`ENDPROC`. The declaration works
like any other (`makeProcOrFunc` already stopped at `ABSTRACT`; `pcodeGenericFunc` now does too: it
used to look only for `ENDFUNC`/`ENDPROC` and took the end of the *next* function), so an abstract
func is a value with its signature, a class with an abstract method can be instantiated and a
derived class redefines it as usual. **Calling** it runs `ABSTRACT` (`pcodeAbstract`, not in
`pcodejump[]`): the runtime error `abstract function called` (also for a proc), on the line of the
declaration. No p-code version bump: the compiler always emitted `ABSTRACT`, and an old `.pcd`
calling an abstract func still stops with a runtime error, only the message changed (it was
`pcode not implemented: ABSTRACT`). `verify`: `fineCorrispondente` and the result-type scan stop at
`ABSTRACT`, so an abstract func is an empty unit (it used to swallow the functions after it and stop
on `unsupported ABSTRACT`); a call to it is resolved like any other. `pure abstract` emits `PURE`
right before `ABSTRACT` (grammar action, `L&2`), so the abstract func is pure: callable in a pure
context (the call then fails with `abstract function called`, not `is not pure`), and a non-pure
redefinition of a pure abstract method is `class <m>.<C>: m redefines a pure method and must be
pure`; sources without `pure abstract` emit the same p-code. Laws of abstract funcs: see "Laws and
tests". A redefinition keeps the signature (see "Same signature, `not liskov`, `redef`"). Not done: checking that a class redefines its abstract methods. Fixtures:
`test/astratte.cpl`, `test/astratte_err.cpl`, `test/verifica/astratte.cpl`.

**Generic classes** (change classi-generiche): `class [T, U<ordinabile>] mia` emits `GENERIC_CLASS
"mia T:0 U:1"` (145; the constraints' p-code before it, `k` per parameter) instead of `CLASS`; it
pops the constraints, declares `mia` (constant) as a `templateObj` (traced: constraints and the
cache) and skips the body up to its `ENDCLASS` (classes do not nest). An instantiation `mia[A, B]`
— `GENERIC_INST n` (146; template under the `n` types) from `btype`/`nomtipo ::= dottedid LSQ
targ_list RSQ` and from the expression rule `ref ::= ref LSQ kwt RSQ` (`kwt` = a type starting with
a reserved word), or `MULTISLICE n` on a template (the expression form with a comma, see "Multiple
indexes"), or `SLICE` on a template (`mia[punto]`, `templateObj::slice`) — goes through
`templateObj::istanzia`: checks count (`class m.mia takes 1 type arguments, got 2`), that each
argument is a type (`class m.mia: 5 is not a type`) and the constraints, `sottotipo(argument,
constraint)` for each one (`class m.lista: int does not satisfy the constraint m.ordinabile of T`;
derived and conforming classes pass, a union only if every alternative does, `int` does not pass
`float`), on **every** instantiation, before the cache; a constraint is not an interface: the body
is not checked against it. Then it looks in the cache (arguments equal with `sottotipo` both ways:
`mia[int]` twice is the same class, `mia[numero|intero]` is `mia[numero]` when `intero` derives
from `numero`; no variance), else creates a `classObj` named `mia[int]` (`<class m.mia[int]>`; a
class argument by its qualified name, also inside a composite type: `mia[array[m.punto]]`,
`m.A|m.B`: `nomeArgomento` sets `theNomiCorti`, which makes `classObj::print` give `getName()`;
the generics' messages use it too) in the declaring module, adds each parameter as a first, constant member (`classObj::parametriTipo`, so
`m.T` and `mia[int].T` read it, `Dict` lists it), sets `classObj::origine`, puts it in the cache
**before** the body (so `var nodo[T] next` inside `nodo` does not recurse; removed again if the body
fails) and runs the body (`GENERIC_CLASS`+1 .. `ENDCLASS`) through `eseguiCorpoClasse` ->
`eseguiProgramma` (the existing `noinline` one, extended with a start and a class: a **fresh
`interp`**, so the caller's `pending_class`/`saved_ctx` stay intact and there is no new `run()`
call site) with the class as context; `interp::istanziando` makes `ENDCLASS` stop that run. A
template used without arguments (base, conformance, call, a real type check: `-c`, `is`, `switch
type`) is `class m.mia is generic: give its type arguments` (`erroreSeTemplate`, `comeClasseBase`
in `INHERIT`/`IMPLEMENTS`, which now also reject a non-class: `class m.mia[int]: int is not a
class`); arguments to a plain class are `class m.C is not generic`. In a **method** (and in
attribute initializers and the methods' parameter types) a type parameter of the enclosing class
compiles to `LOAD_PARTIPO "mia T"` (147; `emitAccessoNome`, `scope::partipo`; the compiler declares
the parameters as constant class members, so `T := ...` is a compile error): with an instance it
finds the template by name in `prg->modulo` (like `LOAD_INHERITED`) and its instantiation in the
instance's hierarchy (`classeDelTemplate`; two different ones: `T is ambiguous in m.D: it inherits
...`), so `T` is **lexical**; without an instance (the parameter types, evaluated while the body
runs) it is read by name from the class. `expandBaseClasses` inherits a base's type parameter when
the name is new and skips it when the class already has a type parameter with that name (own or
from an earlier base), so `class [T] B(mia[T])` and `class C(A[int], B[str])` are fine. **At most one
instantiation of each template per hierarchy** (change verifica-parametri-valore): at `ENDCLASS`, before
`expandBaseClasses`, `checkIstanziazioni()` walks bases and conformance classes and rejects two
different classes with the same `origine`: `class m.D inherits two instantiations of the generic class
m.vector: m.vector[int, 10] and m.vector[int, 20]` (the same instantiation reached twice is fine). Such a
class made `dim` ambiguous in its methods and let inference deduce from the wrong base (`D` in a
`vector[int,10]` slot deduced `n = 20`). This changes the behaviour of an old `.pcd` declaring such a
class (it now stops at `ENDCLASS`): an exception to the rule on earlier p-code, decided by the project
owner on 2026-12-18.
`LOAD_INHERITED` resolves a template to its instantiation the same way; `nomgen ::= dottedid`
saves the chain text (`catenaSalva`/`catenaRipristina`) so `base_nome` records `mia`, not the last
argument, for the qualified call. **A class body now sees module names**: `classObj::load` climbs
to the `superlevel` while `inCostruzione` (from `CLASS`/instantiation to `ENDCLASS`): before, `var
punto p` or `proc m(punto q)` in a class failed with `name 'punto' not found in class`; after
`ENDCLASS`, `C.x` keeps its error. `verify`: `GENERIC_CLASS` like `CLASS` (units `mia.m`),
`GENERIC_INST`/`LOAD_PARTIPO` opaque. Callgrind: same instructions per call (`fib(22)` and a method
loop differ by one alignment `nop` per call in `procObj::call`, the only change in its disassembly).
Not done: inference for constructors, variance, constraints naming the parameters, `|`/`!`/
`with`/signatures written directly as arguments in an expression (use a `type` alias), two `with`
types written alike are two classes. Fixtures: `test/classi_generiche.cpl` (+
`test/classi_generiche_mod.cpl`, empty `.out`), `test/classi_generiche_err.cpl`,
`test/verifica/classi_generiche.cpl`.

**Generic funcs and procs** (change funzioni-generiche), module level only, explicit type arguments
only. `func [T, U<ord>] R f(...)` emits `GENERIC_FUNC "T:0 U:1"` (148, `MAX_PCODE` 148; the action of
`generic`, `genericoFunzione` in `parser.c`, when the only scope is the module; in a class the old
`COMMENT`) **before** the result type: the name is not known yet, so `pcodeGenericFunc` finds the
next `FUNC`/`PROC` (a result type never contains one) and its `ENDFUNC`/`ENDPROC`, pops the
constraints, declares the name (constant) as a `templateObj` with `genere` `FUNZIONE`/`PROCEDURA`
(one class for classes and functions: checks, cache, messages `func m.f ...`, `call`/`slice`/
`GENERIC_INST` shared; the cache entry is `{argomenti, risultato, contesto}`) and jumps to the end:
neither the signature nor the body run. `f[int]` (the expression rules of generic classes, or `SLICE`)
goes through `istanziaFunzione`: a `contestoTipi` (a `contextObj` above the declaring module,
`getName()` = the module's, `trasparente()`) holding each parameter as a constant, then
`eseguiProgramma(ctx, prg, inizio, nullptr, true)` runs from the result type in a **fresh `interp`**
with `dichiarando` (at the end of `interp`'s fields), so `FUNC`/`PROC` declares the func **in that
context** and stops the run. The func is renamed `max[int]` (`procObj::rinomina`: name and
`procParm::nomeProc`; the key in the context stays `max`) and cached only on success (a failing
signature is reported each time). The frame's `superlevel` is the `procObj::ctx`, i.e. the context
of the parameters, so **`T` and recursion need no new pcode**: the compiler emits `T` by name
(`parametroDiTipoFunz`: the pending `parTipo` while the result type compiles, then
`scope::partipo` of the function, copied by `parTipoFunzione` in `funcname`/`procname`), and `max`
in the body finds the instantiation itself before the template. Compile errors: `'T' is a constant
and cannot be assigned` (`controllaAssegnabile`), `'T' is a type parameter and cannot be declared`
(`controllaNonParTipo`, from `scopeDichiara` and `variabileRiserva`: `var`, parameters, loop
variables). `LOAD_MODULE`/`STORE_MODULE` in the body: `moduloPerPosizione` fails on the context of
the parameters and calls the `noinline` `moduloOltre` **only in the failing branch**: if the
`superlevel` is `trasparente()` and does not have the name (linear scan: T, U, the func's name)
it checks the module below. Measured: `fib(22)` 55.19M -> 54.91M `Ir`, the method loop 335.90M ->
335.70M (layout effects, not a gain of the change); a module name read in a generic body costs ~53
`Ir` more than in a plain func; `max[int](x)` written inside a loop costs ~530 `Ir` per turn (the
cache lookup with `sottotipo`): assign the instantiation to a variable. `GENERIC_INST` on a plain
func is `func m.f is not generic` (`proc m.p ...`). `=` between funcs is not defined (`eq not
implemented`), so the cache is visible only in the printed name. `verify`: `GENERIC_FUNC` in the
module unit pops the constraints, declares an opaque value and skips to the end
(`funzioneGenerica`); the function is a unit with `T` unknown, never in `funcModulo`; calls to the
template are resolved when the deduced types are exact and the constraints certainly hold, calls to
an instantiation of a func without value parameters whose constraints certainly hold are resolved
with the type arguments substituted (see "`verify`", Calls, and "Constraints of generics"). Not done: `|`/`!`
written directly as arguments (use a `type` alias). Fixtures: `test/funzioni_generiche.cpl` (+
`test/funzioni_generiche_mod.cpl`, empty `.out`), `test/funzioni_generiche_err.cpl`,
`test/verifica/funzioni_generiche.cpl`.

**Generic methods** (change metodi-generici): `func [U] U m(U x)` / `proc [U] p()` in a class body
(also in a generic class) emit `GENERIC_FUNC` like a module func (`genericoFunzione` no longer emits
`COMMENT` there); in the method `U` compiles to `LOAD_PARTIPO "U"` (one word, `scope::partipo` of
the function; the class's own `T` stays `LOAD_PARTIPO "C T"`), so a field named `U` does not hide it.
Runtime: `pcodeGenericFunc` sets `templateObj::metodo` when the context is a class
(`templateDiMetodo()`, a virtual in `obj`, `cplobject.h`): the template is a member, constant,
inherited and overridable like a method. `instanceObj::loadDirect` binds it to the instance as a
`templateLegato` (instance + template, traced; `call` is `... is generic: give its type arguments`),
whose `GENERIC_INST`/`slice` instantiate through the shared cache and bind the result as
`methObj`/`methFuncObj`; `C.m[int]` from the class gives the unbound method (`istanziaValore`). The
instantiation runs in a `contestoTipi` whose `homeMetodo()` (virtual in `contextObj`, `superlevel`
by default) is itself: `methObj`/`methFuncObj` take `ctx=p->ctx->homeMetodo()` (it used to be the
`superlevel`, i.e. the module), so the frame sees `U`; after the declaration
`dopoDichiarazioneMetodo()` moves the `contestoTipi`'s `superlevel` from the class to the class's
`superlevel`. The header (parameter and result types) runs before that, above a class already past
`ENDCLASS` (whose `load` no longer climbs to the module): `contestoTipi::load`, with
`contestoTipi::classe` set for a method, looks in the class's members (`loadDirect`, no local check)
and then in the class's `superlevel`, as the class body did while being built, so `punto`, an alias
or `vector[T,n]` of the module work in a method's signature (a class member hides a module name).
`LOAD_PARTIPO "U"` climbs from the context to the first `trasparente()` one. Recursion
`m[U](x)` is dynamic (`LOADX` on `this`, so an override in a derived class runs). `inherited(x)` in a
generic method instantiates the base's template with the same type arguments (`inheritedObj::
metodoDaChiamare`, from the `contestoTipi` above the frame; elsewhere `inherited(x)` on a generic
base method is the "is generic" error), `inherited.m[str](x)` and `A.m[str](x)` work as written. At
`ENDCLASS`: an override generic on one side only is `class m.B: f is generic in m.A but not in m.B`
(or `... in m.B but not in m.A`), `Init`/`Slice`/`Storeslice`/`Multislice`/`Multistoreslice`/`Eq`/`Clone` and accessors cannot be generic
(`class m.C: Init cannot be generic`); the same template reached through two bases (diamond) is one
method, two different ones must be redefined. **Constraints are checked** (change controlli-vincoli):
at the declaration, `controllaVincoli` (`GENERIC_CLASS`/`GENERIC_FUNC`, before the name is
declared; through unions and `T!`) rejects a template (`class m.pila is generic: give its type
arguments`), a non-type (`proc m.f: 3 is not a type`) and a `with` type (`proc m.f: a with type
cannot be a constraint`); at `ENDCLASS`, `expandBaseClasses` requires a redefined generic method to
have the same number of type parameters (`class m.B: p takes 1 type parameters in m.A but 2 in
m.B`) and constraints equal or wider than each direct base's (every constraint of the
redefinition is a supertype of one of the base's: `class m.B: the constraint m.s2 of U in p is
narrower than in m.A`); `inherited()` beyond the base's constraint stays the runtime constraint
error. `verify`: the method is a unit with `U` unknown
(`valutaTipi` takes `LOAD_PARTIPO` and `GENERIC_INST` as unknown types), calls to instantiations are
opaque. Callgrind: `fib(22)` 54.905.485 -> 54.907.040 `Ir`, the method loop 335.699.960 ->
335.901.538 (~1 `Ir` per field read in `loadDirect`, its new `default` branch). Not done: generic
`Init`/accessors. Fixtures: `test/metodi_generici.cpl`,
`test/metodi_generici_err.cpl`, `test/verifica/metodi_generici.cpl`.

**Inference of type arguments** (change inferenza-generici), at runtime only (the compiler knows no
types; grammar, p-code and `verify` are unchanged): a func/proc/method template **called** without
type arguments infers them from the argument values. `templateObj::call`/`callPerNome` (a class
template keeps `is generic: give its type arguments`) and `templateLegato::call`/`callPerNome` call
`templateObj::inferisci(n, i, perNome)`, put the instantiation (`istanziaValore`, or the bound
method) in place of the template and call it, so cache, constraints, promotion and `-c` are those of
the explicit call. **Schema**: at the first inferred call `schemaFirma()` runs the header like
`istanziaFunzione`, with each type parameter bound to a `variabileTipo` (genre `SEGNAPOSTO`, new in
`genereTipo`; `contieneValore`/`accettaSottotipo` false, so the declaration's probes deduce nothing)
and keeps the declared func's `firmaType` in `templateObj::schema` (traced, not in the cache) plus
`abbina` (names, `perRif`, `posVA`/`posVD`, the two message strings, computed once). `istanzia` with an
argument that contains a placeholder (`contieneSegnaposto`, recursive) returns a `modelloIstanza`
(template + arguments, the other `segnaposto` class, told apart by `segnaposto::variabile`) before
constraints and cache. **Matching** (`legamiTipo`): `deduci(P, value)` binds a `variabileTipo` to the
value's `tipoDi()` (a tuple: a `tupleType` of its elements' types, locked in `vivi`), goes through
`T!`, `array[T]`/`dict[T]` (a marked container through `deduciTipo` on the mark, an open one element
by element), `tuple[...]` by position, a model from an instance (`deduciModello`: the class of the
hierarchy — bases **and conformance classes**, like `derivaDa` for `-c` (change
verifica-parametri-valore; it used to follow bases only, so an instance of `class E <vector[int,10]>`
deduced nothing) — whose `origine` is the model's template, its type parameter members through `deduciTipo`);
unions, signatures, `with` and `nil` give nothing. `@v`: `deduciTipo` on the variable's declared type
(`tipoSlot`). Bindings must be equal (`sottotipo` both ways), `int` with `float` gives `float`, else
`cannot infer T of func m.f: int and str` (`nomeArgomento`); an unbound parameter is `cannot infer T
of func m.f: give its type arguments`. Positional calls fill the parameters without
`abbinaArgomenti` (no `dynamic_cast` per argument); named ones use it, so its messages name the
template (`parameter 'y' not found calling p`). `inheritedObj::metodoDaChiamare` outside an
instantiated generic method returns the bound template (it used to be the error), which infers at
the call; inside one it still reuses the current arguments. Cost: an inferred `id(i)` ~1.060 `Ir`,
`id[int](i)` ~590, `g(i)` with `g := id[int]` ~5; `fib(22)` 54.907.040 -> 54.965.312 and the method
loop 335.901.538 -> 336.102.438, one alignment `nop` per call in `procObj::call` (the only change in
its disassembly). **`vector::assign` must not get another call site**: `fonte.assign(...)` in
`inferisci` made gcc stop inlining it into `procObj::call` (+0.9% `Ir` on `fib(22)`, measured).
Not done: inference for generic class constructors, partially written type arguments, unions or
common ancestors on a conflict, inference from the expected result type, a per-call-site cache.
Fixtures: `test/inferenza_generici.cpl`.

**Value parameters** (change parametri-valore): a generic's parameter list may also hold `<type>
<name>` (`class [T, int dim] vector`, `func [int n] int f()`, methods too; grammar `generic_par ::=
type ID`, no lemon conflicts, even with a `with` written directly). The value is part of the
instantiation (meaning A of `deptypes.cpl`): `vector[int,10]` and `vector[int,20]` are different
classes. P-code: the type's p-code, then the parameter in the operand as `dim=1` (`"vector T:0
dim=1"`, `"n=1"`; `=` marks the kind, 1 = objects on the stack, `parTipoAggiungi(...,-1)`).
**No `PCODE_VERSIONE` bump**: old p-code never contains `=`, so `pcodeGenericClass`/
`pcodeGenericFunc` (`find_first_of(":=")`, `valore`) read every 0.0.2 operand as before, like the
`P` flag of `CALL`; this is tested by the kept `test/pcd_vecchi/generici_0_0_2.pcd` (see "Tests").
Arguments: `targ_list` takes `targ` = a `type` or a literal (`INT_CONST`, `MINUS INT_CONST` through
`emitCaseIntConst`, `STR_CONST`, `TRUE`, `FALSE`, `DATE_CONST` through `emitDateConst`); a name is
already a type (`LOAD n`, so a variable passes its value); computed expressions (`n+1`) are not
allowed. Runtime: `templateObj::tipiValore` (per parameter, `nullptr` for a type parameter; filled
with the constraints by `prendiParametri`, shared by both pcodes). At the declaration
`controllaVincoli` requires `tipoValoreAmmesso` (`int`, `str`, `bool`, `date`, `datetime`,
`clocktime`, enums, through `!`, unions, `with`): `class m.v: float cannot be the type of a value
parameter`. `istanzia` checks a value argument with `staIn` under `regolaIs` and `interpCorrente` (so
`nil` is rejected and a `with` predicate always runs): `class m.vector: "dieci" is not a valid value
for int dim`; the cache compares values with `valoriUguali` (same `tipoDi()` and `eq` true); names
print values with `stampaArgomento` (strings quoted): `<class m.vector[int, 10]>`; the template
prints `<generic class m.vector[T, int dim]>`. The parameter becomes a constant member **with its
declared type** (in `parametriTipo`, so `LOAD_PARTIPO`, `Dict`, inheritance and `deduciModello` are
unchanged); the compiler treats it like `T` (`partipo`; `partipov` only picks the message `'n' is a
value parameter and cannot be declared`). Inference: `schemaFirma` binds it to a `variabileTipo`
with `valore`; `deduci` ignores such a variable written directly as a parameter type, `deduciTipo`
(from `deduciModello`) binds the member's value, `lega` compares values with `valoriUguali`, no
`int`/`float` widening: `cannot infer n of proc m.p: 10 and 20`, always, also without `-c` (with
explicit arguments only the `-c` parameter check catches it). `expandBaseClasses`: a redefined
generic method keeps the kind per position and the value type (`class m.B: p has a value parameter
n in m.A but not in m.B`, `the value parameter n of p is int in m.A but str in m.B`). `verify`:
`vincoliGenerico` counts `=1`, so a generic with a value parameter is never in `funcGeneriche`
(calls not resolved). In a method of a generic class, `LOAD_PARTIPO "vector dim"` of a value parameter
whose declared type is `int`, `bool` or a base type (`leggiParametriValore`: the type pcodes before
`GENERIC_CLASS`, table `parametriValore`) is an input of the unit of that type, never nil (the
instantiation checks it with `is`'s rules), the same value for the whole unit, printed in the
counterexamples (`dim = 0`); a `with`/union/enum type, and `n` in a generic func (`LOAD n`), stay
opaque. **Inference of value parameters**: a module generic class value (`GENERIC_CLASS`) carries
`Val::modello`; `GENERIC_INST` on it gives a type with `istTempl`/`istArgs` (the argument values; the
effects of a call, the class body may run), and `C()` on that type an exact instance with the same
`istArgs`. A slot declared with such a type (`Var::modello`, with the type's `istTempl`/`istArgs`) keeps
the stored value as is (no adaptation, no code in the check); storing an exact instance of a known
instantiation gives the obligation `type of x` (`valoreModello`): same template, value arguments
equal, type arguments the same type (`stessoTipo`: base types and module classes are compared,
equal containers are equal, anything else unknown, so `not proved`), so `var vector[int,10] v :=
vector[int,20]()` is `refuted` like the interpreter's `-c` error; nil gives no obligation. In a
func/proc the slot `m:x` of a module variable gets the instantiation it was declared with
(`istModulo`, filled by the module unit like `clsModulo`; only the arguments that are types or int/
bool literals, `argomentiPortabili`, the others become unknown because each unit has its own SMT
context), and a module generic class or func read with `LOAD_MODULE` keeps `modello`/`generica`
(`leggiModulo`), so `type of x` and `infer n of p` work in functions too. **Declared instantiations**: a value read
from such a slot (a module variable in a function, after a call, a loop head) or a parameter declared
`vector[int,10] a` (`valutaTipi` now evaluates `GENERIC_INST` of a module generic class, with literal
value arguments: before, `INT_CONST` in a parameter type stopped the whole unit) is nil (unless
`vector[...]!`, `Val`/`Var::istNonNil`) or an instance with that instantiation (`Val::istDich`): thanks
to `checkIstanziazioni` its only instantiation of the template, so `deduciModello` deduces the declared
values. `controllaInferenza` requires, for each pair of arguments that are both non-nil, equal values,
and, when no other parameter can deduce `n` (`ModelloParm::altro`: a type naming a parameter of the func
without being a model, e.g. `array[vector[T,n]]`, makes it approximate), that at least one is non-nil
(else `cannot infer ...: give its type arguments`); an obligation literally false is certain even on
approximate values. `valoreModello` also checks nil into a `vector[...]!` slot. An inferred call (a template without type arguments) of a
module generic func/proc with value parameters (`modelliFunz`, from `leggiModelli`: each parameter
written `C[..., n, ...]` with `C` a module generic class) gives the obligation `infer n of p`: the
values deduced from the arguments' instantiations must be equal (`refuted` on 10 and 20, as the
interpreter's `cannot infer n of proc m.p: 10 and 20`); a nil argument deduces nothing, an argument
of unknown instantiation makes it approximate, no known value: no obligation. **Stable module
variables** (`calcolaStabili`): a module variable that no code outside the module code can write
(no write by name or `@x` in func/proc/class bodies and `with` predicates, no `STOREX x`, no
`import` of a non-native module) is not made arbitrary by `effetti()` in the module unit, so
`v1 := vector[int,10]()` survives later calls (this also made `freccia_contratti.ver` prove more).
Tests: `test/verifica/inferenza_valori.cpl` (a module-level refutation: exit 1),
`test/verifica/inferenza_funzioni.cpl` (imported by `controesempi.cpl`). Callgrind: `fib(22)` 55.239.413 -> 55.239.478, method
loop 461.957.945 -> 461.957.986 (start-up only). A generic method infers value parameters too
(`func [T, int n] int m(vector[T,n] v)` in a class: module names in a method's signature, see
"Generic methods"). Not done: computed arguments, the implicit form (`n` not
declared), inference for constructors, a value fixed by `Init` (meaning B), strict inference for the
types inside a model. Fixtures: `test/parametri_valore.cpl`, `test/parametri_valore_err.cpl`,
`test/verifica/parametri_valore.cpl`. Manual: `docs/generici in cpl2.md` section 8.

The `verify` part of value parameters, the rule "at most one instantiation of each template per
hierarchy" and inference through conformance classes come from change verifica-parametri-valore.
Spec: `openspec/specs/contract-verifier` (plus a requirement each in `generic-classes` and
`generic-inference`); the change is archived as `2026-12-18-verifica-parametri-valore`.

**`inherited`** (change chiamata-ereditata): in a method, `inherited(args)` calls the version of the
same method defined in the **bases of the class the method is written in** (not the instance's
class: `A <- B <- D` with `B.area` calling `inherited.area()` runs `A.area` on a `D`, no recursion),
and `inherited.m(args)` any method of those bases; both on the current instance, with positional,
named, `@v` and `x!` arguments; a func gives its result (`Init` can call the base's `Init`).
Compiler: the scope of a class keeps its name and whether it has bases (`scopeNome`, `scopeBasi`),
the scope of a function its name and whether it is an attribute initializer; `emitInherited` emits
`LOAD_INHERITED "<Class> <method>"` or the counted errors `inherited outside a method` (module,
module func, class body, attribute initializer) and `inherited in a class without base classes`.
Runtime: `pcodeLoadInherited` looks the class up by name in `prg->modulo` (lexical like
`THISMODULE`; class names are constants) and pushes an `inheritedObj` (instance, class, method;
traced; `contestoPosizionale()` `nullptr`). Its `call`/`callPerNome` replace it on the stack with the
method found by `classObj::metodoDelleBasi` bound to the instance and call it; `load` (`LOADX`) gives
the bound method `m`; `store` is `inherited: names cannot be assigned`. `metodoDelleBasi` looks in
each base's own slot (already the version visible there, `expandBaseClasses`): `inherited: no base
class of <m>.C defines p`, `inherited: x is not a method`, `inherited: p is ambiguous in <m>.C: call
A1.p or A2.p` (two bases with different methods; the same method through two paths is fine; a base in
another module is named `<module>.<name>`).
**Qualified call** (change chiamata-base-qualificata): in a method of `C`, `X.m` / `X.m(args)` with
`X` written in `C`'s base list (dotted too, `m.A`) and not local to the method is the method of that
base bound to the instance (`d2.p(i)` in `class ddd(derivata, d2)`). Decided by the compiler:
`base_list`/`base_nome` record the bases as written (`scope::basi`, text of the `dottedid` from
`catenaInizia`/`catenaAggiungi`); `ref ::= ID` (`refCatenaInizia`) remembers the emitted range of the
name chain, and `ref ::= ref DOT ID` (`refCatenaPunto`), when the chain is the one just emitted and is
a base, replaces it with `emit_tronca` by `LOAD_INHERITED "<C> <method> <k>"` (`k` = position in the
base list) + `LOADX m`, and drops the chain from the class's used names (no `CLASSUSE X`). At runtime
the third field restricts `metodoDelleBasi` to `baseClasses[k]` (`inherited: <m>.X does not define
q`). Elsewhere (module, module funcs, attribute initializers, a class without `X` among its direct
bases: an indirect ancestor does not count) `X.m` is the old class access, same p-code. The frame and
`procObj::call` are untouched (callgrind: same `Ir` per call on `fib(22)` and a method loop); a
`LOAD_INHERITED` without operand (old p-code) is still `pcode not implemented`. `verify`: resolved
(change contratti-ereditati). Not done: choosing the base with multiple inheritance (`inherited(B1).p()`),
accessors of the base. Fixtures: `test/inherited.cpl` (+ `test/inherited_mod.cpl`, empty `.out`),
`test/inherited_err.cpl`, `test/verifica/inherited.cpl`.

Constants run (change variabili-const): `const T k := e, j := f` declares like `var` (promotion,
`--typecheck`, `name already in context`, `local` after the list) and makes each name constant;
every name needs a value (`constant 'b' needs a value`), `const` in a class body is a constant
attribute (see "Constant attributes" below), and `var T k := e, j := f const` is an exact synonym
(see "`const` at the end" below). The
compiler emits `VAR_STORE k` (or `BLOCK_VAR_STORE k.<n>`) followed by `CONST k` (pcode 80, the name
as operand, not in `pcodejump[]`), which marks the position in the context's **layout**
(the bit `FLAG_COSTANTE` of `layout::flag`, `mutable`: in a function frame the shared layout gets
the same bit at every call; `contextObj::costanteSlot`/`marcaCostante`; the same vector holds
`FLAG_LOCALE`, see "Local names"). **The const is deep** (change const-profondo, p-code 0.0.3): a
deep `CONST` (and `STORE_INIT`) also calls `congela()` on the value (virtual of `obj`, `cplobject.h`,
no-op by default): `arrayObj`/`dictObj`/`tupleObj` set their `congelato` bit (before recursing: cycles
stop) and freeze their elements; `instanceObj::congela` switches the instance to a private copy of the
class layout with `FLAG_COSTANTE` on every position (`contextObj::rendiTuttoCostante`), so every write
takes the existing cold flag branch (`storeDirect`, `flagStoreX`: `erroreCostanteIn` says `x: the
instance is constant and cannot be modified`), then freezes the materialized slots. Mutators test the
bit: `storeslice` of array/dict/tuple (`array: the value is constant and cannot be modified`), the
built-ins `Append`/`Insert`/`Remove`/`Clear` (`Append: the value ...`), `erroreCongelato` (cold);
`append()` itself is unchecked (`COMPR_APPEND`, `Keys`, variadics write fresh containers). A frozen open
container is never marked (`marcaContenitore` returns it as is). A 0.0.2 `.pcd` keeps the shallow
const (`profondo=false`, see the header paragraph). Callgrind: `fib(22)`/method loop/`o.x :=` loop
start-up only (+1.4k/+1.8k/+1.6k `Ir`), a loop of `a[1] :=` + `Append` +2 `Ir` per write. Kept
p-code: `test/pcd_vecchi/const_0_0_2.pcd`. Spec: `openspec/specs/constant-variables` (plus a requirement each in
`pcode-format` and `pure-functions`); the change is archived as `2026-12-19-const-profondo`. Not done: a `Freeze()` built-in (the copy is `Clone()`, change clonazione), `const`
parameters, `verify` modelling the freeze. **Invariant: no write by position (`STORE_LOCAL`,
`STORE_MODULE`, `STORE_REF_LOCAL`, the `STORE_LOCAL` fast path in `run()`) ever reaches a
constant**, so `storeSlot` checks nothing. The compiler guarantees it: the scope records constant
names (`scope::cost`) and every assignment that would compile by position is an error, `'k' is a
constant and cannot be assigned` (`assegna_id ::= ID ASSIGN`, `for_var ::= FOR ID ASSIGN`, the
`for each`/comprehension heads, `thismodule.k :=` through `assegna_x` and
`parserState::fineThismodule`) or `'k' is a constant and cannot be passed by reference` (`@k`);
names taken with `from` (`scope::est`) are always **assigned by name** (`STORE`), because the
compiler cannot know whether they are constant in their module. The interpreter checks only the
by-name paths: `contextObj::store` (so `STORE`, the fallbacks, `FOR_TO`/`FOR_NEXT`, the
interactive session, a name used before its declaration), `foreachLocale`, the `STOREX` cache
**hit** too (same line, different modules with the same position: +5 `Ir` per `STOREX`, measured),
`LOADREF` (`@k: a constant cannot be passed by reference`) and `FROM` (the copy stays constant);
the message is `k: a constant cannot be assigned` (`erroreCostante`, `noinline`/`cold`).
`BLOCK_VAR_STORE` redeclares a constant (a new loop turn). `svuota()` does **not** clear the bits
(it is on every call: +2/+3 `Ir` per call, measured); `aggiungi` resets the bit of a reused
position. **Any new pcode that writes by position must keep the invariant.** Not done: per-object
constant fields set by `Init`, deep const, `const` parameters. Fixtures: `test/costanti.cpl` (+
`test/costanti_mod.cpl`, `test/costanti_mod2.cpl`, empty `.out`), `test/costanti_err.cpl`.

**`const` at the end** (change const-in-coda, for sources written for `cpl`): `var T a := 1, b := 2
const` is `const T a := 1, b := 2`, everywhere (module, body, block, loop, class body: a constant
attribute), with the **same p-code byte for byte** and the same compile errors; `const` and `local`
go after the list in any order (`modif_var` in `cpl2.gram`, bit 1 local, bit 2 const, like
`modif_funz`), each at most once: `'const' is repeated` (also `const ... const`), `'local' is
repeated` (counted). Compiler only: no new pcode, no p-code version bump, interpreter and `verify`
unchanged. When lemon sees the trailing `CONST` the `var_list` actions have already emitted the
p-code of a `var`, so with a list open (`var_apri`/`const_apri` -> `varApri`, `parserState::
listaVar`) and not `inConst` they record each name (`declVar`: the name to mark, hidden `x.<n>` for
a block var, its scope, whether it has a value, its position, `ins` = where `CONST` would go, `store`
= the `STORE` line of an attribute's initializer interval), each write `controllaAssegnabile` would
check against `cost` (`scrLista`, with how many list names were declared then) and each class-`with`
initializer error (`withRinv`, printed at the end with the text that depends on the trailing
`const`). `varChiudi` (action of `vardecl`) with a trailing `const`: `constant 'b' needs a value`, the
assignment/`@` errors on a list name declared before the write, then `emit_cambiaPcode` turns each
attribute's `STORE` into `STORE_INIT` in place (one byte: binary format only) and `emit_inserisci`
inserts `CONST <name>` at each `ins`, **last to first**, shifting the list's `initInt` pairs
(`emit_ultimaLinea` is shifted by `emit_inserisci` itself), and adds the names to `cost`. At that
point those are the only live buffer positions after an insertion point: **a new position kept by the
parser while a `var` list is open must be shifted in `varChiudi` too.** Diagnostics come at the end of
the declaration, so with several errors in one declaration the order may differ from `const` in
front. Fixtures: cases at the end of `test/costanti.cpl`, `test/costanti_classe.cpl`,
`test/nomi_locali.cpl` (+ `test/nomi_locali_mod.cpl`), compile errors in `test/costanti_err.cpl`.
Spec: `openspec/specs/constant-variables` (plus a requirement in `local-names`); the change is
archived as `2026-12-16-const-in-coda`.

**Constant attributes** (change costanti-attributo, it replaced costanti-classe): `const T k := e,
...` in a class body, outside methods, is an attribute like `var` — the initializer runs **per
instance**, before `Init`, in text order with the `var` ones, seeing `this`, earlier attributes,
methods, module names and type parameters, and an error stops the construction — that can no longer
be assigned afterwards. Compiler (`varInitChiudi`): the same `campi.init` interval as a `var`, but
`STORE_INIT k` (153, not in `pcodejump[]`) instead of `STORE k`, `VAR k` + `CONST k` in the class
body (so the class layout has `FLAG_COSTANTE` from the start) and the name in the class scope's
`cost`. `STORE_INIT` (`pcodeStoreInit`) writes into `istanzaThis()` ignoring the bit
(`instanceObj::inizializzaCostante`: materializes like `storeDirect`, then `storeSlot`, so
promotion and `--typecheck`; `noinline` and away from `storeDirect`, because another `storeSlot`
caller there already broke its inlining); the compiler emits it only inside `campi.init`, a dotted
name the source can neither write nor call, and it is **not** in `pcodeRiscritto` (it names an
attribute, never a comprehension variable). Every other write goes through the existing checks:
`k := v` in a method, `Init` included, is the compile error `'k' is a constant and cannot be
assigned` (`controllaAssegnabile`), `o.k :=`, `this.k :=`, `C.k :=` the runtime error `k: a
constant cannot be assigned` (`storeDirect`, the `STOREX` hit, `contextObj::store`). The value is
given **only in the declaration** (`constant 'k' needs a value`); `C.k` read from the class is
`nil`, as for a `var`; `local` works as for `var`; a derived class declaring the same name is the
attribute error `class <m>.D: attribute 'k' already defined in base class <m>.C`; inside a class
`with` it is `a constant attribute cannot be inside a with` (counted). No p-code version bump (one
new pcode). Callgrind: `fib(22)` 55.296.140 -> 55.296.309, a method/attribute loop 467.144.253 ->
467.144.434 (start-up only). `verify`: `STORE_INIT` is opaque (row in `effetto()`). Not done: a
value assigned in `Init` (`deptypes.cpl` §2), redefining a constant attribute in a derived class, a
compile-time error for `this.k :=`, a constant read from the class (use a module `const`). Spec:
`openspec/specs/constant-variables` (the change is archived as `2026-12-14-costanti-attributo`). Fixtures: `test/costanti_classe.cpl`,
`test/costanti_classe_err.cpl`.

**`var default`** (change var-default): `var default T a, b` starts each name from the empty value of its type (`0`, `0.0`, `false`, `""`, a new `[]`/`{}`,
`2001-01-01`, midnight: the values of the old `cpl`), and `Save` skips such an attribute while it still has it (`nil` and `-0.0` are written; `Retrieve`
is unchanged: a missing attribute keeps its initializer). `default` is contextual: `passaToken` gives `TOK_DEFAULT` only right after `var`. The compiler
does not know aliases, so the interpreter picks the value (`valoreVuoto`, `eVuoto`, `tipoNudo`, before `codificaStringa`). P-code (no version bump, none
in `pcodejump[]`): `EMPTY x` (167, pushes the value above the type) + `VAR_STORE`/`BLOCK_VAR_STORE x`; in a class `VAR x`, `DEFAULT x` (168: checks the type,
adds the name to `classObj::vuoti`, inherited in `calcolaInizializzatori`; a set and not a layout flag, which would send every `STOREX` to its slow
branch) and in `campi.init` `EMPTY_OF x` (169), `STORE x`, `POP`. Other types: `x: type m.C has no default value`. Compile errors: `a default variable
cannot have a value`, `'default' and 'const' cannot be used together`, the class-`with` initializer error. An omitted empty container gets no `O<n>`
number and loses sharing (one already written in the same `Save` is `O<n>`). **A new base type needs a case in `valoreVuoto` and `eVuoto`, and in
`valoreVuoto` of `verify.cpp`.** `verify`: exact value, `EMPTY_OF` counts as a literal initializer (`costruzioneNota`), fixed obligation `default of x` (0 or -1
only). `traduci.c`: a constant or an empty literal; `misto.c`: scalars in C++, else a step. `elaborate`: `var default ? x` is left (`no initial value`). Callgrind:
start-up only (+400 `Ir`). Not done: a chosen default value (the old `cpl` allowed `var default int i := 7`), classes, `HasDefaultValue`. The old
sources in `cpl/cpl.zip` write a different file format (change fine-valore-e-file-cpl, after "Serialization"). Fixtures:
`test/var_default.cpl`, `test/var_default_err.cpl`, `test/verifica/var_default.cpl`. Manuals: `docs/tipi in cpl2.md` 3.1, `docs/classi in cpl2.md` 1.2,
`docs/moduli in cpl2.md` 4.2. Spec: `openspec/specs/default-variables` (plus requirements in `value-serialization`, `contract-verifier`,
`native-translation`); the change is archived as `2026-12-25-var-default`.

Declared names are constants too (change nomi-dichiarati-costanti): the names declared by `func`,
`proc`, `class`, `type`, `enum`, the symbol an `import` adds, and in a class the methods and class
`enum`s (in the class, its instances and the derived classes); `var` attributes stay assignable.
Same rules and messages as `const`. No `CONST` is emitted and the p-code is unchanged: the
declaring pcode marks the name itself right after `add` (`marcaCostanteNome`, in `makeProcOrFunc`,
`CLASS`, `TYPEDECL`, `ENUM`, `IMPORT`), so old `.pcd` files get the rule too. **Keep the `add` call
in those pcodes**: a `dichiaraCostante` wrapping `add` left `add` with fewer direct callers and gcc
inlined it into `initParms` (+0.7% `Ir` on `fib(22)`, measured). `expandBaseClasses` copies the bit
to an inherited member; `instanceObj::storeDirect` (a bare member name written in a method, `o.m
:=` missing the cache) checks it, after materializing: +5 `Ir` per attribute write from a method,
measured (calls unchanged). Compiler: `nomeCostante()` adds the name to the top scope's `cost`
(`funcname`, `procname`, `classname`, `importid_list`, `emitEnum`, `emitTipoAlias`, no p-code), and
`controllaAssegnabile` also rejects, in a method, a non-local name in the `cost` of the enclosing
class (a method or enum of the class itself; inherited ones are caught at runtime). A callback is a
variable: `var any cb := f`, then `cb := g`. Fixtures: `test/nomi_costanti.cpl` (+
`test/nomi_costanti_mod.cpl`, empty `.out`), `test/nomi_costanti_err.cpl`.

**Module search** (change cartella-lib): native modules, the folder of the importing module, the folders of `--path`/`-p` (repeatable, `CLI_LISTA` in `cli.c`; also in `verify` and `elaborate`), `lib/` beside the real executable (missing `lib`: nothing).
**`ricerca.cpp`** (included by the three programs) is the only place that knows where the executable, its sibling programs and `lib` are, and turns a name into a file: a folder has the module if the `.pcd` **or** the `.cpl` is there, and the search stops there (owner's
decision). The folders are `sys::radici`, absolute from the start (so `os.Cd` does not matter); a module belongs to root 0 (the program) or k, `sys::origini` keeps root and file per full name, `guardiaCartella` also restores `sys::radice`. The full name starts from the
root in which it was found (`lib/tui/lista` is `tui.lista`). Two files with one full name: `module tui is already loaded from p/tui.pcd, cannot load .../lib/tui.pcd` (owner's decision); one file reached from two roots is one module with the first name. `module local`
between different roots compares the real folders. Without extra folders messages are as before (one place tried). `verify`: `caricaModulo` repeats `sys::loadModule` (**change both**), `Modulo::radice`, `esito` 4 = name already used. `elaborate` does not copy library
modules, passes `--path` on and reads their p-code for `cercaPericolosi` (`guardaLibreria`). Compiler and p-code unchanged. Callgrind: start-up only. Tests: `make && ./lib_test.sh [<interpreter>]` (needs `python3`; installs cpl2 in a temporary folder; random layouts
against a Python model, interpreter and `verify` compared: `SEME=2 GIRI=500` for others). Not tried on Windows. Manual: `docs/moduli in cpl2.md` 7.1. Spec:
`openspec/specs/module-search` (plus requirements in `interpreter-modules`, `jit-compilation`, `value-serialization`, `contract-verifier`, `elaborate-tool`, `local-modules`); the change is archived as `2026-12-27-cartella-lib` with one open task, the check on Windows.

**Imports with dots** (change import-con-punti; owner's decision, 2026-12-30): `import geo.base` makes the module usable as `geo.base` (it used to be the symbol `base`): the importer gets the constant `geo`, a `cartellaObj` holding `base`; `import geo.altro` adds to the same one. It belongs to
the importer. If the module `geo` is imported too, in any order, the `cartellaObj` wraps it (`modulo`): names of both, and a clash is `import geo.base: module geo already has a name 'base'` (`importaIn`). **An import symbol may now be a `cartellaObj`, not a `moduleObj`: use `moduloDi`.** An internal module inside it is reached only
by the code of its importer (`daChiImporta`). `observer geo.base.e`, `reads geo.base` take the dotted name (`nome_puntato`); `from` is unchanged. P-code `0.0.5`, same pcodes: a `.pcd` up to `0.0.4` with a dotted `import` is rejected (`compiled when 'import a.b' defined 'b' instead of 'a.b': recompile the source`; `--jit` recompiles it), the
others run as before. `verify`: a `Modulo` with `cartella`, `reale`, `di`, built by its own `importaIn` (**change both**); whoever uses `Val::simbolo` passes through `nomeDiCartella`, a written dotted name through `moduloScritto`. In the compiler `importDichiara` declares the first component once. Not done: `import a.b as x`. Tests:
`moduli_test.sh` (`punti*`, `pun/`), the random layouts of `lib_test.py`, whose model has the symbols too. Manual: `docs/moduli in cpl2.md` 2.1. Spec: `interpreter-modules` (plus requirements in `interpreter-pcodes`, `pcode-format`, `local-modules`, `contract-verifier`, `function-effects`, `event-observers`, `native-modules`); the change is archived as `2026-12-30-import-con-punti`.

**Local modules** (change moduli-locali): `module local` (also `module local native auto`; first statement, not with `--repl`;
`moduloLocale` in `parser.c`) emits `MODULE_LOCAL` (164, no operand, a no-op) at the start of the p-code; `loadPcd` sets
`pcodeProgram::locale` (`moduleObj::interno()`). No version bump: other sources emit the same p-code. `IMPORT`/`FROM` pass the
importer (`interpreter.prg->modulo`) to `sys::loadModule(name, chi)`; `controllaModuloLocale` allows it when the module's
directory (`pre`, full name up to the last dot) is `theSys.prefisso` (same directory) or the importer's full name (the façade
`geo.cpl` of `geo/`), else `module geo.base is local to geo`: checked on every import, cached modules too, before running or
caching it. `Retrieve` passes no importer: no check. The symbol of a local module gets `FLAG_LOCALE` in the importer (or in its `cartellaObj`), so
it follows the rules of local names; `from geo.base import f` and `type geo.base.punto
punto` expose names. The directory is relative to the main program: `./cpl2 geo/prova` may import `base`. Imports only go
down, so a module in `geo/sub/` cannot reach `geo/base` at all. `verify`: `Modulo::interno`, a fixed `import geo.base refuted`
with the interpreter's message, the symbol in `Modulo::locali`; read modules are not verified, so their own forbidden imports
show only when verifying them. Not done: a list of allowed importers. Tests: `moduli_test.sh` (`test/moduli/zona*`, `loc_*`,
`nat*`). Manual: `docs/moduli in cpl2.md` 2.6. Spec: `openspec/specs/local-modules` (plus a requirement in
`contract-verifier`); the change is archived as `2026-12-24-moduli-locali`.

**Local names** (change nomi-locali): `local` after a `var`/`const` list or after the parameters of a
func/proc makes the names reachable **only as bare names**, never with a dot. In a class the methods
of the class and of derived classes use them bare (`x`, `p()`); `o.x`, `altro.x` (another instance of
the same class), **`this.x`**, `C.x`, read, write or call, are the runtime error `x is local to class
<m>.<C>` (the class of the object reached, so `this.x` on an inherited member names the derived
class). In a module the module's code uses them bare; `q1.x`, `q1.x := v`, `q1.f()`, `thismodule.x`
and `from q1 import x` are `x is local to module q1` (names listed before it in the `from` stay
declared). `v.Dict` skips them; `inherited()`/`inherited.m()` reach a local method of the base
(`inheritedObj` does not go through `instanceObj::load`). `local` is allowed only at module level
outside blocks and in a class body: elsewhere `'local' is allowed only at module level and in a class
body` (counted). The compiler also rejects `this.x` in a method and `thismodule.x` (and `this.x`
outside classes) on a name its scope already knows as local (`scope::locali`): `'x' is local: use the
bare name` (counted; `fineThis`/`fineThismodule`, checked in `refCatenaPunto` and `controllaStoreX`).
P-code: `LOCAL "<name> <name> ..."` (79, not in `pcodejump[]`) emitted **after** the declaration
(`varLocaleChiudi` with the names collected by `var_list`, after `CONST`; `funzioneLocaleChiudi` after
`ENDFUNC`/`ENDPROC`/`ABSTRACT`); the `local` of a declaration is a bit of `modif_var` (with the trailing `const`, change const-in-coda) and emits nothing. A `LOCAL`
without operand (old p-code) is still `pcode not implemented`; sources without `local` emit the same
p-code. Runtime: `layout::costante` became `layout::flag` (`FLAG_COSTANTE`, `FLAG_LOCALE`;
`flagSlot`/`costanteSlot`/`localeSlot`/`marcaFlag`), copied by `expandBaseClasses`; `pcodeLocal`
marks the names in the module or in the class being built (instances share the class layout), else
`local is allowed only at module level and in a class body`. **No check on bare names**: the check is
only on the dotted paths. `LOADX` hit: `localeSlotHit(cachePos)` (no bounds check: `flag` is never
shorter than `nomi`, `aggiungi` and the frame layout of `makeProcOrFunc` grow them together — keep it
so); `STOREX` hit: the existing one-byte test now covers both bits (`erroreFlagStoreX`, cold); a miss
on a positional context (`controllaLocale`, by layout, also not yet materialized members) before
`load`/`store`; `classObj::load`/`store` when not `inCostruzione` (`C.x`; after `ENDCLASS` only
`LOAD_PARTIPO` without an instance reaches it by name, never for a local); `FROM`; `nomiDefiniti`.
`erroreLocale(intern, contextObj*)` is `noinline`/`cold` and builds the message from the virtual
`descriviLocale()` itself: building the `std::string` in `LOADX` gave it a stack-protected frame on
every execution (~+10 `Ir` per `LOADX`, measured). Callgrind (start-up included): `fib(22)`
68.535.319 -> 68.538.481; a loop of 2 method calls 569.990.472 -> 570.993.769 (~+2.5 `Ir` per
`LOADX`); a loop of `c.x`, `q.y`, `c.x :=` 332.720.079 -> 335.124.022 (~+4 `Ir` per dotted access).
`verify`: `LOCAL` is a no-op (it used to stop the unit as `unsupported LOCAL`). Not done: read-only
through accessors (`var T x local` + `get_x` is still `x is both a member and an accessor`), local
type parameters, a `.ver` for `verify` (`test/verifica/` has no `local` case: it needs `z3`). Spec:
`openspec/specs/local-names` (plus a requirement each in `defined-names` and `interpreter-modules`;
the change is archived as `2026-12-12-nomi-locali`). Fixtures: `test/nomi_locali.cpl` (+
`test/nomi_locali_mod.cpl`, empty `.out`), `test/nomi_locali_err.cpl`.

**Class states** (change stati-classi): in a class body `with <cond> [Name] ... end` (nestable)
declares a **state**. The condition is compiled like a method body (`withClasseApri` opens a
function scope over the class, as `varInitApri`) and wrapped **in place** into the hidden func
`BOOL_TYPE FUNC with.<k> ENDPARM ... STORE_RESULT POP ENDFUNC` (`withClasseTesta`; `k` counts the
class's withs from 1; dotted name: never inherited, not in `Dict`), followed by `CLASS_WITH "<k>
<parent k> <line> [Name]"` (149). A method inside the block starts with `STATE_PRE "<Class> <k>
<method>"` (151, emitted by `corpoApri` before the `old` saves and the `pre`s), a `var` inside it is
followed by `GUARD "<k> <names>"` (150, after `LOCAL`); none in `pcodejump[]`. The condition may
call only **pure** funcs and methods: its calls carry the `P` flag (change funzioni-pure, see "Pure
functions"), so a non-pure callee is `<f> is not pure` on the `with` line. Compile errors (counted): `Init cannot be inside a with`, `an attribute
inside a with cannot have an initializer`. Runtime: `CLASS_WITH` fills `classObj::stati` (`k` ->
parent, line, name) and, with a name, declares the constant member `Name` whose value is a
`statoType` (class + k, genre `STATO`); `cercaStati()` at `ENDCLASS` before `expandBaseClasses`
takes each own `with.<k>`. `classObj::statoVale(k, ist, interp)` (`noinline`) evaluates the chain
from the outermost, calling each `with.<k>` as a `methFuncObj` on the stack like
`eseguiInizializzatori`, and returns the first false `k` (0 = in state); a non-bool is `with: the
condition is not a bool: <v>`. Messages: `<method>: the instance is not in state <m>.<C>.<Name>`, or
`... not in the with state of line <n> of <m>.<C>` for an unnamed one (the first false state of the
chain; the line of a `STATE_PRE` error is the method's declaration). **Implicit pre**: `STATE_PRE`
finds the class by name in `prg->modulo` like `LOAD_INHERITED` (a template resolved on the instance)
and checks only at entry, so a transition inside the body works; every way of calling goes through
it (dotted, bare, method value, `inherited`). **Type**: `C.Name` (also through an alias, `type
pila[int] pi` then `pi.Piena`) is a type: `statoType::contieneValore` = the class plus, with an
interpreter, the chain (a probe sees only the class); `accettaSottotipo` = a state of the same class
equal or nested; `classObj::accettaSottotipo` accepts its derived classes' states. So `is`, `switch
type`, `-c` on parameters and generic constraints (`func [T<C.Pronto>]`) work; the answer is the one
of the moment. **Predicate**: in `instanceObj::loadDirect` a class slot that `statoDiClasse()`
(virtual in `obj`, `cplobject.h`) gives `true`/`false` from `leggiStato` and is **never
materialized**; `o.Name := v` is `Name: a constant cannot be assigned`, and `storeDirect` now checks
the flags **before** materializing. **Guarded attributes**: `GUARD` marks `FLAG_GUARDATO` (4) in the
class layout (inherited with the other bits) and `classObj::guardie` (name -> k);
`instanceObj::storeDirect` and the `STOREX` hit (`flagStoreX`, it replaced `erroreFlagStoreX` and
returns after a passed check) call `controllaGuardia` (the declaring class from `origini`): `<attr>:
the instance is not in state ...`. Reads are free. Write order matters in a transition (`status`
first, then `mode`; on close `mode` first). **Redefinitions**: `makeProcOrFunc` sets
`procObj::protetto` when the body has `STATE_PRE`; in `expandBaseClasses` a protected own method
replacing an inherited one is `class <m>.D: p redefines a method inside a with: a redefinition can
only widen the state` (an unprotected redefinition is always fine). A name already declared is
`<x>: name already in context`. `verify`: `CLASS_WITH`/`GUARD` no-ops, `STATE_PRE` opaque and part
of the head (`testaFine`), `with.<k>` a unit like others. Cost: classes without `with` emit the same
p-code (all fixtures byte-identical); callgrind `fib(22)` 68.540.024 -> 68.541.098, method loop
604.009.426 -> 604.007.134, `o.x :=` loop 283.159.377 -> 283.159.201; a protected call or write
costs ~1.330 `Ir` per chain level (the hidden call). No p-code version bump (new pcodes only). Not
done: `verify` obligations `state of f`, `CALL <n> V`, declared transitions, narrowing after `if
f.Opened`, sub-states declared by a derived class, native types, a recursion guard (a condition
calling a method of its own state recurses forever). Fixtures: `test/stati_classi.cpl`,
`test/stati_classi_err.cpl`, `test/verifica/stati_classi.cpl` (its `.ver` written without z3: the
only obligation is on an approximate path; same result with z3 4.8.12 and 4.13.3). Design notes: `stati.cpl`.
Spec: `openspec/specs/class-states` (plus a requirement in `contract-verifier`); the change is
archived as `2026-12-13-stati-classi`.

**`state` and `switch state`** (change istruzione-state): `state f.Opened[, g.Closed]` is a kind of `assert` that takes only states (a contract, checked like `assert`;
messages name the object as written); `switch state e` has `case Opened, Closed` (bare state names) and `case nil`; no `else` means no branch, not an error.
**`state` is contextual**, not reserved: `passaToken` gives `TOK_STATE` only at the start of a statement followed on the same line by a name or `this`
(`seguitoDaNome`), or after `switch`; `state := 1`, `state.x`, `state(1)` are the variable. P-code (no version bump, neither in `pcodejump[]`): `<object> STATE
"<State> <text>"` (174, pops) and `CASE_STATE "<label> <State>"` (175, jumps like `CASE_TYPE`, the selector stays); an optional message, one for the whole statement (`state a.X, b.Y : "text"`, change messaggio-di-state: `stateMessaggio` in `parser.c`), is copied into every item, `<object> <message> STATE "X: a"`: the `:` after the state says that the message is on top of the
object, and it replaces the messages for a false state and for `nil`; a `switch state` without `else` ends with
`STATE "- <line>"` instead of `POP`, a mark for `verify` only. **States of `file.File`/`file.MemFile`**: `Opened`, `Closed`, `Readable`, `Writable`, accessors
(`get_Opened`...) and types (`file.File.Opened`: `statoFileType`, genre `STATO_FILE`, `theStatiFile`); **a new state of a native type goes in `statoOggetto`, in
`nativi/`, in `testiFirme`**. **The type of `result` is checked again at `ENDFUNC`** with `-c` (`controllaFineFunc`, it used to be only for `nil`): base types are skipped, so states,
`with` types and containers are what it catches; an old `.pcd` run with `-c` gets it too. `verify`: obligations `state f.X` and `switch state covers every state` (never
refuted), `type of result` at the end for a type that may stop holding, and that type is a fact after the call. A `File` has a mode (`modoIn`, `scriviModo`, `condizioneFile`):
genres `#file`/`#memfile` with `$k` for a state, state versions 5 (mode written), 6 (a `Done` that touches files), 7 (a loop that touches no file: `cicliFile`); obligations `pre
of File.Read`... **A new method of `File` that needs or changes the mode goes in `condizioneFile`/`effettoFile`.** `misto.c` leaves both pcodes to the interpreter; `hashIstr` and
`hashFunz` hash state and text, not label nor line. Callgrind: `fib(18)` 9.876.116 -> 9.881.548, method loop 55.287.237 -> 55.292.660 (start-up only); with `-c`
12.110.041 -> 12.416.452 and 64.149.550 -> 64.874.972. Random programs run by an interpreter that collects at every allocation: `stati_casuali.py <first seed> <count> <dir>
<interpreter> [<verify>]` (60 of them in `verify_test.sh`). A program that uses `Retrieve` anywhere forgets the modes at every `LINE` (`effettiDeiDone` = 2: a loaded module may have a
`Done`), so nearly all its `pre of File.*` are `not proved`. Not done: that case, narrowing a variable's type after `state`, a state in a container or an attribute for files, states of
generic classes and of other modules in `verify`. Fixtures: `test/state.cpl`, `test/state_err.cpl`, `test/verifica/stati_istruzione.cpl`. Manuals: `docs/stati nelle classi.md`
7.1, 7.2, 8, `docs/moduli in cpl2.md` 4.2, `docs/verify in cpl2.md` 5.4. Spec: `openspec/specs/state-statement`, `state-switch` (plus requirements in
`class-states`, `file-module`, `type-checking`, `contract-verifier`); the changes are archived as `2026-12-25-istruzione-state` and `2026-12-26-messaggio-di-state`.

**Pure functions** (change funzioni-pure): `pure` after the parameters of a func/proc/method, where
`local` goes (both allowed, any order, each once: `'pure' is repeated`; nonterminal `modif_funz`,
bit 1 local, bit 2 pure, `modificatoreFunzione` in `parser.c`; `pure` is reserved, `TOK_PURE`).
**Compiler** (only in the body of a pure function: `scope::pura`, the top scope): `a pure func|proc
cannot have reference parameters` (at `pure`), a bare name read must be local, a member of the class
(a method), a type parameter, or a module name in `cost`; a module variable is `'x' is a module
variable: a pure func cannot read it` (`controllaLetturaPura`, from `emitAccessoNome`; a name the
module has not declared yet goes to `puriDiff` and is checked by `controllaPuriDifferiti` at the end
of the source, without the line text). A name taken with `from` (`est`) is a copy, constant only if
it was in its module, which the compiler does not see; so before the read of such a name, and of a
name not declared yet, it emits **`PURE_READ x`** (154, not in `pcodejump[]`): at runtime, if the
module of the code (`prg->modulo`) has `x` and the slot is not constant, `'x' is a module variable:
a pure func cannot read it` on the line of the read (a name the module does not have, a built-in,
passes). `riscriviCoda` drops it when a comprehension head variable replaces the name; `verify`
treats it as a no-op; a write to a non-local bare name (`controllaAssegnabile`,
so `:=`, `for`/`for each` heads) or `this.x :=` (`controllaStoreX`) is `'x' cannot be assigned in a
pure func`; `@v` is `'@v' cannot be passed in a pure func`; `?` (position of a `?` first in its
statement) and `thismodule` (and `this` outside classes) are errors too. In a pure method `this`
is a read-only parameter (fields read, not written). `corpoApri` emits **`PURE`** (152, no operand,
not in `pcodejump[]`, no-op) as the first pcode of the body, before `STATE_PRE`. **Calls in a pure
context get the `P` flag** (`emitCall(parserState*, int)`, `contestoPuro`): the body of a pure
function, the condition of a class `with` (`scope::chiamatePure`, set by `withClasseApri`), the
expressions of `pre`/`post`/`assert`/`assume` anywhere (`parserState::inContratto`, raised by
`pre_apri`/`post_apri`/`assert_apri`/`assume_apri`). Typed constructors keep `CALL <n>`. **Runtime**:
`makePCode` builds the `CALL` it would build without `P` and wraps it in `pcodeCallPura` (internal
code `P_CALL_PURA` 252, never emitted: with `P_CALL` the fast path of `run()` would skip the check),
whose `exec` asks the callee `obj::chiamataPura()` (virtual, `cplobject.h`, default `false`) before
the arguments are bound, else `erroreNonPuro` (`noinline`/`cold`): `<name> is not pure`
(`nomeChiamata()`, virtual). Pure: `procObj::pura` (set by `makeProcOrFunc` on `PURE`, copied by
`methObj`/`methFuncObj`/`unbound*`), `cppFunc::pura` (from the lexical `bi_puro`: `true` at file
scope, `false` in `NATIVE_MODULE` (time, file), in `NATIVE_METHODS(File)` and for `typecheck`, in
the namespace `impuro_typecheck`; container mutators stay pure; `math` is a pure native module,
`NATIVE_MODULE_PURO`, change modulo-math), `metodoLegato` (its `cppFunc`),
`arrayType`/`dictType`, `classObj` (no initializers and `Init` absent or pure), `templateObj::pura`
(`PURE` between `FUNC` and `ENDFUNC`, set by `pcodeGenericFunc`), `templateLegato`, `inheritedObj`
(the method it would call). `expandBaseClasses`: a non-pure redefinition of a pure method is `class
<m>.<C>: <f> redefines a pure method and must be pure`. `verify`: `PURE` row in `effetto()` and
no-op in `passo()`, `P` does not stop resolving a call. A `.pcd` compiled before has neither `PURE`
nor `P` and runs as before (no purity checks). Cost (callgrind): `fib(22)` 68.541.158 -> 68.545.492,
method loop 604.007.194 -> 604.011.326 (start-up; `procObj::call` differs only in vtable offsets);
a `P` call ~51 `Ir` more than a plain one (check, `PURE`, no fast path). **Not done**: mutation of
objects (`a[i] :=`, `o.x :=` on another object, `Append` on a parameter), implicit calls in a pure
context (accessors, `Slice`/`Storeslice`, `Eq`, `with` type predicates, implicit state pre, attribute
initializers), reading another module's variables through `q.x`, `pure` in written func types, `reads`/`modifies`, effect inference. Known limit: in a
pure method an inherited field named like a module variable is reported as the module variable; in
the interactive session names of earlier pieces are accepted. Fixtures: `test/funzioni_pure.cpl`,
`test/funzioni_pure_err.cpl`, `test/verifica/funzioni_pure.cpl`. Design notes: `purefunctions.cpl`.
Spec: `openspec/specs/pure-functions` (plus a requirement each in `class-states`, `function-contracts`,
`assert-statement`, `assume-statement`, `pcode-format`, `contract-verifier`); the change is archived
as `2026-12-13-funzioni-pure`.

Contracts run (change contratti): `pre <cond> [: <msg>]` and `post <cond> [: <msg>]` only at the
**start of a func/proc/method body** (blank and comment lines allowed), `assume <cond> [: <msg>]`
wherever `assert` is, and `result` is readable in a func body (`LOAD_RESULT` ->
`obj::leggiRisultato()`, virtual, `funcVars` returns `result_value`, anything else throws `result: not
inside a func`). `require`/`ensure` are gone (plain names now). `PRE`/`POST`/`ASSUME`
(132) are `pcodeAssert` with another `code`: `pre failed`, `post: <msg>`, `assume failed`,
`<x>: the condition is not a bool`. The **head** is checked on tokens, not in the grammar (blank
lines are `stm ::= EOL` and a head rule conflicts): `testaCorpo()` in `passaToken` opens it at the
EOL of a statement starting with `func`/`proc` without `abstract` (or `begin`, see below) and
closes it at the first statement token that is not `pre`/`post`; a `pre` with the head closed is
`'pre' must be at the start of a func, proc, method or begin block` (counted, p-code still
emitted). **A `post` can also be at the end** (change post-in-coda): with the head closed, a `post`
whose innermost open block in the scanner's block stack (`tracciaBlocchi`, `cimaCorpo`) is `func`,
`proc` or `begin` opens the **tail** (`parserState::coda`, depth and position of its first `post`);
then only other `post`s and the `end` at that depth are allowed, anything else is `'post' must be
at the start or at the end of a func, proc, method or begin block` on the tail's first `post`
(reported when the next statement arrives, so without the source line); a `post` elsewhere (in an
`if`, a loop, at module level) is the same error at once. A tail `post` is the same p-code as a head
one (both are moved to the end in text order, head first), sees the same names (the body's
variables too, by name), and `verify` finds it like the others; every fixture compiles to the same
`.pcd` (the change is archived as `2026-12-15-post-in-coda`). **No runtime machinery
for `post`**: there is no early exit from a body, so the compiler emits each `post` where it is
written (`post_apri` records the start and emits a `LINE` of the post's line, `postChiudi` the end)
and `contrattiChiudi()` (in the `funcdecl`/`procdecl` actions, before `ENDFUNC`/`ENDPROC`) moves the
ranges to the end with `emit_rotate` (`spostaInFondo` keeps the other recorded ranges up to date).
This is correct for good: a body is left only at `ENDPROC`/`ENDFUNC` or by an exception, because
`return`/`break` are excluded from the language by design. `old.x` (`ref ::= OLD DOT
ID`, only while `parserState::inPost`, else `'old' can only be used in a post condition`) declares
the hidden local `old.x` (a dot: the source cannot write it) and emits, the first time, `ANY_TYPE,
<read x>, VAR_STORE old.x, POP` — read in the head, so it sees parameters (by reference too),
module names and fields, not body locals — which `contrattiChiudi` moves to the start of the body
(`corpo_eol` records it: after `IMPLEMENTS`/`LOCAL`, before the `pre`s); then `LOAD_LOCAL old.x
<pos>`. The value is saved, not a copy of the content. Frame layout and compiler positions agree
(hidden names are declared before body vars, the saves come before them in the text). Functions
without contracts emit the same p-code as before. Not done: turning off only some contracts (laws of abstract
funcs are tests, see "Laws and tests"). The calls in a `pre`/`post` (and in `assert`/`assume`) carry the `P` flag: the callee must be
pure (`<f> is not pure`, see "Pure functions"). A short form on the signature line is the arrow `A >>
B` (see "Contract arrow"). Fixtures: `test/contratti.cpl`, `test/contratti_err.cpl`, `test/post_coda.cpl`,
`test/post_coda_err.cpl`, `test/verifica/post_coda.cpl`.

**Separate bodies** (change corpi-separati): a func/proc/method signature ending with `...` (after the
modifiers, `<f>` and the arrow) declares it; `... func f` / `... proc C.m` at module level, later in the
same source, gives the body up to `end` (only the name: no signature, type parameters or state).
Compiler only: no new pcode, no version bump, interpreter and `verify` unchanged. `...` is one token
(`TOK_PUNTINI`, used by variadics too: `. . .` is a syntax error; `0...` is `0` and `...`).
`corpoSospendi` (reduction of `... freccia PUNTINI`) detaches from the buffer what follows `corpoApri`'s
frame start (arrow contracts, `old` saves: `emit_stacca`), keeps it in `parserState::corpi` with the
function's scope, the frame's intervals (relative) and `old` names, and emits `ENDFUNC`/`ENDPROC`,
`LOCAL`, `IMPLEMENTS_FUNC`; `dest` is the position right before `ENDFUNC`. `corpoRiprendi` reopens the
class scope (closed classes now keep theirs in `classeSospesa::sc` until the end of the source) and the
function scope, puts the piece back at the end of the buffer; `corpoRipresoChiudi` runs
`contrattiChiudi` and detaches the body at once, so no other position moves. `inserisciFineSorgente`
(it replaced `inserisciClassUse`) inserts bodies and `CLASSUSE` from the last position to the first.
**Whoever moves already emitted p-code that may precede a `dest` must update `corpi[].dest`** (today
only `campiInitChiudi`). Errors (counted): `f has no body: '... func f' is missing` (`corpiMancanti`, in
the `start` action; with `--repl` the piece is incomplete instead, exit 2), `f already has a body`, `g is
not declared with '...'`, `f is declared as a func`. The body sees the module names declared up to
where it is written, so assigning a constant declared in between is a compile error, not a runtime one.
Checked by moving every body of the fixtures to the end of the file: same p-code for 1174 functions,
apart from `LINE`, `LOAD`/`LOAD_MODULE` and `PURE_READ`. Not done: repeating the signature in the body
(lemon conflict for funcs), bodies in another file, `law`/`event`. Fixtures: `test/corpi_separati.cpl`,
`test/corpi_separati_err.cpl`, `test/verifica/corpi_separati.cpl`. Manuals: `docs/parametri in cpl2.md`
2.5, `docs/classi in cpl2.md` 1.8. Spec:
`openspec/specs/separate-bodies`; the change is archived as `2026-12-23-corpi-separati`.

**Descriptions of the internal modules** (change moduli-descrittivi): a source whose first statement is
`builtin module <name>` (`builtin`, `file`, `ipc`, `math`, `os`, `param`, `socket`, `term`, `time`, `zip`: `moduliInterni[]` in `parser.c`) describes a
module written in C++ (`socket` too). It holds only signatures ending with `native` (after the modifiers and the arrow),
`const T x native`, `type` aliases and classes made of such signatures; only there `class str`/`array`/
`dict`/`tuple`/`date`/`datetime`/`clocktime`/`generator` is allowed. `module` and `native` are reserved words. Compiler
only: no pcode, no version bump, interpreter and `verify` unchanged; **no `.pcd` is written or touched**
(`sorgenteDescrittivo` looks at the start of the file before `main` opens the `.pcd`; `parse()` drops the
buffer when `parserState::descrittivo`, so stdin mode prints nothing). What a description may contain is
decided on tokens (`descrittivoToken`, called by `passaToken` before `testaCorpo`): the first token of a
statement at module level or in a class, and a `func`/`proc`/`const` line ending without `native`. Errors
(counted): `a builtin module can only contain declarations`, `'x' is not a builtin module`, `'builtin module'
must be the first statement`, `a 'native' constant is allowed only in a builtin module`, `class 'str' is allowed only in
a builtin module`, `'builtin module' is not allowed in the interactive session`. A source without the header
named `file`, `math` or `time` gets a note (not counted): `note: 'math' is a built-in module: import math
never reads this file`.
The descriptions are `nativi/<module>.cpl`; after each signature a comment in a fixed form: description, one
`<parameter>: ...` line each, `ritorna: ...` for a func, `esempio: <code> -> <output>`, `errore: <code> ->
<message>`. **A new or changed built-in goes there too** (and in `testiFirme` of `verify.cpp`); a new native
module also in `moduliInterni[]`. `make && ./nativi_test.sh` checks that every signature (defaults included),
name and module is described and equal to the real one, that every parameter is described, and runs the
examples with `./cpl2 -c`. Not checked: `pure` and the contracts of the arrow (documentation only:
`verify` does not read them, it keeps `condizioniBI`). User modules in C++: see "Native libraries". Fixtures: `test/moduli_descrittivi.cpl`, `test/moduli_descrittivi_err.cpl` (compile-only).
Manual: `docs/moduli in cpl2.md` section 4. Spec:
`openspec/specs/builtin-descriptions`; the change is archived as `2026-12-23-moduli-descrittivi`.

**Native libraries** (change librerie-native): `native` at the end of a signature (after modifiers and arrow)
of a module func/proc puts its body in C++, in the library beside the `.pcd` (`geo.so`, `geo.dll`); `native ...`
also has a cpl2 body (`... func f`), run when the library is missing. Boundary types: `int`, `float`, `bool`,
`str`, with or without `!`, written directly. **Compiler** (`nativoControlla`, `nativoFirma`, `nativoChiudi`,
`nativoSospendi`, `nativoRiprendi`, `nativoPost` in `parser.c`): the signature is read back from the emitted
p-code (`emit_leggi`/`emit_precedente`, from `firmaPos`). Body: `[PURE] NATIVE_ARGS n` (162), `old`s, `pre`s, `NATIVE
"<L|-> f <signature>"` (163), cpl2 body, `LABEL L`, `post`s. In a fallback body `NATIVE` is inserted when the body
closes, after the last `pre` of the head (`cornice::finePre`). No version bump (new pcodes only).
`cpl2-comp --native x.cpl` also writes `x_native.h` and `x_native.cpp` (`raccordoNativo`; a file whose first line
is not the generator's is never overwritten); the `.pcd` is the same. **Interpreter**: `libreria.cpp`
(`#include`d like `jit.cpp`, no dependency on the interpreter, no `windows.h`) opens the library once per
process; `collegaNative` (in `caricaModulo` and `benchPcd`, after `loadPcd`) compares every signature and sets
`pcodeNative::funzione`: a missing or different function uses the cpl2 body (a note on stderr, silent when the
whole library is missing) or, without one, the module is not loaded. `NATIVE_ARGS` always checks the arguments,
also without `-c` (error on the caller's line: `posizioneErrore::delChiamante`). `cpl2_native.h` is the C
interface plus the C++ helpers used by the generated file: results and errors go through callbacks that copy at
once. `--no-native` runs the cpl2 bodies. **Loading code is `noinline,cold` on purpose**, and so is `registra`:
otherwise gcc changed the inlining of `run()` and `initParms` (+1/+2% `Ir` on `fib(24)`; now 141.718.289 ->
141.719.466, start-up only). `verify`: `NATIVE` without a cpl2 body gives any value of the declared result type,
and the call has no effects when the contracts call nothing (`soloNativa`); a fallback body is verified, but no
`risNonNil` summary is learned from it. Not done: containers, dates, instances, `@`, variadics, generics,
methods, compiling the library from `--jit`, translating a cpl2 body with containers (scalar bodies: see "Translation to C++"). **Not tried on
Windows.** Tests: `make && ./native_test.sh` (needs a C++ compiler), `test/native.cpl` (no library: the cpl2
bodies), `test/native_err.cpl` (its commented cases are run by `native_test.sh`), `test/verifica/native.cpl`,
`native_riserva.cpl`. Guide: `docs/librerie native in cpl2.md`. Spec:
`openspec/specs/native-libraries` (plus a requirement in `builtin-descriptions`); the change is archived as
`2026-12-23-librerie-native` with one open task, the check on Windows.

**`cpl2-comp --build x.cpl`** (change native-build, `costruisci.c`, included by `parser.c` after `traduci.c`): `--native`, then
`$CXX -std=c++17 -O2 -shared -fPIC [-Wl,-z,defs] -I <dir of compiler> [x.cpp] x_native.cpp $CPL2_CXXFLAGS -o x.tmp<pid>.so` and a
`rename` onto `x.so`: a failure leaves the old library, and a program using it goes on (rewriting a mapped `.so` in place
is a bus error). `x.cpp` only when some func has a hand-written body (missing: `cannot open x.cpp: the C++ body of 'f' goes
there`). `CXX`/`CPL2_CXXFLAGS` go to the shell unquoted, paths quoted. Headers: the directory of `argv[0]`, else `PATH`,
symlinks followed. A failure is `x.cpl: C++ compilation failed: <command>`, one error. `--native` alone never runs the C++
compiler, nor does `--jit`. **`native link "sqlite3", "z"`** (change librerie-da-collegare), a statement of the module, adds `-lsqlite3 -lz` at the end of that command, after `CPL2_CXXFLAGS`; no p-code, no fingerprint. `link` is contextual. Names go to the shell unquoted: `nativoLibreria`
accepts only letters, digits and `_+-.`, never a leading `-`: **keep it so**. The development package is needed to compile (owner's decision, 2026-12-29), so there is no form with the exact file name. Example: `lib/sqlite.cpl`. The change is archived as `2026-12-29-librerie-da-collegare` with one open task, the check on Windows. Tests: "--build" in `native_test.sh`. The `_WIN32` branches were never tried on Windows. Spec:
`openspec/specs/native-build`; the change is archived as `2026-12-24-native-build` with one open task, the check on
Windows.

**Translation to C++** (change traduzione-cpp): `native auto` at the end of a signature (body below, up to `end`, or
`native auto ...` with `... func f`) is `native ...` whose C++ body the compiler writes. `auto` is not reserved:
`nativo_auto ::= NATIVE ID` checks the name (`nativoAuto`: `after 'native' only 'auto' or '...' is allowed, not 'x'`).
The `.pcd` is that of `native ...` plus a fingerprint in the `NATIVE` operand (`f func int! (int!) #3f2a91c0`; no new
pcode, no version bump). **`traduci.c`** (included by `parser.c`; `improntePcode` before `emit_flush`,
`traduciTutte` from `raccordoNativo`) translates the **p-code**, not the source: an abstract run on types (`int`,
`float`, `bool`, `str`, nil or not; fixed point over the labels), stack slots become C++ variables, labels `goto`s.
Anything else calls `no(reason)`: `x.cpl:<line>: native 'f': cannot translate: <reason>`, an error counted only with
`--native` (no C++ files, the `.pcd` is good). In `x_native.cpp` each func is `cpl2_tr::body::f` and
`cpl2_tr::checked::f` (contracts around it: calls between translated funcs go there, as in cpl2). Semantics are those
of `-c`: **a new or changed operator, `str` method, `math` function or error message must be changed in the
translator's headers too**: `cpl2_testo.h` (UTF-8, `str` methods, `At`..., printing floats) and `cpl2_math.h` are
**shared** by interpreter and generated code; `cpl2_auto.h` (`cpl2::rt`: checked int operations, `nv<T>` = value or
nil, errors with their line, `fp-contract=off`, `#error` with `-ffast-math`) only by generated code; `biTab` in
`traduci.c` lists the built-ins. A new pcode in a body needs a case in `percorri` (default: not translatable) and must
be hashed by `hashFunz`. Fingerprint: body, contracts, constants and called native funcs, not lines, labels nor hidden
numbers; `collegaNative` compares it (`native 'f': the cpl2 body has changed: the cpl2 body is used`, a note).
**Interface version 2** (`cpl2_native.h`): `cpl2_call2` starts with `cpl2_call` and adds `raise(ctx, line, value,
message, n)`, so line and value of an error arrive (`erroreTradotto`, `noinline,cold`); a generated file declares 2 only
with a `native auto`, else 1. A body ending with `result` nil returns nil and `ENDFUNC` checks it. Known differences: a
func called before its declaration runs works in C++, the sign of a printed `nan`, old error lines after moving a
func without rebuilding. Fixed in passing: `<`/`>` between strings compared `compare()` with -1/1 (`"a" < "c"` was
`false`): `test/uguaglianza.cpl`. Callgrind: `fib(24)` 141.719.478 -> 141.719.954, method loop 248.147.150 ->
248.150.401 (start-up only). Tests: `native_test.sh` (examples, `test/native_auto.cpl` with and without library,
fingerprint, `test/native_v2/` = generated files and headers of version 2, **never regenerate them**, messages of
`test/native_auto_err.cpl`, 12 random programs from `traduci_casuali.py <seed> <dir> [funcs]`, `SEMI="100 101"` for
others), `test/verifica/native_auto.cpl`. Containers came with change contenitori-cpp (next paragraph). Not done: dates, `try`, module
variables, methods, generics; not tried with clang nor on Windows. Guide: section 16 of `docs/librerie native in
cpl2.md`. Spec: `openspec/specs/native-translation` (plus requirements in `native-libraries`); the change
is archived as `2026-12-24-traduzione-cpp`.

**Containers in `native auto`** (change contenitori-cpp): `array[T]`/`dict[T]` of `int`/`float`/`bool`/`str`, nested, with or without
`!`, as parameters, results and locals (hand-written `native` funcs still take scalars only; owner's decision, as is not
translating `Values`). **`traduci.c`**: a stack entry/variable has its letter (`a`, `d`) plus `const tipoT* ct` (element
structure; `aperto` 1 = a literal surely open, 2 = maybe, 0 = marked); only a literal may change C++ class (`arriva`,
`unisciT`, `cast`); every arrival in a slot goes through `convertiT` -> `cpl2::rt::adatta` (check, mark, promotion);
stack slots of containers are by name (`slotNome`), scalar output is unchanged. One C++ class per letters: the `!` belong to
the object (`ogg::tipo`, interned `tipoR`), so writes are checked at run time (`elemento`). **`cpl2_contenitori.h`** (included by
the generated file only when used; needs `ankler/unordered_dense.h` through `-I`): reference-counted `array<T>`/`dict<T>`,
no cycles since types have finite depth. A received array is copied in pages of 16 on first touch (`carica`) and changed
pages are written back at the end, also on an error (`confine::chiudi`); a received dict is not copied, each operation calls the
interpreter; one C++ object per interpreter object per call (`confine::oggetti`), so aliases stay aliases. **Interface version
3** (`cpl2_native.h`): `cpl2_call3` = `cpl2_call2` + `cpl2_containers`, a table of functions on container numbers
(`contInfo`...`contCheck` in `interpreter.cpp`, all cold, objects held by `contenitoriNativi`); a generated file declares 3 only
with a container in a `native auto` signature. A mark with `with` element types reaches the library as its base type plus
`CPL2_CHECKED`: writes then ask the interpreter (`check`; an error raised inside the predicate is kept in `sollevata` and
rethrown with its own line) and so does `Clone` (`clone`). A frozen open container (`const any K := [1]`) stays open and is
judged element by element; its `Clone` is open. **A new or changed array/dict method, message or marking rule must be
changed in `cpl2_contenitori.h` and `chiamaMetodo` too.** Fixed in passing: `(f := 1) / 2` with a float `f` gave 0.5 in translated
code (cpl2 leaves the int on the stack: 0); `dict.Keys()` filled an array the GC did not see yet and could crash any
program (now held by a `lockgc_ptr`; end of `test/dict_methods.cpl`). Callgrind: `fib(24)` 141.719.973 -> 141.720.525,
method loop 248.150.406 -> 248.150.982 (start-up only). Tests: `docs/native/contenitori.cpl` + `uso_contenitori.cpl`,
`test/native_contenitori.cpl`, `test/native_v3/` (**never regenerate it**), `test/verifica/native_contenitori.cpl`, messages in
`test/native_auto_err.cpl`, random programs with shared containers from `contenitori_casuali.py <seed> <dir> [funcs]`
(`SEMIC="100 101"` for others). Not done: two-collection `for each`, constant containers, `is` on a container; not tried
with clang nor on Windows. Guide: section 16 of `docs/librerie native in cpl2.md`. Spec:
`openspec/specs/native-translation` (plus requirements in `native-libraries`); the change is archived as
`2026-12-24-contenitori-cpp`.

**Objects in `native auto`** (change oggetti-cpp): every body is translatable; `native auto` also on methods, generics, `class
... native auto` (all its methods with a body) and `module native auto` (first statement; every func, proc and class;
`segnoAuto`/`moduloAuto`/`classeAuto` in `parser.c`). **`misto.c`** (included by `traduci.c`) translates a body the pure
translator refuses (`scegliModo` tries the pure one first: its C++ is unchanged byte for byte): simple values in C++
variables, objects on the interpreter's stack (entry `O`) or in the frame, where the GC sees them; `P` = a C++ pointer to
an object that is also in the frame. Each instruction is tried with the pure code (`semplice`, nested `setjmp`), else
`m.passo(k)` runs the k-th p-code of the body (**`numeraCorpo` and `preparaM` must number alike**: every pcode after
`NATIVE` up to its label, `LINE` excluded). `effettoP` is the stack effect table: **a new pcode needs a row there** (else the
body is `cannot translate`, the only case left). Attributes with a known simple type are read and written through a
per-site cache (`cpl2_site`); a method body using neither frame nor steps is called directly (`diretta`, decreasing fixed
point) when the object's class has exactly that body (`corpoDiretto`: same module, no invariants, no state). `try` is a C++
`try` with `m.preso`. **Interface version 4** (`cpl2_native.h`): `cpl2_call4` = `cpl2_call3` + `cpl2_objects`, implemented in
`oggetti.cpp` (included by `interpreter.cpp`, everything `noinline`); `cpl2_oggetti.h` is the C++ side, only for generated
code. Assignments in a translated body are checked also without `-c` (`checkAcceso`), code it calls is not. Fingerprint `#m...`:
the body plus the module's schema (names and types of attributes, variables, results). A note (`3 of 4 instructions run in the
interpreter`) when steps are more than half, only with `--native`/`--build`. `verify`: a `native auto` body counts as a cpl2
body (summaries too). Known limits: a redefinition in another module with a different result type stops the C++ caller with a
type error; a tiny method called from untranslated code may be slower (creation of 1M nodes 0,38 -> 0,43 s; visit of 5M nodes
0,69 -> 0,16 s). Callgrind: `fib(24)` 141.725.307 -> 141.726.104, method loop 248.166.596 -> 248.167.886 (start-up only).
`CPL2_STACK_CHECK=1` at compile time makes the generated code check the
stack height after every instruction. Tests: `docs/native/lista.cpl`, `conti.cpl`, `uso_lista.cpl`; `test/native_oggetti.cpl`;
`test/native_v4/` (**never regenerate it**; now, like `v2` and `v3`, it proves the refusal); every fixture of `test/` with `module native auto` in front of it, inside
`native_test.sh`; random programs with classes from `oggetti_casuali.py <seed> <dir> [methods]` (`SEMIO="100 101"` for
others); `test/verifica/native_oggetti.cpl`. Not done: module-level code, tried only with g++, not on Windows. Guide: section 16 of
`docs/librerie native in cpl2.md`, `docs/classi in cpl2.md` 11. Spec: `openspec/specs/native-translation` (plus requirements
in `native-libraries` and `native-build`); the change is archived as `2026-12-24-oggetti-cpp` with one open task, the check
on Windows.

**Objects under construction and the GC** (2026-12-24): an object no root reaches must be locked (`lockgc_ptr`) before anything
else is allocated. Fixed: a `procObj` being declared (`lock()` in its constructor, then `pcodeProc`/`pcodeFunc`), the type
arguments deduced by an inferred call (`templateObj::istanzia`, only past the cache), an `int` promoted to `float` for a
built-in (`builtinArgs::promossi`; ~+190 `Ir` per promoted argument, nothing otherwise). `tipo` has no virtual destructor:
`eliminaTipoAstratta`. To look for others, collect at every allocation: `c++ -g -O1 -pthread -DGC_MIN_OBJS=1 -DGC_PERCENT=0
interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib/libzcpl2.a` (with `-fsanitize=address,undefined` it names the object) and run the fixtures with it: all have the usual
output (`dict_methods` takes minutes with the sanitizer). Do it after adding code that allocates in several steps.

**Questions `=?` and `elaborate`** (change elaborazione): `=? "phrase" [ok|ko|ask #8hex]` is the first statement of a body (func,
proc, method, separate body) or `begin`, before `pre`/`post`: a question about that code. `=?` is one token only at the start of a
statement (`TOK_DOMANDA`; `TOK_IMPRONTA` only in such a statement, so `#...#` dates are untouched); the position is checked in
`testaCorpo` (`domandaMale`). P-code: `QUESTION "<verdict|open> <written|-> <computed> <phrase>"` (165, no effect, not in
`pcodejump[]`, no version bump). **`domande.c`** (included by `parser.c` after `traduci.c`) computes the fingerprint on the p-code at
the end of the source: phrase, body, contracts, module constants, type aliases, enums and funcs named, recursively; a called func
with its own `=?` counts with signature, contracts and phrase only. **A new pcode whose operand names something of the module must be
hashed in `hashIstr`.** `traduci.c` and `numeraCorpo` skip `QUESTION`: the C++ and the library fingerprint are the same without it.
`verify` (`stampaDomande`) lists the questions that are not `ok` and prints `verify: questions: ...`; counts and exit code don't change.
**`elaborate.cpp`** is the only program that calls an assistant (`--assistant`/`CPL2_ASSISTANT`, no default: the command gets the whole
source, so **never run a real one without the user's consent**). It has its own small scanner (`analizza`: statements, bodies, blocks;
**a new block keyword or comment form must go there too**), copies the program and the imported modules to a temporary directory, sends the
request on stdin, parses the answer (`leggiRisposta`: `verdict`, `comment`, `head`, `at`, `after`, `code`), builds the new source
(`applica`: for a `=?` it can only add lines), compiles, runs `verify` and `cpl2 -c --no-native --laws` (`prova`: 10 s, 2 GB; not
when `file` is used, unless `--run`) and accepts or rejects (`giudica`), 3 answers at most. Marks are done from the last to the first;
verdicts carry a temporary fingerprint, replaced at the end by the computed one; one write with `rename`, only if the source has not
changed. `-?` becomes the code under an open `=?`, or a `begin` block in the middle of a body; inside an expression it is left. Fixed in
passing (`traduci.c`): `for int i := -n to n` in `native auto` lost the start when it was a computed value (its stack slot was
overwritten by the end). Not done: `=?` on modules, checking laws on altered code, a time limit on Windows. Tests: `make &&
./domande_test.sh` (fingerprints, errors), `make && ./elaborate_test.sh` (fake assistants, no network, needs `z3`), `test/domande.cpl`,
`test/domande_err.cpl`, `test/verifica/domande.cpl`. Tried once with a real one (2026-12-24,
`claude -p --safe-mode --tools ""`, three funcs); agents with tools (`opencode run`) roam the disk even from an empty directory.
`--line n --answer <file>` (change skill-elaborate) applies an answer already written, one attempt, same checks (`rejected: ...`, exit 1);
`--line n --code` prints the code without question and comments. The skill `.claude/skills/cpl2-elaborate/SKILL.md` uses them:
**whoever changes the answer format or the options updates the skill too**. Manual: `docs/elaborazione in cpl2.md`. Spec:
`openspec/specs/code-questions`, `elaborate-tool`, `elaborate-skill` (plus a requirement in `contract-verifier`); the changes are archived
as `2026-12-24-elaborazione` and `2026-12-24-skill-elaborate`.

**Questions on classes** (change domande-classi): `=?` may be the first line of a class body (after the header; not inside a class `with`), about the
whole class; `-? "phrase"` may be the **only** line of a class body (`'-?' must be the only statement of a class body`: `scope::nMembri`, counted by
`membroClasse` in every `classcmd` action: **a new kind of class member must call it**). In `testaCorpo` the `EOL` of a `class` line sets `primaIstr` to 2
(`domandaClasse`). `TODO` goes into `campi.init` (`classeDaScrivere`), so the declaration runs and construction fails. No new pcode, no version bump; `QUESTION`
sits after `INHERIT`/`IMPLEMENTS`. **Fingerprint** (`hashClasse` in `domande.c`): header, members, bases and `<I>` classes of the module (`contaBasi`); a method
with its own `=?` counts with signature, contracts and phrase; a base with its own `=?` counts without method bodies (contracts come from `theDomandeMet`, filled
by `corniceApri` for every method of a class with a question); `CLASSUSE` and the line numbers inside `CLASS_WITH`/`CLASS_INVARIANT` are not hashed (**nor may those
of a new pcode be**). **`test C for each`** accepts a generic class (`eseguiTest`: `templateObj` of genre `CLASSE`; laws of `<I>` classes are not looked up).
**`elaborate`**: a class is a `Unita` of type `'c'`, the parent of its methods; `metodoDi`/`rigaDi` include separate bodies. Answer: `head invariant`, `at <line>
pre|post` (header of a method), `after law s.n(...)` without a condition + body + `end law` (funcs too); the `code` of a class holds only members
(`controllaMembri`). `ok` on a class needs an executed `test C for each` and no law skipped by all of them (`giudica`). Fixed in passing: `test f for each` with `no
laws` counted as a run test; new laws were inserted inside an existing law with a body. Tests: `test/domande_classi.cpl`, `domande_test.sh`, `elaborate_test.sh`
(`caso_classe_*`), `test/verifica/domande.cpl`. Not tried with a real assistant. Not done: `-?` beside other members or at module level. Manual:
`docs/elaborazione in cpl2.md` 3.1. Spec: `openspec/specs/code-questions`, `elaborate-tool`, `elaborate-skill`, `law-tests`; the change is archived as
`2026-12-24-domande-classi`.

**Deduced types** (change deduzione-tipi): `elaborate` replaces the `?` that is the type of a variable (`var`, `const`, attributes, heads of loops, comprehensions,
quantifiers) with the type of its value, before the marks and without an assistant; `--types` does only that. `any` is never touched: the p-code is the same
(`ANY_TYPE`), so only `elaborate` (`tipiIgnoti`, on tokens, which now carry line and byte) tells them apart. The types come from **`cpl2-verify --types`**:
`Val::idxTipo` is the `ANY_TYPE` of a type value, `scriviVal` writes a value's type as source (possible tags asked to the solver), `registraTipo` collects them at
`VAR_STORE`, loop heads and `campi.init`; `Val::sugg` (declared result of an unresolved call, union of a slot) and `idxCompr`/`comprTipi` (comprehensions) are read
only there. **A new `Val` that knows its type otherwise needs a case in `scriviVal`.** No `!` at the top level (`?!` gives `T!`). `deduciTipi` works in rounds (a type
makes others known); a replacement stays only if the source compiles and nothing new is `refuted`, nor a `type of x: mismatch` (`nonEntra`: a write no
non-nil value can pass, also on approximate paths); a failing group is halved. Fixed in passing in `verify`: a comprehension's container kept the empty
literal's elements (`var array[str] a := [x for each int x in b]` had no obligation), `Keys()` was `array[str!]`, a union parameter could be a value of no
alternative (`limitaUnione`). Not done: `?` without a value, parameters, `array[?]`, funcs, accessors, mismatches of generic instances on approximate paths.
Tests: `caso_tipi*` in `elaborate_test.sh`, `test/verifica/deduzione_tipi.cpl`. Manual: `docs/elaborazione in cpl2.md` 3.2. Spec:
`openspec/specs/elaborate-tool`, `elaborate-skill`, `contract-verifier`; the change is archived as `2026-12-24-deduzione-tipi`.

**Invariants** (change invarianti): `invariant <cond> [: <msg>]` (`invariant_stm` in `cpl2.gram`:
`invariant_apri ::= INVARIANT`, `inv_colon ::= COLON`, both `stm` and `classcmd`; it used to emit
`COMMENT`). **Loop invariants** go at the head of the body of `while`/`for`/`for each`/`repeat`:
`testaCorpo` (token level) sets `parserState::testaCiclo` at the `EOL` of a statement starting with
`while`/`for`/`repeat` and clears it at the first statement token that is not `invariant` (blank and
comment lines don't count), and records the position of each `invariant` (`invRiga`...) with
`invCiclo`. The loop actions keep a stack of open loops (`cicloApri`/`cicloChiudi`, `struct
cicloInv`: `dest` = buffer position right after the `LABEL` of the test, from `while_tok`, `for_head`
and `foreach_head` through `foreachloop::testaPos` set by `foreachTesta`; `-1` for `repeat`).
`invariantApri` (`contrattoApri`: calls get `P`) records the start, the `LINE` of the invariant's line
included (`emit_ultimaLinea`); `invariantChiudi` emits `INVARIANT 1|2` (158, `pcodeAssert` with code
`P_INVARIANT`, not in `pcodejump[]`) and `LINE <loop line>` (`rigaPrima(dest)`), then `emit_rotate`
moves the piece to `fine` (after the earlier invariants), so it runs every time the test does: before
`while`'s condition, before `FOR_TEST`, before `FOREACH_NEXT` (in a `for each` the first time the
variable has no element yet: `nil` if declared in the head). For `repeat` the pieces stay in the body
and `until_tok ::= UNTIL` (`ripetiInvarianti`) moves them right before the condition, with the `LINE`
of the `until` line after them. Not at a loop head and not in a class: `'invariant' must be at the
start of a loop body or in a class body` (counted, p-code dropped with `emit_tronca`). Runtime
messages: `invariant failed`, `invariant: <msg>`, `invariant: the condition is not a bool: <v>`.
**Class invariants** (outside methods): compiled like the condition of a class `with`
(`invFunzApri`/`invFunzChiudi`: function scope over the class, `chiamatePure`, `inizializzatore`):
the hidden func `ANY_TYPE FUNC invariant.<k> ENDPARM <cond> STORE_RESULT POP ENDFUNC` (and
`invariant.<k>.m` for the message, opened by `invariantDuePunti`), then `CLASS_INVARIANT "<k> <line>
<1|2>"` (159; `scope::invConta`). Inside a class `with`: `an invariant cannot be inside a with`
(counted). Runtime: `pcodeClassInvariant` appends to `classObj::invariantiPropri`; at `ENDCLASS`
`cercaInvarianti` (before `expandBaseClasses`) takes the own hidden funcs, `calcolaInvarianti` (after
`calcolaInizializzatori`) builds `invarianti` (each base's list without repeats, then the own ones) and,
when not empty, marks every non-constant position of the class layout with `FLAG_INVARIANTE` (8).
`invariantiValgono(ist, in, chi)` (`noinline`) calls each hidden func as a `methFuncObj` on the stack
(like `statoVale`): `<chi>: the invariant of line <n> of <m>.<C> is false` or `<chi>: invariant:
<msg>`. Checks: after construction (`costruisci`, after `Init`, which is bound as a plain
`methObj`/`methFuncObj` so it does not check on its own exit; the no-`Init` path of
`classObj::call`), `chi` = the class's short name; on the exit of a method called **from outside** the
instance: every bound method is created by `nuovoMetodoLegato` (materialization in
`instanceObj::loadDirect`, `legaMetodo`, `metodoDelleBasi`, `templateLegato::lega`), which gives
`methObjInv`/`methFuncObjInv` when the instance's class has invariants; their `call`/`callPerNome`
check after a normal return when `in.context->istanzaThis()!=inst` at the call (`chi` = the method);
after an external write of an attribute (`storeDirect` and the `STOREX` hit test the flag byte they
already read; `instanceObj::dopoScritturaInvariante`, `noinline`/`cold`, checks when
`interpCorrente->context->istanzaThis()!=this`, `chi` = the attribute). Errors are on the line of the
call/construction/write (the hidden func's own run has returned). Classes without invariants emit the
same p-code and get plain `methObj`s. Callgrind: `fib(22)` 55.032.821 -> 55.033.996, method loop
(`c.inc()`, `c.get()`) 490.867.813 -> 491.872.197 (~+1 `Ir` per call/field access: one more flag test
and the `invarianti.empty()` test at materialization), `o.x :=` loop 811.765.672 -> 810.771.735.
`verify`: `CLASS_INVARIANT` no-op (the hidden funcs are units like `with.<k>`); `INVARIANT` is an
`assert`-like row; at a loop head (`LABEL` in `teste`) `Esec::invarianti(label)` recognizes the pieces
right after the `LABEL` (`LINE`s, an expression found with `inizioEspressione`, `INVARIANT`, `LINE`;
anything else, e.g. a quantifier, stops the search) and `eseguiInvarianti` runs them through a
recursive `esegui` with `modoInv` 1 (obligation `invariant`, always listed with `--all` like `assert`) on the entry state, then after the havoc
with `modoInv` 2 (hypothesis only: `obbligo` records nothing, every real evaluation is an entry or
end-of-turn state), and a backward `GOTO` runs them with `modoInv` 1 before closing the path; the
`repeat` pieces and the unrecognized ones are an obligation plus hypothesis where they are. No p-code
version bump (new pcodes only); all fixtures without `invariant` compile to the same `.pcd` (except
`test/test_stm1.cpl`, whose class `invariant` was a `COMMENT`). Not done: `verify` on class
invariants of generic classes and other modules (change invarianti-classe-verify, see "`verify`"), writes through `@x` or shared containers, `old` in an invariant, invariants of `begin`.
Fixtures: `test/invarianti.cpl`, `test/invarianti_err.cpl`, `test/verifica/invarianti.cpl` (its refuted
`ingresso` runs in `controesempi.cpl`). Manuals: `docs/contratti in cpl2.md` 4.1, `docs/classi in
cpl2.md` 10, `docs/verify in cpl2.md` 5.3. Spec: `openspec/specs/loop-invariants`,
`class-invariants` (plus a requirement in `contract-verifier`); the change is archived as
`2026-12-19-invarianti`.

**`Sort`, `Compare`, generic laws** (change sort-e-compare): `a.Sort()` sorts in place by `<` (`nil` first, `nan` last) and returns the array; `a.Sort(f)` needs a func declaring `<Compare[X]>` (always checked, also without
`-c`: `confrontoPer`), with the elements of a marked array a subtype of `X`; `f` returns -1, 0 or 1. Own stable merge sort (`ordinaStabile`: an incoherent comparison ends and loses nothing, unlike `std::stable_sort`) on a copy written back at the end, so an error leaves the array
as it was. `Compare` is written in cpl2: **`predefiniti.cpl`, whose p-code `make` puts in `predefiniti.h`; commit both** (a new `PCODE_VERSIONE` needs it regenerated). `builtInContainer::load` loads it in a module of its own the first time the name is read
(`caricaPredefinito`, only where the name was `not found`), so programs without it pay nothing. **Generic laws**: `law [T] f.n(T a) ...` is the hidden func after a `GENERIC_FUNC` (no new pcode); the number of type parameters must be that of `f` (`sogTipi`, checked in `controllaLeggi`; a generic class
keeps plain laws). `contestoTipi::origine` remembers the template of an instantiation, and `leggiDiFunzione` instantiates the laws with its type arguments. `verify`: `Implementa::confronto` holds the p-code of `X`, `condizioneSort` gives `argument order of array.Sort` and `pre of array.Sort`; the length is
kept, the result is the same object, generic laws are skipped. `native auto`: a step of the interpreter. Callgrind: start-up only (`fib(22)` 55.610.619 -> 55.615.299, method loop 35.306.096 -> 35.310.283). Not done: bound methods as comparisons, a sort key, generic laws as hypotheses.
Tests: `test/ordinamento.cpl`, `test/ordinamento_err.cpl`, `test/verifica/ordinamento.cpl`, `make && ./sort_test.sh [<interpreter>]` (`predefiniti.h` up to date, compile errors, random arrays against Python: `ordina_casuali.py <first seed> <count> <dir> <interpreter>`). Manuals: `docs/tipi in cpl2.md` 5,
`docs/leggi in cpl2.md` 3.3, `docs/verify in cpl2.md` 5.4. Spec: `openspec/specs/comparison-functions` (plus requirements in `array-methods`, `function-laws`, `law-tests`, `contract-verifier`); the change is archived as `2026-12-26-sort-e-compare`.

**`begin` blocks** (change blocco-begin): `begin ["label"] <statements> end`, a statement allowed
wherever one is (module, bodies, nested), with `pre`/`post` at its head (`post` also at its end) and its own `old`. `begin`
is a reserved word (`TOK_BEGIN`, in `tracciaBlocchi`: `'begin' opened here has no matching 'end'`,
`--repl` exit 2). P-code: `BEGIN <label>` (143, label as operand, empty when absent), the body,
`ENDBEGIN` (144); both do nothing at runtime (`pcodeBegin`/`pcodeEndBegin`, not in
`pcodejump[]`): they mark the block for `verify`. The block is a block scope. Contracts use the same
machinery as functions, but the state is now a **stack of frames** (`parserState::cornici`:
body start, base index into `intervalli` and `oldNomi`, block flag, id): `corpoApri`/`beginApri`
push (`corniceApri`), `contrattiChiudi`/`beginChiudi` pop (`corniceChiudi`, which works only on the
frame's own ranges; the outer frame's ranges all lie before an inner frame's start). The block's
posts go to the end of the block, its `old` saves to its start right after `BEGIN`, before the
`pre`s. `old.x` in a block is `old.x.<id>` saved with `BLOCK_VAR_STORE` (a block in a loop saves
again every turn; distinct from the function's `old.x`; `nomeVisibile` hides the suffix). The posts
are compiled at the head, before the block's `var`s exist, so `beginChiudi` rewrites them
(`riscriviCoda`, shared with the comprehensions) with the hidden names of the vars declared
directly in the block: `post k = 5` then `var int k := 5` sees the final `k`. Same runtime messages as
function contracts; an exit by exception skips the posts. Programs without `begin` have the same
p-code. The head line takes the arrow too (`begin "label" A >> B`, see "Contract arrow"). Fixtures:
`test/blocco_begin.cpl`, `test/blocco_begin_err.cpl`.

**Laws and tests** (change leggi-e-test). `law <s>.<n>(<params>) <expr>` (module level only, `cmd`)
declares a law of the func, proc or class `s` **of the module** (before or after the law); the body
form `law <s>.<n>(<params>)` EOL statements, `post`s, `end` too. `law` and `test` are reserved words
(`TOK_LAW`, `TOK_TEST`). Compiler (`leggeApri`, `leggeParametri`, `leggeCortaApri`/`leggeCortaChiudi`,
`leggeCorpoChiudi`, `controllaLeggi` at the end of the source): a law is the hidden func
`law.<s>.<n>` declared in the module (`ANY_TYPE FUNC law.s.n`, result `any`, so a non-bool result is
the test's message, not a `-c` error), its parameters, then **the subject as the last parameter**
(`ANY_TYPE PARM s`: inside the law `s` is the implementation under test; parameter types are compiled
before it, so `Pila p` is the module's `Pila`). One-line form: the function scope is marked pure
(`PURE`, `P` calls, the pure-func name rules), `<expr> STORE_RESULT POP`; body form: a non-pure body
with the contracts frame of a function (`corpoApri`, `contrattiChiudi`), `TRUE STORE_RESULT POP`, at
least one `post` (`law s.n needs at least one post`). The scanner opens a `law` block only for the body
form (`tracciaBlocchi`: `leggeFase` follows the parameter list's brackets, the block opens if `EOL`
follows the closing `)`), `cimaCorpo` accepts `law` for tail `post`s. Compile errors: `law s.n is
already declared`, `law s.n: 's' is not a func, proc or class of this module` (at the end; the
subjects are the names `funcname`/`procname`/`classname` declare with only the module scope open,
`soggettoRegistra`; not checked with `--repl`), `a law parameter cannot be by reference, variadic or
have a default` (`parametroLegge` in those `pardecl` rules), `law s.n: a parameter cannot be named like
the subject`. **No new pcode for laws**: the laws of `s` are the names `law.s.*` of its module, in
layout order (`leggiDi`). **`<f>` on a func/proc**: `impl ::= impl_lt nomtipo_list GT` (`implApri`/
`implChiudi`): in a class `IMPLEMENTS n` as before; in a function the types' p-code is remembered and
`implFunzChiudi` (after `ENDFUNC`/`ENDPROC`/`ABSTRACT` and `LOCAL`) moves it after a new `LINE <signature
line>`, followed by `IMPLEMENTS_FUNC "n <name>"` (157): it used to be `IMPLEMENTS` inside the body,
failing at every call with `... is not a class`. `pcodeImplementsFunc` runs once at the declaration:
each value must be a `procObj` with `astratto` (set by `makeProcOrFunc` when the body is `ABSTRACT`),
`sottotipo(f firma, a firma)`, pure if the abstract is pure (`func m.h: m.g is not an abstract func or
proc`, `its signature does not fit m.distance`, `m.distance is pure, so its implementation must be
pure`), and is stored in `procObj::implementa` (traced). **An abstract is a nominal type**
(`purefunctions.cpl` 13.3): `makeProcOrFunc` gives an abstract `procObj` a `tipoAstratta` (genre
`ASTRATTA`, owned by `procObj::tipoA`, returned by `comeTipo()`; other procObjs keep `nullptr`, so they
pay nothing: same `Ir` on `fib(22)` and the method loop) whose values are the abstract itself and the
procObjs that reach it through `implementa` (`implementaAstratta`, recursive), plus `nil` as a leaf
type: `t1 f` as a parameter rejects, under `-c`, a func with the right signature but no `<t1>`; `is`,
`switch type` always. Method values (`methObj`) don't copy `implementa`, so they are never in it;
`verify` (2026-12-19, after a report on `pf.cpl`) knows it for the abstracts of the module: `dividiInUnita`
collects `astratteModulo` (FUNC/PROC ending in `ABSTRACT`) and `implementaModulo` (from each module-level
`IMPLEMENTS_FUNC "n name"`, the `n` loads before it; a type that is not a simple load makes it unknown);
`valutaTipi` turns a load of an abstract into `T_CLS` with `cls` `"@a"`, a module func value carries
`Val::di` `"&f"` (exact), and `derivaDa` answers `&f`/`@b` <= `@a` through `implementaAstratta` (an
instance or a genre is never in it), so `type of f` is proved/refuted like a class; calling a value whose
`di` is `"@a"` gives a value of `a`'s result type **or nil** (an implementation may not assign `result`,
and `-c` does not check an unassigned result), with the effects of a call; `=` with a func on the left
keeps its `operand` obligation. Test: `test/verifica/astratte_tipo.cpl` (its refuted case runs in
`controesempi.cpl`). An old `.pcd` keeps `IMPLEMENTS` in the body
and fails at the call as before. **`test`**: `test <f> for each [samples]`, `test <f>(args)`, `test
<f>(args) = value` (`cmd` only) compile to `TEST "<L|C|E> Lfine"` (155, inserted at the start by
`testChiudi` with `emit_inserisci`), each piece (the dotted name, every sample, argument, expected
value) followed by `TEST_SEP` (156), then `LABEL Lfine`. `pcodeTest` jumps to `Lfine` unless
`--laws`/`-l` (`leggiOpzione`) is on **and** `prg->nome` is the main program's module
(`theNomePrincipale`, set in `main`); otherwise the `noinline` `eseguiTest` evaluates each piece with a
nested `in.ciclo()` from its start (`TEST_SEP` sets `stop`, the value stays on the stack, seen by the
GC), errors caught like `pcodeTry` (`erroreDaEccezione`, stack/`context`/`prg` restored), and calls laws
and implementations by pushing callee and arguments and calling `call(n, in)` (like
`eseguiInizializzatori`). Laws of the subject: of each abstract in `implementa`, else of the func; for
a class of each class in its `<a>` (`conformita()`), else its own. Samples: one evaluation for the
types (`staIn` with `regolaIs`), then every combination, re-evaluating the chosen samples per case.
Messages on stderr (prefix `<module>:<line of the test>: `): `law s.n failed for f: a = 5, b = 7` (+ an
indented error message), `law s.n skipped: no sample of type int for v`, `test f: no laws`, `test f
failed: expected 4, got 3` / `: <error>`. Counters `theTestPassati`/`theTestFalliti`/`theLeggiSaltate`;
`main` prints `test: <p> passed, <f> failed[, <s> skipped]` on stderr when at least one test ran, and
returns 1 if one failed. `verify`: `IMPLEMENTS_FUNC` pops its types, `TEST` jumps to `Lfine` (the pieces
are never reached), units named `law.*` are skipped as units, but since change leggi-in-verify
(2026-12-20) the one-line laws of pure module funcs and pure abstracts are run as hypotheses on the
calls of their subject (see "Pure funcs and laws" in "`verify`"). Measured: `fib(22)` 54.857.584 -> 54.858.466 `Ir`,
the method loop 490.502.139 -> 490.505.633 (start-up only). Also fixed in passing: a tail `post` at the
end of an incomplete `--repl` piece was `'post' must be at the start or at the end ...` instead of
"incomplete" (exit 2). Not done: body-form laws as hypotheses in `verify` (one-line laws are, change leggi-in-verify, see "`verify`"), generated samples, examples with named/`@`/spread arguments,
laws of methods (generic classes: change domande-classi; generic funcs: change sort-e-compare), inherited laws. Fixtures: `test/leggi.cpl`,
`test/leggi_falliti.cpl` (compile-only, expected stderr in a comment), `test/leggi_err.cpl`,
`test/verifica/leggi.cpl`. Manual: `docs/leggi in cpl2.md`. Spec: `openspec/specs/function-laws`,
`function-conformance`, `law-tests` (plus a requirement each in `interpreter-cli`, `test-suite`,
`contract-verifier`); the change is archived as `2026-12-19-leggi-e-test`. The nominal type of an
abstract was added after a report on `pf.cpl` (a func with the right signature but no `<t1>` was
accepted as a `t1` parameter); extending it to non-abstract funcs was discussed and **rejected** by the
project owner (2026-12-19): a func with a body is not a type, `<g>` on it stays `... is not an abstract
func or proc`.

**Same signature, `not liskov`, `redef`** (change redef-e-liskov): a method that redefines one of a base, or implements one of `<I>`, keeps its signature (func or proc, names, types and
modes of the parameters, a default where the base has one; the result may be a subtype, added parameters need a default, `...`/`*` or a type that accepts nil); `Init` is excluded, of
generic methods the types are not compared. `class A(B) <I> not liskov` lets the derived classes narrow, and `redef T x, y` in a derived class gives an inherited attribute a narrower type
(same slot, the type is in the layout of the class, so writes made by the methods of the base are checked too; an attribute of an interface must have the same type). A member is
**bound** when at least one class above that has it is not `not liskov` (`classObj::vincolati`, name -> the class that binds it, `calcolaVincolati`). Checked at `ENDCLASS`, also without `-c`
(`restringi`, `checkFirma`, in `expandBaseClasses` and `checkImplementClasses`): calls cost nothing. P-code: `REDEF "x y"` (177, pops the type) and `LISKOV 1|0` (178, in **every** class,
after `INHERIT`/`IMPLEMENTS`); no version bump: **a class without `LISKOV` comes from an earlier `.pcd`, it is open and never checked** (`test/pcd_vecchi/restringe_0_0_4.pcd`, and
`restringe_derivata_0_0_4.pcd` over the recompiled `base_rg.pcd`). `liskov` and `redef` are contextual names; `class A liskov` (change liskov-facoltativo, `classeNormale`) gives the same p-code as `class A`. `LISKOV 1` is in no fingerprint (`hashIstr`, `hashSchema`): libraries and `ok` questions
of before stay good.
**`verify`**: `tabellaClasse` queues the type comparisons (`TabClasse::confronti`, in the interpreter's order; `prima` = those before the error already found) and `controllaTipiClasse` does them with
the same messages; an unmodelled type is `not proved`. Imported modules are now read before the units are built (`collegaImport` inside `dividiInUnita`), so parameters of type `q.C` are known.
`classeTermine`: the class of an object is a fixed SMT predicate per class, with the implications between classes (`is` twice gives the same answer). `chiamataNonEsatta` (receiver of a non-exact class): a
bound method gives the obligations on the arguments of a resolved call (too many or missing ones `not proved`: a derived class may take them) and a result of the declared type; an open one gives
`call of C.m`, one reason per known version that does not take the arguments, never `refuted`, listed only when not proved; the body is still unknown (contracts: change contratti-ereditati, next paragraph). `controllaRistretti`: a write
to an open attribute must fit the known classes that narrow it. Obligations of one group (`Obbligo::gruppo`, `motivo`) are printed as one line with `reason:`. Derived classes in modules that `verify` does not read are not seen.
Callgrind: start-up only (`fib(18)` 10.046.254 -> 10.046.836, method loop 50.962.056 -> 50.966.125). Random programs, declarations and calls against the interpreter:
`liskov_casuali.py <first seed> <count> <dir> [<verify>]` (120 of them in `verify_test.sh`; it finds three `verify` broken on purpose). Not done: `redef T x := e`. Fixtures: `test/liskov.cpl` (+ `liskov_mod.cpl`), `test/liskov_err.cpl`, `test/verifica/redef_liskov.cpl`, `dichiarazioni/c40`-`c63`,
`domande_test.sh`. Manuals: `docs/classi in cpl2.md` 2.4, 2.5, 6, `docs/verify in cpl2.md` 5.4. Design notes: `liskov.cpl`. Spec: `openspec/specs/liskov-classes`,
`attribute-narrowing` (plus requirements in `contract-verifier`, `native-translation`, `code-questions`); the change is archived as `2026-12-26-redef-e-liskov`.

**`liskov` on a member** (change liskov-sui-membri): in a class `not liskov`, `proc p() liskov` or `var int x, y liskov` promises that member alone (signature and `post`s, no `redef`); the opposite, `not liskov` on a member, does not exist (owner's decision). `liskov` and `not liskov`, on the
class too, take a reason `: "text"` (a string constant), shown in the errors and in the `reason:` lines of `verify`. The word becomes `TOK_LISKOV` only among the modifiers of a signature (`firmaToken`: **a new modifier must be added to its list**); after a `var` list it arrives as an `ID` (`modificatoreNome`).
P-code: `PROMISED "a b[: reason]"` (75, after the declaration, no version bump), only in an open class or with a reason, so the other sources keep their `.pcd`; `LISKOV "0 text"` with a reason. `classObj::promessi` and `percheVincolato` in the interpreter, `ClasseLetta::promessi`, `TabClasse::perche` and
`percheVincolato` in `verify.cpp` give the same messages: **change both**. `hashSchema` counts the promised names of an open class, not the reasons; the fingerprint of `=?` counts both. Callgrind: start-up only (`fib(18)` 10.108.492 -> 10.110.734, method loop 48.015.988 -> 48.017.921). `liskov_casuali.py` and
`contratti_casuali.py` generate promised members (the first finds a `verify` that ignores them). Fixtures: end of `test/liskov.cpl` and `test/verifica/redef_liskov.cpl`, `test/liskov_err.cpl`, `dichiarazioni/c98`-`c102`, `domande_test.sh`. Manuals: `docs/classi in cpl2.md` 2.4, `docs/contratti in cpl2.md` 8.1,
`docs/verify in cpl2.md` 5.4. Spec: `liskov-classes`, `inherited-contracts`, `contract-verifier`, `code-questions`; the change is archived as `2026-12-27-liskov-sui-membri`.

**Inherited contracts** (change contratti-ereditati): a method that redefines one of a base, or implements one of `<I>`, must also keep its `post`s: checked with the other contracts (change opzioni-check; at first always), after its own ones and before the invariants
(`m.D.p does not keep the post of m.C.p[: msg]`, on the line of the base's `post`), with the parameter values **passed by the caller**, and only if the base's `pre`s (and state) held at entry; a `pre` that cannot be evaluated counts as false. A stricter `pre` is
reported only by `verify`. P-code: `POSTS` (179, a no-op, no version bump) before the `post`s of a method (`contrattiChiudi`); a `.pcd` without it promises nothing; `hashIstr` and `pcodeLeggi` skip it. Runtime: `calcolaPromesse` at `ENDCLASS` fills
`classObj::promesse` (what derived classes must keep) and `ereditate` (what this class's method must keep); a class `not liskov` adds none of its own but passes on those it got; `Init`, `Done` and generic methods are out, and so is a `post` naming a body variable or a
non-`@` parameter that the body assigns (`leggiPromessa`; **the same rule is in `dividiInUnita` of `verify.cpp`: a new pcode that writes a variable by name goes in both**). Only a method with something to keep is bound as `methObjInv`/`methFuncObjInv`, whose call goes through
`chiamaPromesse`: a frame of the base method for its head and `post`s, stopped by `pcodeAssert` through `thePromessa`; it runs with `ciclo()`, never `run()`. `corpoDiretto` refuses such methods. `verify`: `apriPromesse`/`chiudiPromesse` give `pre wider than C.m` and `post of C.m`
(`Obbligo::sempre`: refuted also on approximate values when the path is certain and no value satisfies it); on a non-exact receiver `preNonEsatto` gives `pre of C.m`, never refuted nor assumed, and `preparaAttese`/`applicaAttese` assume the promised `post`s under their
`pre`s; `inherited` is resolved (`Val::daCls`). Contracts of a class of another module are `not proved` with a reason. Callgrind: start-up only (`fib(18)` 10.046.555 -> 10.046.939, method loop 47.864.516 -> 47.868.203). Random hierarchies against a Python model:
`contratti_casuali.py <first seed> <count> <dir> [<verify>]` (25 of them in `verify_test.sh`). Decided by the project owner (2026-12-26): no `pre` inherited. Not done: invariants added by a derived class, contracts of
generic methods. Fixtures: `test/contratti_ereditati.cpl` (+ `_mod`), `test/verifica/contratti_ereditati.cpl` (+ `_q`). Manuals: `docs/contratti in cpl2.md` 8.1, `docs/verify in cpl2.md` 5.4. Spec: `openspec/specs/inherited-contracts` (plus requirements in `contract-verifier`,
`native-translation`); the change is archived as `2026-12-26-contratti-ereditati`.

**`Iterable`** (change iterable): a class declaring `<Iterable[T]>` (`func T Next()`, `func bool Eof()`, `proc Close()`) is walked by `for each`, comprehensions, quantifiers. The interface is written in `predefiniti.cpl`, beside `Compare` (`ePredefinito`, `caricaPredefinito` loads both), and is recognized by its template (`theIterable`), never
by name. `istanzaIter` reads `Eof` and `Next` by name at every turn, so redefinitions and delegates count; `righeIter` gives the lines of a `File`, `MemFile`, `Pipe` (`Next` = `Read`): it must be open when the loop starts, closed in the body it ends the loop. **The loop never calls `Close` nor rewinds** (owner's decision, 2026-12-29).
`generator[T]`, files and pipes belong to `Iterable[U]` (`iterabileNativo`, `elementoNativo`: `is`, `-c`, inference). An interface's type parameters are no longer required members, and `classeDelTemplate` also follows interfaces, so a contract naming `T` works on an implementer. **An iterator's constructor must not throw** (it is a `GCObject`):
check before `new`. `verify`: `ClasseLetta::iterabili` (the p-code of `X`, `iterabileScritto`), a hand-made table in `tabellaClasse` (**change it with `predefiniti.cpl`**), `iterabileClasse`; a `for each` on an instance is unknown code at every turn; a non-exact instance of a class without it is `not proved` (a derived class may
declare it; it used to be `refuted`). A `Iterable[T]` parameter is an unmodelled type (nil or an object, `Parm::oggetti`). Not done: a key, closing at the end of the loop, `Iterable` for arrays and dicts. Random programs against a Python model: `iterable_casuali.py <first seed> <count> <dir> <interpreter> [<verify>]` (60 of them in
`verify_test.sh`; it finds a `verify` that ignores the effects of the loop). Callgrind: start-up only (+4.5k `Ir`). Fixtures: `test/iterable.cpl`, `test/verifica/iterable.cpl`, `dichiarazioni/c103`-`c108`. Manuals: `docs/classi in cpl2.md` 6.3, `docs/verify in cpl2.md` 5.3. Spec: `iterable-objects`; the change is archived as `2026-12-29-iterable`.

**What `<I>` requires** (change interfaccia-esposta; owner's decision, 2026-12-26, for every `.pcd`): the **exposed** members of `I`, i.e. not `local`, except `Init` and `Done`; `Clone` and `Print` are never missing. A
member exposed by `I` must be exposed in `C` too (`class m.C: x is local, but m.I exposes it`). A `post` of `I` naming a `local` of `I` is not asked of an implementer (`promessaEsposta`, `nominaLocale`; all the `post`s of the method when the `local` is in its
head: `pre`, `old.x`, state); a class deriving from `I` keeps it. **`nominaLocale` is both in `interpreter.cpp` and in `verify.cpp`: keep them alike.** `verify`: `TabClasse::escluse`; `Esec::forseConforme(r)` = `r` may be of an implementer (never `this` of a
method body: `thisConforme`), so `member Init of I` is not proved and the contracts of `I.Clone`/`I.Print` are not assumed. `attributoUnito`: the attribute `x` of `I` and that of `C <I>` are one slot (they were two: a false `proved` through an alias);
with different types (only under a `not liskov` interface) it is not modelled. Not done: `c is I.State` when the state's condition names a `local` stops with `name not found`;  Tests:
`test/interfaccia_esposta.cpl` (+ `_mod`), `test/interfaccia_esposta_err.cpl`, `test/verifica/interfaccia_esposta.cpl`, `dichiarazioni/c64`, implementing classes in `contratti_casuali.py`. Callgrind: start-up only. Manuals: `docs/classi in cpl2.md` 6, `docs/contratti in
cpl2.md` 8.1, `docs/verify in cpl2.md` 3.1, 5.4. Spec:
`openspec/specs/interface-members` (plus requirements in `contract-verifier`); the change is archived as `2026-12-27-interfaccia-esposta`.

**Delegation** (change delega): `var F! f delegate` in `class C <I>` gives `C` the members `I` requires that `C` does not have (methods, attributes, enums, named states, `T` of a generic interface), taken from `f`. `delegate` is contextual (`modificatoreDelega`), among the modifiers after the
list. P-code: `DELEGATE "f g"` (4, no version bump; a 4 without operand is still an old `DIV`: `unknown pcode 4`). **Decided at `ENDCLASS` on declared types** (`ereditaInoltri`, `inoltraMembro`, `controllaMezzi`: `classObj::inoltri`), before `checkImplementClasses`. At runtime the forward sits in the
branches of `instanceObj::load`/`store` that used to fail, after the accessors, so code without delegates pays nothing. `Init`, `Done`, `Clone`, `Print` are never forwarded; in a forwarded method `this` is the delegate; a bare name never goes through a delegate, except in the contracts and
states of `I` evaluated on the decorator (`varsInoltro`). A forwarded method with something to check on the way is a `methInoltro` (`strati`: invariants and promised `post`s per object crossed), built **from the original method** (`originale()`), never from a bound one, whose `ctx` is already the module. **Reading a name may now run code
wherever a bare name is read: push first, then `sp++`.** `controllaCiclo` stops cycles. `verify`: `TabClasse::inoltri`/`delegati` (same messages; **whoever changes a rule in `ereditaInoltri` changes `tabellaClasse` too**); `casellaVera`/`Ctx::classeDi`: an attribute of an object survives a write to another object, a container or a module
variable (state version 9, `variabileScritta`) or a call only if the object is `this` or built in the unit and its class has the attribute in its own layout, because any other `p` may be a decorator. `attributoInoltrato`: on an exact instance the value is the delegate's. `obblighiAccessori`: `get_x changes nothing visible`, `set_x changes no module variable`,
never `refuted`: a read of `p.x` is assumed to change nothing, a write to change no module variable (owner's decisions, 2026-12-27). Not done: interfaces and delegates of other modules in `verify`, bodies of forwarded methods, the decorator's invariants after a forwarded call. Random nested decorators against a
Python model: `delega_casuali.py <first seed> <count> <dir> <interpreter> [<verify>]` (30 of them in `verify_test.sh`; it finds the old `verify` rule wrong). Callgrind: start-up only (`fib(18)` 10.050.846 -> 10.055.314). Fixtures: `test/delega.cpl` (+ `_mod`), `test/delega_err.cpl`, `test/verifica/delega.cpl`, `dichiarazioni/c65`-`c81`. Manuals:
`docs/delega in cpl2.md`, `docs/classi in cpl2.md` 6.1, `docs/verify in cpl2.md` 5.5. Spec:
`openspec/specs/class-delegation` (plus requirements in `contract-verifier`); the change is archived as `2026-12-27-delega`.

**`reads` and `modifies`** (change reads-modifies): clauses among the modifiers after the parameters (`modif_funz`; each once, not with `pure`): module
variables, imported modules (also those of a `from`), `nil` = none, `?` = to be filled by `elaborate`. Both are reserved words. The compiler checks only the
lists, at the end of the source (`controllaEffetti`; not with `--repl`). P-code: `EFFECTS "f reads=a,b modifies=?"` (170, a no-op, after `ENDFUNC`/`ENDPROC`/
`ABSTRACT`: calls never meet it, no version bump; not hashed by `domande.c`). **`verify` does everything else**: `calcolaEffetti` (from `riassunti`, for every
module read) runs each unit silently with `registro` set; the wrapper `passo` records reads and writes of module variables (`registraPcode`), known calls are
links (`legaChiamata`), then a fixed point over the links. **Every `effetti()` counts as unknown code unless it is inside a `Muto`**: a new call to `effetti()`
that runs no program code needs one, a new pcode that reads or writes a module variable needs a case in `registraPcode`. A write is an assignment, `@x`, or a
change of the content through the name (`Val::radice`); aliases, parameters, attributes and invariants of derived classes are not seen, so object
contents are still unknown after every call. After a resolved call only the variables the callee may modify become arbitrary (`effetti(&solo)`), also without
clauses; loop heads and `try` still forget all of them. Fixed obligations `reads of f`/`modifies of f` (`obblighiEffetti`; `error:` or `reason:`);
`cpl2-verify --effects` prints the lists, `riempiListe` in `elaborate.cpp` puts them in place of `?` (`--effects`: only that). Checked with random programs: no
`assert` proved by `verify` failed when run (~3600). Not done: attributes of other objects, content of parameters, redefinitions and implementations of abstracts bound by the
clauses (so calls on a non-exact receiver, `this.m()` too, are unknown). Fixtures: `test/reads_modifies.cpl` (+ `geometria_rm.cpl`),
`test/reads_modifies_err.cpl`, `test/verifica/effetti.cpl`, `caso_liste*` in `elaborate_test.sh`. Manuals: `docs/contratti in cpl2.md` 5.2, `docs/elaborazione in
cpl2.md` 3.3. Spec: `function-effects` (plus requirements in `contract-verifier`, `elaborate-tool`, `elaborate-skill`); the change is archived as
`2026-12-25-reads-modifies`.
**Attributes** (change attributi-negli-effetti): in a method the lists also take `this.x` and `this` (all of them); compile errors at the end of the class (`controllaEffettiThis`, names only without bases). `verify`: the `Voce` `(nullptr, "this.x")` (`delRicevente`), translated to the receiver by whoever calls;
`voceThis` is only where the value `this` comes from and is never recorded. `mioAttributo(u, n)`: 1 a non-const attribute, 0 not, -1 a base is not known. A method's code run elsewhere (contracts, states, invariants) names its own `this` through `voceMio()`. A missing attribute is `refuted` (owner's decision, 2026-12-27);
attributes read by states and invariants count. Random programs: `effetti_casuali.py <first seed> <count> <dir> <interpreter> <verify>` (300 of them in `verify_test.sh`). Fixture: `test/verifica/effetti_attributi.cpl`. Spec: `function-effects`, `contract-verifier`, `elaborate-tool`; the change is archived as `2026-12-27-attributi-negli-effetti`.

**Contract arrow** (change freccia-contratti): `A >> B` at the end of the signature line of a
func/proc/method (after parameters, `<I>`, `local`/`pure`, `observer`) or of a `begin` line (after the
label) is `pre A` plus `post B`; `A >>` is only the pre, `>> B` only the post. Meant for state
transitions (`proc Close() Opened >> Closed`, `func bool Open(bool ok) >> iif(result, Opened,
Closed)`; in a method inside a `with` a repeated state condition in `A` is just an extra pre after
`STATE_PRE`), but `A` and `B` are any expressions. Compiler only: no new pcode, no p-code version
bump, interpreter and `verify` unchanged (they see `PRE`/`POST`). `>>` is a token (`TOK_FRECCIA`,
`'>>'` in `testiToken`; two `>` were never a valid expression), not an expression operator: `1 >> 2`
is a syntax error, and so is the arrow before the modifiers or on an `abstract` func. Grammar:
`firma_fine ::= .` (it calls `corpoApri`, replacing `corpo_eol`) is reduced **before** the arrow, so
`A` lands in the contracts frame after `PURE`/`STATE_PRE` and the `old` saves; `begin_testa` does
the same with `beginApri`. After `begin` a string is always the label: lemon's shift/reduce conflict
(label or start of `A`) is resolved by the project's first precedence declarations (`%nonassoc
BEGIN.` below `%nonassoc STR_CONST.`), so `A` starting with a string needs parentheses. Actions
(`frecciaPreApri`/`frecciaPreChiudi`/`frecciaPostApri`/`frecciaPostChiudi` in `parser.c`) reuse
`contrattoApri` (calls get `P`), `postApri`/`postChiudi` (the post's `LINE` is the arrow's line, from
`frecciaRiga`) and emit the condition's source text as the message: `STR_CONST <text>` + `PRE 2` /
`POST 2`, so the runtime error is `pre: n >= 0` / `post: iif(result, Opened, Closed)`. The text
goes from the first token of the condition to `>>` (for `A`) or to the end of the last token
before the end of line (for `B`: `scannerStatus::fine`, recorded in `parserState::ultimaFine` after
`Parse`, so a trailing `--` comment is left out), trimmed; a condition spread over several lines
has no message (`PRE 1`/`POST 1`, `pre failed`). `A` is checked before the body's `pre`s, `B` before
the body's `post`s; `old` in `A` is `'old' can only be used in a post condition`. All fixtures
compile to the same p-code as before. Not done: `->` as a synonym of `implies`, suspending guarded
attribute checks inside a transition, a redefinition rule on the target state. Fixtures:
`test/freccia_contratti.cpl`, `test/freccia_contratti_err.cpl`, `test/verifica/freccia_contratti.cpl`
(its refuted `pre of f` is run by `controesempi.cpl`). Design notes: `stati.cpl` section 10. Spec:
`openspec/specs/contract-arrow` (the change is archived as `2026-12-13-freccia-contratti`).

**Quantifiers `all`/`exists`** (change quantificatori): boolean expressions over a collection or an
int range, `all int v in a : p`, `all int v, int i in a : p` (value and key, like `for each v, k`),
`exists int i := a to b [step s] : p`, `downto` too (the step follows the `for` rules: with `downto`
it must be written negative). The variable is **always declared** by the head, type mandatory (no
type is a syntax error; with two variables both or neither, else the `for each` error): a block
variable of a head block, visible only in the predicate (not in the collection nor in the bounds),
gone afterwards. Short circuit like `and`/`or` (`all` stops at the first false, `exists` at the first
true), empty domain `true`/`false`, a non-bool predicate is `the condition is not a bool: <v>`.
Grammar: `lexpr ::= quant_testa lexpr` (no lemon conflicts), so the predicate extends to the right
like the second operand of `implies`; as an operand of `and`/`or`/a comparison it needs parentheses
(hint `put 'all ...' in parentheses to use it as an operand`). `quant_q` opens the head block,
`testa_var`/`testa_nome` are those of the loop heads, `foreachVariabili`/`foreachTesta`/
`forVariabile` activate the variables, `quantIntervallo`/`quantFine` in `parser.c` emit the rest.
**No new pcode**: the `for each` loop (`FOREACH_*`) or the `for` loop (`FOR_TO`/`FOR_DOWNTO`,
`FOR_TEST`, `FOR_NEXT`) plus `IF_FALSE` to an exit that pops the iterator (or end and step) and
pushes `FALSE`/`TRUE`; the natural end pushes the other one. `all` and `exists` are reserved words.
`verify` needs nothing: the backward `GOTO` makes the loop head approximate, so the result is an
unknown bool (obligations depending on it are `not proved`, never `proved`/`refuted`), and the
variable is any value of its declared type. Not done: the type domain (`all point z : ...`), SMT
quantifiers, library predicates (`Sorted`, `Permutation`), `old` copying contents. Fixtures:
`test/quantificatori.cpl`, `test/quantificatori_err.cpl`, `test/verifica/quantificatori.cpl`.

Exceptions run (change eccezioni): `try <body> [catch (T e) <body>]... [finally <body>] end` (at least
one `catch` or the `finally`, else `'try' needs a catch or a finally`), `raise(v)`, `raise(v, msg)` and,
only inside a `catch`, bare `raise` (else `'raise' without a value outside a catch`; `raise` is now a
reserved word). Any value can be raised; every exception in flight is an **`error`** (`erroreObj`:
`valore` — `nullptr` for a runtime error —, `messaggio`, `modulo`, `riga`), carried in C++ by
`eccezioneCpl` (a `std::exception` holding a `lockgc_ptr`). `error` is a predefined name in
`theBuiltIn` whose value is the type `theErrorType` (a `baseType`); `print()` of an error is its
message; methods `Value()` (`nil` for a runtime error), `Message()`, `Module()`, `Line()`
(`NATIVE_METHODS(error)`). `raise(v)` takes the message from `print()` of `v`, the position from
`prg->nome` and the first `LINE` back from `pc`; `raise(e)` with an `error` rethrows it unchanged.
P-code: `TRY "Lc Lf"`, body, `ENDTRY Lf`, `LABEL Lc`, per catch `<T> CATCH "e Ln"`, body, `ENDCATCH
Lf`, `LABEL Ln`, then `LABEL Lf`, `FINALLY`, the finally body (empty when absent), `ENDFINALLY`
(pcodes 133-136, none in `pcodejump[]`). **`pcodeTry::exec` runs the body in a nested
`interp::ciclo()` inside a C++ `try`**: an error from any call depth unwinds by itself to the right
`TRY`, so `run()`, calls and `pcodejump[]` are untouched and code without `try` pays nothing
(callgrind: same `Ir` per call on `fib(22)` and a method loop; only ~6.7k instructions at start-up).
On an error it builds the `error` (`erroreDaEccezione`: an `eccezioneCpl`'s own, or a new one with
`what()` and the position from `thePosizioneErrore`, which it then resets), truncates the stack to the
`TRY`'s `sp`, restores `context`/`prg`, pushes the error and runs the catches in a second nested
`ciclo()`; an error there replaces the first. `ENDTRY`/`ENDCATCH`/`FINALLY` only set `stop` (`FINALLY`
is reached inside the nested loop only when no catch matched); the outer loop then resumes after
`FINALLY` with the pending error or `nil` on top, and `ENDFINALLY` rethrows a pending error. The
`finally` is emitted once: the only exits are falling out and exceptions (no `return`/`break`, by
design). `CATCH` pops the type: `error` takes everything and binds the error; any other type takes the
exception if the thrown value (the error itself for a runtime error) is in it with the `is` rules
(`staIn`, `regolaIs`), so derived/conforming classes match. The variable is a **block variable of
the catch** (change scope-di-blocco, see "Block scopes"): `catchApri` opens the catch's block and the
compiler emits `CATCH "e.<n> Ln"` with the hidden name; `CATCH` declares it (`aggiungi`, no check)
or, already declared (the catch rerun in a loop), gives it the new value **and type**
(`contextObj::ridichiara`). So `e` is visible only in the catch body, a later `var e` is fine, and a
`catch (T e)` with an `e` declared outside in the same body is the compile error `name 'e' is
already declared outside this block`. Old p-code (a `CATCH` name without a dot) keeps the old rule:
the hidden name `catch.e` declared next to `e` marks the slot as a catch's (`pcodeCatch::nascosto`,
0 for a new name), `makeProcOrFunc` adds it after `e`, and a name declared by anything else is
`name already in context`. Bare `raise` rethrows
`interp::erroriCatch.back()` (the error of the innermost catch being run, pushed by `pcodeTry`).
`main` prints an uncaught `eccezioneCpl` with its error's module and line (so a rethrown error keeps
its origin), other exceptions as before. Not done: `catch (T e) with ...`, stack traces, building an
`error` without raising it, `catch` without a variable. Fixtures: `test/eccezioni.cpl`,
`test/eccezioni_err.cpl`.

Variadic parameters run: `T a ...` collects the positional values beyond the regular parameters,
in call order, into an array marked `array[T]`; `T d*` collects the named values that are not a
regular parameter into a dict marked `dict[T]` (key = the name). Never `nil`: `[]`/`{}` when
nothing is collected. Elements follow the typed-container rules (promotion always, check under
`-c` with the container message). Passing a variadic by name is a runtime error, `parameter 'a'
is variadic calling pa`; with `...` extra positionals are no longer `too many parameters`, with
`*` an unknown name is no longer `not found`. Order is checked by the **compiler**
(`parametroOrdine()` in `parser.c`, reset by `parametriInizio()` in the `funcname`/`procname`/
`eventname` actions, position = the last `ID`, `parserState::idRiga`...): at most one `...` and
one `*`, nothing regular after `...`, nothing after `*` (`only one '...' parameter is allowed`,
`parameter 'b' follows the variadic parameter 'a'`, `parameter 'a' follows the named variadic
parameter 'd'`, also for a `...` after `*`); a default on a variadic is a syntax error. Runtime: `PARM_VA`/`PARM_VD` (`dichiaraVariadico`)
register the slot with the **container type** (`arrayType(T)`/`dictType(T)`, built once) and set
`procParm::posVA`/`posVD`; `makeProcOrFunc` calls `calcolaLimite()` (`limite` = positional
capacity: `numParametri()`, or the first variadic's position). `initParms` compares `parmCnt>limite`
(a member, so positional calls without variadics pay nothing) and sends the overflow to the
`noinline` `initParmsLento`; every not-passed parameter goes through the `noinline`
`valoreDefault` (default, empty marked container, or `nil`). **Keep `initParms` that small:**
inlining the default evaluation or the variadic branches into it made gcc stop inlining
`dichiaraParametro` (+1% `Ir` on `fib(22)`); measured after the change: `fib(22)` 57.6M -> 56.5M.
Named calls: `abbinaArgomenti` takes `posVA`/`posVD` (default -1, built-ins unchanged) and fills
the extras. The signature prints `int a ...` / `any d*` (`firmaType`, `parametroFirma::variadico`;
`T ...`/`T*` without names) and `accettaSottotipo` skips the candidate's variadics (only regular
parameters count; variadic subtyping, variadic built-ins, `...` in written func types and
unpacking at the call are not done). Fixtures: `test/variadici.cpl`, `test/variadici_err.cpl`.

Reference parameters run: `proc p(int@ x)` and `p(@v)` (also `p(x:=@v)`); every read/write of
`x` in the body reads/writes the caller's `v` at once (a real reference, not copy-in/out). `@name`
is allowed **only as a call argument** (`par_expr ::= AT ID`, `ref ::= AT ID` is gone, so `@v :=
1` / `var any r := @v` are syntax errors) and gives the call the **named-parameters flag** (`CALL
<n> N`), so every call with a reference goes through `callPerNome` and positional calls never
check for references. `LOADREF name` (`pcodeLoadRef`) walks the context chain like a read (frame,
then the instance's fields in a method via `istanzaThis()`, materializing the field, then the
`superlevel`s) and pushes a `refObj{contextObj* ctx; int pos}`; a slot already holding a `refObj`
(a reference parameter) is passed on as is; builtins, classes, native modules, methods are `@<name>:
not a variable`. The compiler marks reference parameters in the function scope
(`scopeDichiaraRif`) and `emitAccessoNome` emits `LOAD_REF_LOCAL`/`STORE_REF_LOCAL <name> <pos>`
(129/130, not in `pcodejump[]`) for them: the frame slot holds the `refObj`, the value is
`ctx->slot(pos)`, a write is `ctx->storeSlot(pos, v)` (the caller variable's promotion and
`-c` check; the message names the caller's variable). `LOAD_LOCAL`/`STORE_LOCAL` are untouched.
Binding: `PARM_REF`/`PARM_REF_DEFAULT` (131, `T@ x := expr`, works like `PARM_DEFAULT`) set
`procParm::perRif`; with any reference `calcolaLimite()` gives `limite=-1`, so every positional
call goes to `initParmsLento`; `legaPassato` checks each passed value (`is by reference: pass @name`,
`is not by reference`, and the declared types must be **equal** — `sottotipo` both ways, always,
not only under `-c`: `parameter 'x' is int@, @f is float calling p`); `abbinaArgomenti` rejects a
`refObj` for a non-reference parameter, a variadic or a built-in. A reference parameter **not
passed** is bound to a private cell (a one-slot `contextObj` with the parameter's type, value =
default or `nil`, declared like a non-passed parameter), so it is an optional output parameter
(`divmod(17, 5, @q)`). `procParm::nomeProc` names the proc in the cold-path messages. A
reference parameter as a `for`/`for each` variable is a runtime error at loop start (`forInit`,
`foreachLocale`). The signature prints `int@ q` / `int@`; in `accettaSottotipo` a reference
matches only a reference of equal type, and a reference parameter counts as having a default.
**Inlining is fragile here**: a second `i.run()` call site in the cold path made gcc stop
inlining `interp::run` into `procObj::call`, a second `storeSlot` site in `STORE_REF_LOCAL` made it
stop inlining `storeSlot` into `instanceObj::storeDirect` (each ~+1% `Ir`); the default is
evaluated only in `valutaDefault` (noinline) and `STORE_REF_LOCAL` has one `storeSlot`. Not done:
`@a[i]`, `@o.field`, references in written func types (`(int@)`; in built-ins since change intestazione-file). Fixtures:
`test/referenza.cpl`, `test/referenza_err.cpl`.

`=` and `<>` with nil (change uguaglianza-nil): when the **right** operand is `nil`, `pcodeEq`/
`pcodeNe` answer by pointer comparison without calling `eq`/`ne`, so `x = nil`/`x <> nil` work for
every value (int, str, date, array, instance, function...); a nil on the left is `nilObj::eq`. The
default `obj::ne` is `not eq` (it was `ne not implemented`), used by values without their own `<>`
(nil, and those whose `eq` fails anyway: `[1] <> [1]` is `eq not implemented`; instances have their
own `eq` since change uguaglianza-istanze, see `Eq` under "Special methods" in "Wiring"). Two non-nil values
of incompatible kinds are still an error (`1 = "1"`, `"a" <> 1`). The int messages name the operator
(`int op <> / <= / >= / > with a non int`; they all said `<`). Cost: +6 `Ir` per `=` (measured on a
loop doing `i = 7`), `fib(22)` unchanged. **nil in the other operators**: `nilObj` defines `+ - * /
div mod < <= > >=` and unary minus only to fail with `the left operand of >= is nil` / `the operand
of unary - is nil` (they used to fall to `obj`'s `ge not implemented`); a nil on the right goes
through `erroreOperando(msg, o)` (`basetypes.cpp`, cold), called by the error branch of
`check_int`/`to_float`/`check_num`/`check_str` and the date/time `confronta`: for nil it gives `the
right operand of <op> is nil`, the operator taken from the message (the word before ` with a non`,
so `integer div`/`integer mod` replaced `integer idiv`/`integer %`), else the old message. Callgrind
`fib(22)` unchanged. Spec: `openspec/specs/comparison-operators` (the change is archived as
`2026-12-15-messaggi-nil`). Fixture: `test/uguaglianza.cpl`.

Chained comparisons run: `a<b<c`, `a<=b<=c`, `a<b<=c`, `a<=b<c` (only three terms, only `<`/`<=`:
`a<b<c<d` is a syntax error) emit the three terms and `LT_LT`/`LE_LE`/`LT_LE`/`LE_LT`
(`pcodeCatena`, the two operators as flags). The value is `true` when both comparisons hold; all
three terms are evaluated once, left to right, with **no short circuit** (the second comparison is
computed even when the first is false), and each comparison uses `lt`/`le` of the values, so
types, int/float promotion and errors are those of `<`/`<=` alone. Fixture:
`test/confronto_concatenato.cpl`.

`assert <cond>` and `assert <cond> : <msg>` run (`ASSERT 1`/`ASSERT 2`, `pcodeAssert`, checked with
`--contracts` or `-c`): a `true` condition does nothing, `false` is a runtime error on the line of
the `assert` — `assert failed`, or `assert: <msg>` with the message `print()`ed — and anything
else is `assert: the condition is not a bool`. The message is evaluated even when the condition
is true (the grammar emits it before `ASSERT`). It is a statement, not a call: `assert(c, "m")` is
a syntax error. Calls in the condition and in the message carry the `P` flag (change funzioni-pure):
a non-pure callee is `<f> is not pure`. Fixtures: `test/assert.cpl`, `test/assert_err.cpl`.

Date constants run: a `#...#` literal (the final `#` is mandatory) in one of four fixed-width
forms — `#YYYYMMDD#`, `#YYYY-MM-DD#`, `#YYYY/MM/DD#`, `#YYYY.MM.DD#` — is scanned as
`DATE_CONST` and emits the canonical `DATE_CONST YYYYMMDD`, eight digits and no separators.
The separator must be uniform and is not stored; the old form without the final `#` is no longer
accepted (`datetime`/`clocktime` literals: next paragraph). The compiler validates the
calendar date (month 1-12, day valid for the month, Gregorian leap year; year 0000 accepted) and
reports `invalid date: <literal>` counting it in the exit code, while still emitting the
p-code to keep the parse stack balanced.
`DATE_CONST` builds a `dateObj` once at load time (shared, immutable) after the same validation,
so a hand-written bad `.pcd` fails to load: `loadPcd` prints `<module>: invalid date: #20261301`
(also `invalid time`/`invalid date and time`) on stderr and nothing runs (exit 1; `import failed`
for a module). A date prints as ISO `YYYY-MM-DD` with zero
padding (`#20261011#` -> `2026-10-11`). The six comparisons `= <> < <= > >=` work between dates in
chronological order, also against a `datetime` (the date counts as its midnight), and throw
`date <op> with a non date` for any other operand; other operators
(arithmetic, unary minus, `not`) stay errors. `DATE_TYPE` pushes the `date` type singleton.
`date` participates in `--typecheck`/`-c` like other base types (only date values, and `nil`
unless `date!`) and in `is`/`(e is date)` with no conversion.

`datetime` and `clocktime` literals run. The same `#...#` token (the lexer reads it whole,
spaces included) is classified by `emitDateConst` in `parser.c`: a date (as above), a time —
`HH:MM`, `HH:MM:SS`, `HH:MM:SS.mmm` or the compact `HHMM`, `HHMMSS`, `HHMMSS.mmm`
(`oraParte`; milliseconds always 3 digits, only after the seconds) — or a date part, one space
or `T`, and a time part, each in any of its forms (`#19610516T10:23#`). Hours 00-23, minutes and
seconds 00-59 (`oraValida`: no `24:00`, no leap second). Output: `TIME_CONST HHMMSSmmm` (9
digits) and `DATETIME_CONST YYYYMMDDHHMMSSmmm` (17), missing seconds/milliseconds as zeros.
Errors (counted, p-code still emitted): `invalid time: <lit>`, `invalid date and time: <lit>`;
an unrecognized literal is `invalid time` if it contains `:`, else `invalid date`. At load
time the constants are validated again and built once: `clocktimeObj` (`int` milliseconds of
the day) and `datetimeObj` (`long long` milliseconds since 1970-01-01, via `giorniDaCivile`,
which now lives in `basetypes.cpp` with `civileDaGiorni`). They print `HH:MM:SS` and
`YYYY-MM-DD HH:MM:SS` (space separator, seconds always, `.mmm` only when non-zero). The six
comparisons are chronological between two values of the same type and between `date` and
`datetime` in either order (`msIstante`: a date is its midnight); a `clocktime` against
anything else, or a `datetime` against a non-date, throws `<type> <op> with a non <type>`;
arithmetic stays an error. `DATETIME_TYPE`/`TIME_TYPE` push `theDateTimeType`/
`theClockTimeType` (printed `datetime`/`clocktime`), `baseType` singletons like `date` (see
"Type model"); no promotion (`var datetime x := #2026-10-11#` fails under `-c`; use
`d.WithTime()`). Methods: see below. Not done yet: `time.Now()`. Fixtures: `test/datetime.cpl`,
`test/datetime_err.cpl`.

Float constants run: `FLOAT_CONST 3.14` pushes a `floatObj` (a `double`) built once at load time
with `strtod`, shared like the `INT_CONST` constant. It prints the shortest form that reads back
to the same value, with `.0` appended when there is neither a dot nor an exponent (`3.140` ->
`3.14`, `2.0` -> `2.0`, `7.` -> `7.0`). `UMINUS` works on floats and returns a new value.
`+ - * /` and the six comparisons `= < <= >= > <>` run on floats and on mixed `int`/`float`
operands in either order: the int is promoted to `double`, arithmetic gives a new `floatObj`
(`2 * 1.5` -> `3.0`), comparisons give `true`/`false` (`1 = 1.0` is `true`). The computation
lives in the free functions `floatPlus` ... `floatNe`, shared by `floatObj` and the float branch
of `intObj`, which runs only after the int check fails, so `int op int` is unchanged (`/` between
ints is still integer division). Float division by zero follows IEEE (`inf`, `-inf`, `nan`),
equality is exact. **`/` between two ints gives a float** (change divisione-float; `div` is the integer division): it compiles to `FDIV` (176, not in `pcodejump[]`,
`divisione` in `interpreter.cpp`), a new pcode; the old integer `DIV` (4) is gone (change recupero-pcode).
`verify`: `divisione()`, always a `#float`, no `overflow`; an old `/` left in a source shows up as `type of x refuted`. `test/native_v4/conti.pcd` is kept with its library (a recompiled source would have
another fingerprint). Between two ints, `/`, `div` and `mod` by `0` are a runtime error, `integer division by zero` (`quozienteIntero`/`restoIntero` in `basetypes.cpp`; it used to be C++ undefined
behaviour: `0` on ARM64, `SIGFPE` on x86), and `INT_MIN` (64-bit) divided by `-1` is `integer
overflow` like unary minus (remainder `0`; see "`int` is a signed 64-bit integer"). Fixtures: `test/int_div.cpl`, `test/int_div_err.cpl`. `div` with a float operand is still an error (`mod` gives a float: change numeri-dal-testo), and a float with a non-number
operand throws `float <op> with a non number`. Outside operators an `int` is promoted only on
assignment to a name whose declared type requires a float — `float`, `float!`, or a union
that has `float` and doesn't already accept the int (`var float|str x := 1` holds `1.0`,
`var int|float x := 1` keeps the int): the value is replaced by a new `floatObj`, **with and
without** `--typecheck`, in `VAR_STORE`, `STORE`/`STOREX`, parameters and `result`. It is
`adattaTipo()`, called before `checkTipo()` in `contextObj::add`/`store` and
`funcVars::store_result`; an int written into a marked array/dict whose element type requires a
float is promoted the same way (see "Type model"), tuple elements never. Nothing
becomes an int: `var int i := 1 + 0.5` is still rejected by `--typecheck`, `(1 is float)` is
still `false`, and `case 1` does not match a `1.0` selector. A `for` whose variable is declared
`float` now fails at `FOR_TEST` (the start is stored as a float).

`is` runs, in both forms `is(e, T)` and `(e is T)` (`<e>`, `<T>`, `IS`: pops the type, replaces
the value with `true`/`false`). It is `staIn` with `verifica.regolaIs` set (see "Type model"),
deliberately **not** the assignment rules: `nil` belongs only to `any`/`?` (and to a union that has `any`
among its alternatives), so `(nil is int)` is `false` even though `var int i := nil` is accepted;
an **open** array/dict is checked **deeply** — every element, every dict value (keys are not
checked) — while a **marked** one is judged by its type (`var array[any] a := [1]` is not
`array[int]`); a tuple by arity and every position; a container that contains itself is handled (a value/type pair
already being checked counts as `true`); a proc/func type contains the procs, funcs, bound
methods and built-ins whose signature is a subtype of it (see "Type model"); a class contains its instances and those of the classes that derive from it or declare
conformance to it (`classObj::derivaDa`). An operand that is not a type (a name used as type compiles to `LOAD`, so
`var int mytype := 3` then `(1 is mytype)`) throws `domain_error` (`is: 3 is not a type`).

`switch` runs. The selector is evaluated once and stays on the stack; each `case` constant is
`<const>` + `CASE Lbody` (pops the constant, jumps if equal, keeps the selector; a constant of a
different type, or a `nil` selector, simply doesn't match), then `GOTO Lnext`; every body and the
`else` (implicit when absent) start with `POP`, every body ends with `GOTO Lend`. No fall-through,
first matching `case` wins. `case -1` emits a single `INT_CONST -1`, not `UMINUS`; `case +1`
emits plain `INT_CONST 1` (unary plus emits no p-code anywhere; in a `case` only an integer
may follow it).

`switch type <expr>` runs (change switch-type): same shape as `switch`, but each `case` lists
**types** (any type expression: base, `T!`, unions, `array[...]`, tuples, signatures, classes,
enums, aliases, `with` types, `m.T`) or `nil`, and the first `case` with a type the selector belongs
to wins. Membership is **`is`'s rule** (`staIn` with `regolaIs` and the running interpreter, as
`catch`): `nil` belongs only to `any`, open containers are checked element by element, derived and
conforming classes match, a `with` predicate always runs. Each type compiles to `<type>` +
`CASE_TYPE Lbody` (142, `pcodeCaseType`, not in `pcodejump[]`: pops the type, jumps if the selector
— which stays — belongs to it); `case nil` is `NIL` + the usual `CASE`. A `case` value that is not a
type is `switch type: <v> is not a type` on the `case` line, only when that `case` is tried (`any`
as `theNil` is a type). Grammar: its own head `SWITCH TYPE expr EOL` and `type_case_*` rules
sharing `switch_stm`/`case_else` (no lemon conflicts); a constant in a `switch type` (`expected a
type or 'nil'`) and a type in a `switch` are syntax errors; the `switch` p-code is unchanged.
Branches are blocks. Not done: binding a narrowed variable (`case int i`), exhaustiveness and
unreachable-`case` checks. Fixtures: `test/switch_type.cpl`, `test/switch_type_err.cpl`.

`for` runs (`to`/`downto`, with or without `step`). Start, end and step are evaluated once, in that
order (a missing step is `INT_CONST 1` for `to`, `INT_CONST -1` for `downto`), then
`FOR_TO i`/`FOR_DOWNTO i` checks that `i` is declared **in the current context** (not just visible
from a superlevel — the `for` never declares it), that all three are `int` and that the step sign
matches the direction (step 0 is an error), stores the start in `i` and leaves end and step on the
stack. The loop is `LABEL Ltest`, `LOAD i`, `FOR_TEST Lend` (pops the value, jumps out once it is
past the end in the step's direction), body, `FOR_NEXT i` (`i:=i+step`), `GOTO Ltest`, `LABEL Lend`,
`POP`, `POP`. `i` is re-read every iteration, so assigning it in the body affects the loop; after the
loop it holds the first value past the end. Errors throw `domain_error` (reported as below). A loop
is left only by falling out of it or by an exception: `break` and `return` are **excluded from the
language by design** and must never be added.

`for int i := ...` (change variabile-nella-testa) declares `i` itself: a block variable of a head
block wrapping the loop (see "Block scopes"), `BLOCK_VAR i.<n>` before the start expression,
`FOR_TO`/`FOR_NEXT i.<n>`; `i` is visible in the body only, not in start/end/step, and does not
exist after the `end` (`? i` is `name not found`). A name already declared in the body or module so
far is `name 'i' is already declared outside this block`; in a func a module name does not count.
`for float x := ...` fails like a `for` on a `float` variable. Fixtures: `test/variabile_testa.cpl`,
`test/variabile_testa_err.cpl`.

**`while` and `until` in a loop head** (change chiusura-for-each): after the collection of a `for each` or a comprehension, `with` (false: skip), `while`
(false: leave, before the body) and `until` (true: leave, after the body; not evaluated for a skipped element), any order, each once (`'while' is
repeated`). `foreach_cl`/`compr_head`/`dcompr_head` with `cl_apri`; `clausolaChiudi` puts `while` before `with` (`emit_rotate`) and detaches the p-code of
`until` (`emit_stacca`), which `foreachChiudi` puts back after the body: `<until> IF_FALSE T` in place of `GOTO T`. **The head is always at the end of the
buffer and nobody has recorded positions inside it: keep it so.** With loop invariants, a copy of them with new labels (`copiaConLabel`; **a new jump
pcode must be added there**) runs on the exit of `until`. No new pcode, no version bump, interpreter unchanged; the other sources give the same `.pcd`.
`verify`: `salta` runs the invariants of the head (`modoInv` 1) on every backward `IF_FALSE` too; before, a `with` filter calling a func that broke an
invariant left it `proved`. Checked against a Python model with random programs (interpreter, `native auto`, `assert proved`). Fixtures:
`test/foreach_chiusura.cpl`, `test/foreach_chiusura_err.cpl` (compile errors), `test/verifica/chiusura.cpl`. Spec: `foreach-statement`, `array-comprehension`,
`dict-comprehension`, `loop-invariants`, `contract-verifier`; the change is archived as `2026-12-25-chiusura-for-each`.

`for each` runs on arrays, dicts and tuples (`for each v[,k] in x [with cond]`). The collection is
evaluated once and `FOREACH_INIT` replaces it on the stack with an internal iterator;
`FOREACH_VAR v` / `FOREACH_KEY k` check that each name is declared **in the current context** (same
rule as `for`) and register it in the iterator; the loop is `LABEL Ltest`, `FOREACH_NEXT Lend`
(jumps out when finished, otherwise stores value and key straight into the context, with the
`--typecheck` rules of `STORE`), `[<cond> IF_FALSE Ltest]` for `with` (a filter), body,
`GOTO Ltest`, `LABEL Lend`, `POP`. Array keys are the 0-based `int` index; tuples have no key
(`FOREACH_KEY` on a tuple is an error); dict keys are always `str` (the dict stores `print()` of
the key) and the **dict visiting order is unspecified** — the hash map's. The dict's keys are copied
when the loop starts, so keys added in the body are not visited while values are read at visit
time; arrays are visited live by position. Any other value is a runtime error. (No
`break`/`return`, by design: the iterator is popped at `Lend` or dropped with the stack by an
exception.)

`for each int v[, str k] in x` (change variabile-nella-testa) declares the variables itself, like
`for int i`: visible in `with` and body, not in the collection nor after the `end`; each turn
assigns with `STORE`'s rules (promotion, `--typecheck` message naming `v`, not `v.<n>`). With two
variables **both or neither** have a type: the mixed forms are their own rules (`foreach_in`,
`dcompr_in`, `dcompr_zip`, through `foreachVariabili`) and give `declare both 'v' and 'k' in the
loop head, or neither` (counted, at the untyped name); two equal names are `already declared in
this block`. Without types the p-code is byte-identical to before.

Array comprehensions run (`[e for each v[,k] in x [with cond]]`) and reuse the `for each` loop:
`ARRAY 0` (the result), the collection, the same loop head, `[<cond> IF_FALSE Ltest]`, `<e>`,
`COMPR_APPEND` (appends the top value to the array under the iterator and pops it), `GOTO Ltest`,
`LABEL Lend`, `POP` — the result stays on the stack. The parser emits `e` before the collection,
so the `array_compr` action moves its p-code into the loop with `emit_rotate()`; the start is
marked by the `lsq` nonterminal shared with `array_const`. Variables follow the `for each` rules
(declared in the current context, keep their last value); the result is an open array.
With a type in the head (`[v * 2 for each int v in a]`, also both dict forms) the comprehension
declares the variables, visible in the expression and `with` only. The expression is compiled
**before** the head, so its accesses name the written `v`: `comprSposta` (instead of the plain
`emit_rotate`) moves `[S, mark)` to the end and re-emits it line by line, replacing in `LOAD`,
`LOAD_LOCAL`, `LOAD_MODULE` (-> `LOAD_LOCAL v.<n> <pos>`), `STORE`, `STORE_LOCAL`, `STORE_MODULE`
(-> `STORE_LOCAL`), `LOADREF`, `FOREACH_VAR`, `FOREACH_KEY` the operand equal to `v` with the hidden
name (`pcodeRiscritto`); `mark` now comes from `for_each`, before the head's type and `BLOCK_VAR`.
A nested comprehension that declared its own `v` was already rewritten (`v.<k>`), one without a type
uses the new `v`. In a method the class's `usati` entries for `v` added since `lsq`/`lbr`
(`marcaCompr::nu`) are dropped, so no `CLASSUSE v`. Known limit: assignability checks already ran on
the expression, so `[v := 1 for each int v in a]` in a func with a module constant `v` is `'v' is a
constant` (rename). A typed comprehension inside the expression of a typed one makes compiler and
frame positions diverge for the inner variable (`LOAD_LOCAL` falls back to the lookup by name).

Dict comprehensions run in two forms, both with exactly two variables (the one-variable rules are
commented out in `cpl2.gram`, so `{k:v for each x in a}` is a syntax error):
`{ke:ve for each v,k in x [with cond]}` (value and key of the `for each` on `x`; a tuple is an
error, it has no key) and the parallel form `{ke:ve for each v:w in A : B [with cond]}` (`v` gets
the elements of `A`, `w` those of `B`, position by position). Same shape as the array
comprehension: `DICT 0`, the collection(s), the loop head, `[<cond> IF_FALSE Ltest]`, `<ke>`,
`<ve>`, `COMPR_APPEND 2` (stores the pair into the dict under the iterator via `storeslice`, so
the key is `print()`ed like in `DICT n` and a repeated key keeps the last value), `GOTO Ltest`,
`LABEL Lend`, `POP`. The start is marked by `lbr`, shared with `dict_const`. No new pcode: the
parallel form emits `FOREACH_INIT 2`, which replaces the two collections on top with one
`zipIter` whose value comes from `A` and whose "key" is the element of `B`, so
`FOREACH_VAR`/`FOREACH_KEY`/`FOREACH_NEXT` are unchanged; when only one of the two runs out,
`FOREACH_NEXT` raises a runtime error (different lengths). Without an operand both
`FOREACH_INIT` and `COMPR_APPEND` keep their old meaning, so existing p-code is byte-identical.

`import` without `from` loads and executes modules: the dotted name is mapped to a `.pcd` path
by replacing `.` with `/` and appending `.pcd`, searched relative to the directory of the p-code
that contains the `import` (and propagated to imported modules), then in `--path` and `lib/` (see "Module search"). Each module is loaded once and
cached in `sys`; it runs in its own context with `theBuiltIn` as superlevel, locked for the
process lifetime. `IMPORT` validates the N string names on top of the stack, calls `loadModule`
for each in order from bottom to top, removes them without printing, and raises `domain_error`
if loading fails. After a successful load, `IMPORT` also adds to the importing context one
symbol named after the last dotted component (`q1` for `q1`, `x` for `a.x`) whose value is the
module context; if the name already exists (the same module imported twice, `import a.x` then
`import b.x`, a `var` with that name) the import fails with `name already in context`, and no
module name is copied unqualified.
Module names are read and written through it (`q1.i`, `a.x:=5`) via `LOADX`/`STOREX`, which are
now implemented (with an inline cache, see "Wiring").

`from <module> import n1, ..., nk` runs. The p-code is unchanged (`IMPORTID`/`IMPORTIDX` for the
module, one `IMPORTID` per name, `FROM k`); `pcodeFrom` loads the module exactly like `IMPORT`
(`theSys.loadModule`: cache, native modules, relative path) but creates **no** module symbol: each
name, in list order, is declared in the current context with the value **and declared type** it has
in the module (`posizioneDi`/`slot`/`tipoSlot` on the module context, then `context->add`). It is a
**copy**: `x := 5` in the importer doesn't change `a.x` and vice versa; funcs, classes, enums and
types keep their own module, so an imported `f` still reads `a`'s `x`. Only names the module
declares count (`posizioneDi` doesn't climb to `theBuiltIn`), re-exported import symbols included.
The compiler already declares each name in the module scope (`fromid_list` in `cpl2.gram`), so later
uses are `LOAD_LOCAL` and the positions match the order `FROM` adds them. The list takes simple
names only (`from a import b.c` is a syntax error; the module may be dotted). Errors: `import
failed: <module>`, `from <module>: name '<name>' not found`, `name already in context`; names added
before a failing one stay. Not covered: `as`, `*`. Fixtures: `test/from_mod.cpl` (empty `.out`),
`test/from_uso.cpl`, `test/from_err.cpl`.

**Native modules** are built-ins written in C++ that a program sees only after `import <name>`
(the always-visible ones live in `theBuiltIn`, printed as module `builtin`). They are declared
between `NATIVE_MODULE(time)` and `END_NATIVE_MODULE`, which open and close the namespace
`nativo_time` redeclaring `bi_modulo`: `BUILTIN_FUNC`/`BUILTIN_PROC` and `END_BUILTIN` read
`bi_modulo` lexically, so the same macros put a built-in either in `theBuiltIn` (file scope,
`"builtin"`) or in the registry `moduliNativi()` (module name -> list of name and factory). The
factories run only at the first `import`: `sys::loadModule` checks the registry **before**
deriving the `.pcd` path, so a native module wins over a file with the same name (`import time`
never reads `time.pcd`), and builds a `nativeModuleObj` (a `moduleObj` with no `pcodeProgram`,
superlevel `theBuiltIn`, locked and cached like the others) with the GC paused while the
factories allocate. Its `store()` throws `<module>: names of a native module cannot be assigned`
and its `contestoPosizionale()` is `nullptr`, so the `STOREX` inline cache cannot bypass it.
The first one is `time`: `time.Date(bool! utc:=false)` (today's `date`, local time zone or
UTC) and `time.Milliseconds()` (`int` milliseconds since process start, `steady_clock`, 64-bit:
no practical limit). `time` stopped being a reserved word
for this: the time-of-day type is spelled `clocktime` (`parser.c`, still
`TOK_TIME`). Fixtures: `test/time_mod.cpl` (with `test/time_imp.cpl`, a module with an empty
`.out`; `runtest` compiles imported modules with `--jit`, so the order no longer matters), `test/time_mod_err.cpl`.

**Generators** (change generatori): `func int f(...) generator` (among the modifiers; not on a proc, no `@`, `result`, `post`, `native`) with `yield e` in the body,
never inside `try`/`catch`/`finally`. The call gives a value of type `generator[int]`; methods `Next()`, `Eof()`, `Close()` (not pure). `generator` and
`yield` are reserved words. P-code (no version bump, none in `pcodejump[]`): `GENERATOR_TYPE` (171) after the element type, `GENERATOR` (172) after the
last `pre` of the head, `YIELD` (173). **Runtime**: the call is an ordinary one (binding, `STATE_PRE`, `pre`s); `GENERATOR` moves the frame's content into a frame of
its own, outside the LIFO stacks, held by the generator object with `prg`, `pc` and the piece of stack of the open loops; `riprendi()` puts the piece on the
**consumer's** stack and runs a nested `ciclo()`, like `pcodeTry`; `YIELD` stops it. A generator in use by itself is `Next: the generator is running`; an error in
the body reaches the consumer with the body's line and finishes the generator. Class invariants are checked at every suspension and at the end.
Covariant type; no key in `for each`; `const` does not freeze it, `Clone` shares it, `Save` rejects it. `contextObj::add` is `noinline`: without it the new code
changed the inlining on the call path (callgrind now: `fib(20)` 22.457.168 -> 22.463.397, method loop 2.802.562 -> 2.808.198, start-up only). Bodies are translated to C++ too: see "Generators in `native auto`".
**`verify`**: a `for each` over a value that may be a generator (`any` too) has the effects of a call at each turn (before, code after such a loop could be
wrongly `proved`); `forseGeneratori` does the same at loop heads and `try`. `YIELD`: obligation `type of yield`, the invariant, then `effetti()`. `pre of generator.Next`
uses the SMT function `fin(id, version)`; `Unita::genInfinito` (from `riassunti`) marks a body that never reaches its end, `sempreAperto` the uses that
cannot have closed it (a `catch` counts as closing). The `with` predicate of a `for each` variable is a hypothesis at every turn, on any collection. Not modelled: `the
generator is running`. Not done: `post`, `yield` in a `try`, `Next(fallback)`, delegating to another generator, `pure generator[T]` as a type, parallel chains
(`parllelism.cpl` 11). Random programs against a Python model, `proved` obligations included: `generatori_casuali.py <first seed> <count> <dir> [--verify] [nativo]` (25 of them
in `verify_test.sh`). Fixtures: `test/generatori.cpl`, `test/generatori_classi.cpl` (+ `generatori_mod.cpl`), `test/generatori_err.cpl`,
`test/verifica/generatori.cpl`. Manual: `docs/generatori in cpl2.md` (every ```` ```cpl2 ```` block is a whole program followed by its output). Spec:
`openspec/specs/generators` (plus requirements in `foreach-statement`, `generic-inference`, `contract-verifier`, `native-translation`,
`builtin-descriptions`); the change is archived as `2026-12-25-generatori`.

**Generators in `native auto`** (change generatori-in-cpp): a generator is translated like any other func, always with a mixed body; only hand-written `native` stays `a generator cannot be 'native'`. The C++ function runs from one resume to the next `yield`: there it moves its variables into a struct (`statoM`, `yieldM`,
`componiM` in `misto.c`), records which `yield` it is at and returns; at the next resume it takes them back and does a `goto` after that `yield`. This is legal only because `yield` is never inside a `try` or an `own`, and all C++ variables are declared at the top: **keep both true; a new kind of C++ variable in a body must also go into the
state.** Of the stack slots only those below a `yield` are saved (`pilaYield`). Objects need nothing: they are in the generator's frame and in its piece of stack. P-code: `GENERATOR`, `LINE`, `NATIVE`, body (no new pcode); every resume runs `NATIVE` (`pcodeNative::generatore`), which after a `yield` leaves `pc` on itself. `yield` is
the usual pcode through `step`, its type checked also without `-c`. **Interface version 5** (`cpl2_native.h`): `cpl2_call5` = `cpl2_call4` + the state pointer and its destroy function, owned by `generatorObj` (`liberaStato`: at the end, on an error, on `Close`, when collected); a generated file declares 5 only with a translated generator.
A started generator cannot be handed to a thread, so the state never moves. A generator with a computation between two `yield`s: 255 -> 4 ms; a million `yield i`: 105 -> 74 ms; one that only passes strings on: 135 -> 150 ms. Callgrind: start-up only, +2 `Ir` per element of an interpreted generator. Tests: `test/native_generatori.cpl`, and in
`native_test.sh` 32 random programs translated (`SEMEG=100` for others; `CPL2=<interpreter>` for another interpreter). Not kept: a library of version 5 among the fixtures (`test/native_v5/`). Spec: `native-translation`, `generators`, `native-libraries`; the change is archived as `2026-12-31-generatori-in-cpp` with one open task, the check on Windows.

**Threads** (change thread-a-turno): `start f(x)` runs a func, proc or method written in cpl2 in a thread and gives a `thread[T]` (`Join`, `Result`, `Finished`; built-ins `Join(tt)`, `JoinAny(tt)` = position of the first finished). **They run together** (change thread-insieme, 2026-12-31; before, one at a time), one per core.
**`turni.cpp`** (included by `interpreter.cpp`): a thread is *free*, or has the **exclusive moment** (`insieme::esclusivo`, RAII, in `gccommon.h`), when all the others are stopped at a line, in a wait or in an allocation. It is used for what is rare: GC marking, `start`, the end of a thread, long waits, tables filled at first use, declarations in a module,
class bodies at `ENDCLASS`, instantiations of generics. Who wants it arms `P_LINE` (`armaDone`): without requests nothing is tested. **Entering it is a point where the GC may run, like an allocation** (lock what no root reaches); leaving it is not. **A new global variable that stays set while p-code runs must be `thread_local`** (without constructor: a guard at each access costs, hence the frame stacks are `thread_local` pointers);
**a table or cache shared by the threads is filled in the exclusive moment, after looking again; a hint kept in a pcode is read once and written with relaxed atomics; a new wait uses `attesa.h`; no allocation and no wait while holding one of the small mutexes** (`own`, channels, pipes, handovers, timers). Reading a frozen object must not write to it (`loadDirect` does not materialize it). The GC has a list of objects per thread (`gc::Heap`): one thread marks while all are
stopped, each sweeps its own when it restarts; with threads the threshold is 100,000 objects each (`GC_MIN_THREAD`). The text of a `?` is written in one go (`scriviUscita`). C++: hand-written bodies one thread at a time per library (`lucchettoDi`), without stopping the others; translated ones look at `cpl2_ferma->wanted` (`giro`) at backward jumps and at the entry of bodies that call others: **interface version 6** (`cpl2_library6`, `cpl2_stop`), declared
by every module with a `native auto`; the member sites are `thread_local`. `tipocheckOpzione` belongs to the thread; `typecheck(on)` sets it in all. Main thread only: `import`, `term`, `ipc`, timers, `Done`s. **Arguments are always handed over** (owner's decision; the result too): the content moves to a new object and the old one is a shell
(`guscio`, the number of the handover), so `a[i]` and `o.x` fail on their own and only the error branch looks at the mark; **a new way to read a container or an instance must call `intero`/`interoOgg`**. `const` values stay with everybody. Files, pipes, sockets, zips and generators have an owner thread (`conPadrone`).
Module variables: constants, or `shared` (`var int n := 0 shared`, also `local`) inside `own a, b [when c] ... end`; anything else is a runtime error in a thread. At the end of `own` the variable takes back everything it reaches (owner's decision). `own`, `Join`, `Result` inside `own` are errors; `all threads are waiting` when nobody can go on.
If the main program stops with an error the others are stopped with `filoFermato`, which no `catch` may hold (`dafermare()`). P-code (no version bump, none in `pcodejump[]`): `START` 181, `OWN` 182, `OWN_WHEN` 183, `ENDOWN` 184, `SHARED` 185, `THREAD_TYPE` 186. `thread` is a reserved word; `start`, `own`, `when`, `shared` are contextual, so
`start (e).f()` is a call of a func `start`. `native auto` (change own-in-cpp): `own` is translated too, in `misto.c` (`apriOwn`, `chiudiOwn`) as a C++ `try` around condition and body; `OWN`, `OWN_WHEN`, `ENDOWN` run through `step` (`passoOwn`), and `step(-1)` in the `catch (...)` closes an interrupted one
(`ownInterrotto`): no change of the interface version. A thread has at most one open `own` (`filo::own`); the interpreter uses the same functions (`prendi`, `ownCondizione`, `ownLascia`). A loop of calculations with an `own` per turn: 441 -> 7 ms; 200.000 empty `own`: 24 -> 20 ms. `verify`: `start of f` (from the effects, `error:`/`reason:`), `pre of thread.Result`, `pre of JoinAny`; at `own` the listed variables become unknown and `when` is a fact in the body; the `post`s of a started func are not facts.
Callgrind without threads: `fib(20)` 22.708.184 -> 22.800.254, method loop 84.747.979 -> 85.626.710, module variables 68.436.839 -> 69.193.294, array and dict loop 147.440.373 -> 148.898.571. 100.000 `own` on an int: 15 ms; `own` on an array of 10.000 instances: 3 ms each. Together, 8 threads on 8 cores: calculations 0.54 -> 0.10 s, objects 1.09 -> 0.30, a queue with `own ... when` 4.01 -> 0.29; one `own` every 10 turns is slower than one thread (0.16 -> 0.44); 16 -> 57 MB. Callgrind without threads, before -> after: fib 22.811.563 -> 23.819.751, methods 50.703.429 -> 51.749.709, arrays 82.135.098 -> 78.368.637, module variables 31.652.225 -> 32.116.368; a tiny translated recursion 74 -> 143 ms.
Not done: a parallel GC, a way to say that a hand-written library supports several threads, stopping one, a timeout for `Join`, `shared` attributes. Tests: `test/thread*.cpl`, `test/native_thread.cpl`, `test/native_own.cpl`, `test/verifica/thread_start.cpl`, `make && ./thread_test.sh [<interpreter>]` (compile errors, end of a program, session, translated bodies, 150 random programs of `thread_casuali.py <first seed> <count> <dir>
<interpreter> [<verify>|-] [nativo]` against a Python model; `nativo` translates each program to C++, 24 of them in the script). After touching the threads, the GC or a global compile the interpreter three ways and run on each the fixtures
`thread*`, the three random generators and `./thread_parassiti.sh <interpreter> <dir> [fixtures]` (every fixture while two other threads work, some minutes for all): `-O1 -fsanitize=thread -DGC_MIN_THREAD=2000` (**zero reports**, harmless ones included, or they hide the real ones; translated bodies too, with `CPL2_CXXFLAGS="-O0 -fsanitize=thread"`), `-O1 -DGC_MIN_OBJS=50 -DGC_MIN_THREAD=50 -DSOSTA_A_OGNI_RIGA`
(a stop at every line), `-fsanitize=address,undefined`. Never compare the order of the output of two threads that do not wait for each other. Manual: `docs/thread in cpl2.md`. Spec: `threads`, `shared-variables`, `object-handover` (plus requirements in `contract-verifier`, `os-module`); the first change is archived as `2026-12-31-thread-a-turno` with one open task, the check on Windows; the second as `2026-12-31-thread-insieme`, with the same open task. The translation of `own` is archived as `2026-12-31-own-in-cpp`, with the same open task.

**Channels** (change canali): `channel[T](n)`, a queue between threads with at most `n` values waiting: `Send`, `Next`, `Eof`, `Close`, `Len`, `for each` (no key), an `Iterable[T]`. No grammar and no pcode: `channel` is a predefined name (`theCanaleNome`, in `theBuiltIn`), whose `[T]` gives a `channelType` (`istanziaInPila`, or `slice`);
`channelObj` is in `turni.cpp`. `Send` checks type and room first, then hands the value over with `cessione` to nobody (`a=0`, like a `shared` variable): a failed `Send` hands over nothing, and the first thread that uses a received file owns it. The channel itself is never handed over (`COMUNE`). `Eof` puts the value aside for the thread that asked (`tenuti`);
`restituisciTenuti` gives it back when that thread ends. Each event wakes **one** waiting thread, which checks again; **whoever leaves `aspetta` or `spedisci` with an error must pass the wake-up on**, or another thread sleeps forever. Not inside `own`. One `Close` for both sides, no separate rule for reading a sent object (owner's decisions, 2026-12-31).
`native auto`: steps of the interpreter; `misto.c` makes `LOADX Send` and `LOADX Result` a step too, because the hand-over message takes its line from `pc`, which the sites of the C++ do not move: **a new built-in that calls `nuovaCessione` goes there.** `verify`: genre `#channel`, `Val::canale`/`TipoD::canale` for the bare name, obligations `capacity of channel` and
`type of element`; waiting has no effects, `Send` of an object is `cedi()`; whether the channel is still open is not said. Callgrind: start-up only (+10k `Ir`). 200,000 ints: 0.13 s, against 12 s of a queue with `own ... when` on both sides. Not done: waiting on several channels, a timeout, capacity 0, `channel[int!](n)` in an expression (use a `type`).
Tests: `test/thread_canali.cpl`, `test/verifica/canali.cpl`, `thread_test.sh` (stalls, 300 random programs of `canali_casuali.py <first seed> <count> <dir> <interpreter> [nativo]` against a Python model, 16 translated). Manual: `docs/thread in cpl2.md` 10. Spec: `channels` (plus requirements in `object-handover`, `threads`, `contract-verifier`); the change is archived as `2026-12-31-canali` with one open task, the check on Windows.

**`start` on a generator** (change start-sui-generatori): `start g(x)` gives a `channel[T]` (capacity 100) filled by the body in a thread; no grammar, no pcode. The head runs in the thread like that of a func (`pcodeGenerator` calls `testaFinita`), then `spedisciTutti` in `turni.cpp` resumes the generator and puts each value in the channel; the message of the
hand-over takes its line from `generatorObj::pcYield`. **`filo::canale` does not keep the channel alive** (its destructor sets it to `nullptr` and wakes the thread), so an abandoned generator ends: **after every wait look at `me->canale` again**. `cercaAbbandonati` runs a collection before `all threads are waiting`; `nessunoVaAvanti` decides who gets that error, called by whoever is
about to leave the turn for good, **a thread that ends included** (it was missing with the first version of channels: a reader already waiting when the last writer ended without `Close` hung). An error of the body goes to every reader that gets to the end (`channelObj::produttore`); it is printed at the end of the program only if nobody ever read nor closed the channel, because a lazy generator
would not have got there. `verify`: `nuovoDaStart` (thread, channel, unknown), obligation `start of g`. Tests: `test/thread_generatori.cpl`, `test/verifica/start_generatori.cpl`, `thread_test.sh` (ends of a program, 400 random chains of `start_casuali.py <first seed> <count> <dir> <interpreter> [nativo]`: the same program with and without `start` must print the same, 16 translated).
Not done: choosing the capacity. Manual: `docs/thread in cpl2.md` 10. Spec: `threads`, `channels`, `object-handover`, `contract-verifier`; the change is archived as `2026-12-31-start-sui-generatori` with one open task, the check on Windows.

**`start max n f(x)`** (change start-max): a thread only if fewer than `n` are alive (all but the main one; `theQuanti`, read without stopping anybody, looked at again in the exclusive moment), else the call runs at once in the current thread (`sulPosto` in `turni.cpp`), outside the exclusive moment. `max` is contextual (`TOK_MAX`, only after `start`
and before a number or a name on the same line). P-code: the number **under** the callee, `START "<n> M"` (flag `CALL_MASSIMO`, only for `START`; no version bump, no new pcode). **Same rules in both cases** (owner's wish: no non-orthogonal rules): during the call `theSecondario` and `theGuardaModuli` are on, also in the main thread; the arguments are handed over
from the thread to itself at the end of the head, an error of the body stays in the `threadObj`. The head: `interp::posto` is set, and `procObj::chiama`/`chiamaPromesse` call `testaSulPosto` between binding and body (**whoever writes another way of running a body must call it too**). `filo::posto` is the stack of the calls running so (`postoStart`): it also holds the channel
elements they keep. A `Done` is not part of such a call: `lasciaPosto`/`riprendiPosto`. Always errors, before looking at the room: a generator, an open `own`. A callee that waits for its caller stalls (documented). `leggiTesta` is remembered in the layout, `thread[T]` in the `funcObj`. `verify`: `type of max`; `start of f` refuted for a generator or lexically inside `own` (an `own`
open in a caller is not seen). Costs and translation: next paragraph. Callgrind without threads: `fib(20)` 23.814.607 -> 23.858.846, method loop 49.585.914 -> 49.665.814. Tests:
`test/thread_max.cpl`, `test/native_max.cpl`, `test/verifica/thread_max.cpl`, `thread_test.sh` (`thread_casuali.py ... max`: every `start` becomes `start max` 0, 1, 3, 8 or a constant, same model). Manual: `docs/thread in cpl2.md` 2, 15. Spec: `threads`, `contract-verifier`; the change is archived as `2026-12-31-start-max` with one open task, the check on Windows.

**A fast `start max`** (change start-max-veloce): with no room it is a test (`theQuanti`, alone in its cache line) and a call. **Interpreter** (`turni.cpp`): `leggera`/`sulPostoLeggera` run a module func with all its parameters by position and nothing to hand over on the launcher's own stack, `threadObj` created after the body (its memory is
reused); heads run through `testaSulPosto`. Anything else goes through `sulPosto`. `pcodeLoadXResult` (built by `makePCode` for `LOADX Result`) gives the value of a finished thread and skips the `CALL 0`; **`oggStep` must not skip it**, because in a mixed body the C++ makes that call. With room: `avviaMax` -> `lancia` gives the job to an idle thread of the pool or creates
one. A place whose job took less than `MINUSCOLO` (0.1 ms) stays closed for `CHIUSO` (4 ms) (`filo::tenuto`; owner's decision, 2026-12-31): without it a recursion with no threshold was 5 times slower than in a row. `aspettaVeloce`: `Join` and `Result` wait 20 ms on a signal without stopping anybody, then the slow way; **whoever ends a thread calls `annunciaFine`**.
**C++** (`avviaMax` in `traduci.c`, only in pure bodies): a local `thread[T]` used only by `Result`/`Join`, scalar arguments and result, becomes a `cpl2::rt::filo<T>`; `lancio::f` is the body for a real thread, `testa::f` (says when the `pre`s have passed) and `pre::f` exist only for a func with `pre`s. An error of an inline call becomes a finished `threadObj` (`fallitoDaCpp`), so errors nobody asked for
are reported in the same order. A func that reaches a translated `start max` (`leggiAvvii` in `traduci.c`, `segnaAvvii` in `interpreter.cpp`: **the same rule in both**) runs its cpl2 body while an `own` is open, and is never called directly by a mixed body. **Interface version 7** (`cpl2_native.h`): `cpl2_stop` also has `busy`, `start`, `failed`, `result`, `drop`.
~60 ns per inline call interpreted, 1-2 ns translated; `fibt(33)` 800 -> 170 ms with `max 8`, `fib(25)` without a threshold 15 -> 20 (it was 500-650). Callgrind without threads: `fib(20)` 23.989.909 -> 23.993.237, method loop 50.266.094 -> 50.269.016. Fixed in passing: `parserState` was not zeroed (`sogTipi`, `parTipoFunz` read at random). Not done: `start` and `start pool` in C++, containers and
objects as arguments in C++. Tests: `test/thread_max_veloce.cpl`, `test/native_start_max.cpl`, random recursions translated and not, with 0, 1, 3, 8 places and with plain `start`: `max_casuali.py <first seed> <count> <dir> <interpreter>` (12 of them in `thread_test.sh`). Manuals: `docs/thread in cpl2.md` 2, 15, `docs/traduzione in C++ in cpl2.md` 5. Spec: `threads`, `native-translation`,
`native-libraries`; the change is archived as `2026-12-31-start-max-veloce` with one open task, the check on Windows.

**`start pool n f(x)`** (change start-pool): the launcher runs the head (binding, defaults, `pre`s, hand-over to nobody, like a `Send`) on the spot, as `start max` does, and `testaSulPosto` then saves the frame in `threadObj::lav` and leaves the call with the C++ exception `testaMessaDaParte` (**no `catch (...)` may stop it between `procObj::chiama` and
`giraQui`**). The body starts later by making the call again with the bound parameters: `frameSalvato` puts the whole frame back and `pc` goes after the head, so the checks around the call (invariants, inherited `post`s) run once. `theCoda`, `theOccupati`, `theOziosi` are guarded by `theLuPool`, not by the exclusive moment: with that at every end of a job 1000 jobs
of 0.45 ms on 4 places took 500 ms instead of 185. Creating a thread needs the exclusive moment (`avanza`); giving a job to an idle one does not (`affida`); an idle one waits 20 ms, then ends, and does not count for `start max` (`contaVivi`). `dormiInterno` gives the place back. `Result`/`Join` on a queued job run it (`subito`); on a finished one with nothing to hand
over they stop nobody. Owner's decisions (2026-12-31): only jobs of the pool count, one queue with the number of its first job. P-code: `START "<n> C"` (`CALL_CODA`). An error found after the body (an invariant) of a started call is now at the line of the `start`, for all forms. `verify`: `type of pool`, `pre of start pool`. Callgrind without threads: `fib(20)` 23.857.513 ->
23.991.048, method loop 49.664.986 -> 50.266.707. Not done: generators, named pools, a limit to the queue. Tests: `test/thread_pool.cpl`, `test/native_pool.cpl`, `test/verifica/thread_pool.cpl`, `test/thread_modi.cpl` (every kind of call; `thread_test.sh` runs it with `start max 0`, `max 5`, `pool 1`, `pool 8` and queued: same output), `thread_casuali.py ... pool`. Manual:
`docs/thread in cpl2.md` 2, 15. Spec: `threads`, `contract-verifier`; the change is archived as `2026-12-31-start-pool` with one open task, the check on Windows.

**Events and observers** (change eventi): `event e(params) [modifies list] [A >>] [until c]` in a class or a module is a proc without a body; emitting is calling it, only from the same
instance or the module. `proc p(...) observer x.e`: `x` an attribute, or a module variable or imported module for a module proc. **The link is the variable**: assigning it links, `nil` unlinks. P-code (`EVENT` 78, `OBSERVER` 81, `EMITEVENT` 88, never run before; no version bump): `EVENT e`, params, `ENDPARM`, `EMITEVENT "- e"` (pushes the observers linked now), `LABEL t`, `[A PRE 2]`, `EMITEVENT <end>`,
`[<until> IF_FALSE t | GOTO t]`, `LABEL end`, `POP`, `ENDPROC`: the `pre` is in the loop, so it is checked again after every observer. After an observer proc `OBSERVER "p x e"` (three words); at the head of its body `CHECK` `OBSERVER "x e"`
(two words) checks the event's `pre`, also for a call by hand (`preDellEvento`). **Runtime**: observed attributes have `FLAG_OSSERVATO` in the layout; module variables are written by position, so `loadPcd` replaces the writes of those names only.
Every write of an observed name must end in `scriviOsservato` -> `ricollega`: **a new way to write a variable must go there too** (`@x` and loop heads are errors). The observed object keeps its observers alive; `Clone` and `Save` do not copy the list. Class
invariants are checked at every emission. Declaration rules are decided at `ENDCLASS` (or at the `OBSERVER` of a module proc); **`tabellaClasse`/`controllaOsservatore` in `verify.cpp` repeat them with the same messages**. `storeSlotInLinea` is `always_inline` only for
`storeDirect`: without it gcc stopped inlining `storeSlot` there (+10 `Ir` per attribute write). Fixed in passing: calling a method on a temporary of a class with invariants used freed memory (`tieni` in `methObjInv`/`methFuncObjInv`).
**`verify`**: each side is checked against the event only. Observer: `modifies of T.e` (fixed, from the effects), the event's `pre` is a hypothesis at entry (`apriOsservati`) and `pre of T.e at the end`, `pre of P.p when observing T.e`. Emitter: `emission of T.e`,
`invariant of T`, `pre of T.e`; afterwards state version 10 keeps the attributes and module variables that `modifies` does not name; if some observer read is not proved to respect it, what follows is `proved assuming observers`
(`Ctx::ipotesiOsservatori`). Callgrind (attribute loop + `fib(18)`): 77.295.758 -> 77.256.742. Not done: `observer C.e` (a class, linked by hand), weak links, generic events, the `pre` of an event of another module in `verify`. Random programs against
a Python model: `eventi_casuali.py <first seed> <count> <dir> <interpreter> [<verify>]` (150 of them in `verify_test.sh`; it finds two `verify` broken on purpose). Fixtures: `test/eventi.cpl` (+ `_mod`), `test/eventi_oggetti.cpl`, `test/eventi_err.cpl`,
`test/verifica/eventi.cpl` (+ `_q`), `dichiarazioni/c82`-`c97`. Manuals: `docs/eventi in cpl2.md` (every ```` ```cpl2 ```` block is a whole program, followed by its output), `docs/classi in cpl2.md` 1.6, 6.1, `docs/verify in cpl2.md` 3, 4, 5.4. Spec: `events`,
`event-observers` (plus requirements in `contract-verifier`, `pure-functions`); the change is archived as `2026-12-27-eventi`.

The native module **`file`** (change modulo-file): text files. `file.File` is a type
(`fileType`, a `baseType` named `File` whose `call` with no arguments replaces itself on the stack
with a closed `fileObj`; arguments: `file.File: the constructor takes no parameters`), registered in
`moduliNativi()["file"]` by a hand-written factory returning the singleton `theFileType` (released
in `releaseSysObjs`): a native module name may be any object, not only a built-in. `fileObj` holds a
`FILE*` (`nullptr` = closed), the name and the mode (or, with `memoria`, a `file.MemFile`'s text: see
"Serialization" below, which also added the methods `Save`/`Retrieve`); it prints `<File a.txt r>`/`<File closed>`,
its methods are `NATIVE_METHODS(File)` (`BI_SELF_File`), and its **destructor closes the file**, so
a `File` left open is flushed and closed when the GC collects it and at the end of the program.
Methods: `Open(name, mode:="r")` (proc: errors `Open: invalid mode: x`, `Open: cannot open <name>:
<strerror>`, `Open: the file is already open`), `Close()` (nothing on a closed file), `Read()` (the
next line without `\n` and a `\r` before it; the last line also without `\n`; `Read: end of file`),
`ReadAll()` (to the end, `""` at the end), `Write(text)`, `WriteLine(text)` (adds `\n`), `Eof()`
(looks one character ahead: true on an empty file before any read). Reading a closed or writing
file is `<method>: the file is not open for reading`, writing a closed or reading one `... not open
for writing`. Modes `"r"`, `"w"` (create/truncate), `"a"` (create/append), always opened in binary
(`"rb"`...: no `\n` translation on Windows). Module functions: `Open(name, mode:="r")` returns a
`File` or **`nil`** when `fopen` fails (an invalid mode is still an error; `BI_RIT_File`),
`Exist(name)` (true only for a regular file), `Size(name)` (bytes, `-1` if not a regular file,
64-bit: no practical limit), both through `std::filesystem` with
`error_code`. Relative paths are relative to the process's current directory. Fixture:
`test/file_mod.cpl` (`\r\n` and the GC closing were checked by hand: cpl2 strings have no escapes).

**Serialization** (change serializzazione): `f.Save(value)` / `f.Retrieve()`, methods of `File`, write
and read one value in a text format compatible with the old interpreter `cpl` (design notes and the
owner's decisions D1-D8: `serialization.cpl`). Format: one line per simple value, no indentation, no
header: `nil`/`true`/`false`; numbers start with `+`/`-`/digit (a float has `.` or an exponent,
`+inf`/`-inf`/`+nan`); `"text` with no closing quote (`\n`, `\r`, `\\`); `#2026-12-20`,
`#2026-12-20 10:30:00.250`, `#10:30:00` (no final `#`); `e m.colore.rosso` (`e m.C.tono.scuro`: `enumType::
dichiarante`, set by `pcodeEnum` from `context->getName()`); `[`...`]`, `{` key value ... `}` (keys
sorted), `|>`...`>|`, empty `[]`/`{}`/`||`; `i m.C`, `name=value` lines in alphabetical order (the value's
first line after `=`), `I`; `O<n>` for an instance/array/dict/tuple already written (numbered from 1
in encounter order, before the content; per `Save`/`Retrieve`). `serializzatore` (after
`NATIVE_METHODS(instance)`) builds the whole text, then writes it: a `Save: cannot serialize <v> at
value[1]["f"]` (functions, classes, types, modules, errors, files, instances of generic classes:
`classe()->origine`) writes nothing. Attributes (`attributoSerializzabile`): class layout names without a
dot whose class slot is `nil` (or not a method/template/state/type); read without materializing.
`lettore`: objects numbered at creation and locked (`lockgc_ptr`) until the end; an instance: module by
the longest dotted prefix that is cached/native/has a `.pcd` (or a `.cpl` with `--jit`), loaded with
`theSys.loadModule` like an `import` (a main program's module too: re-runs it, documented); class found
by `posizioneDi` (`dynamic_cast<contextObj*>`: `contestoPosizionale` is `nullptr` for classes); no
`Init`, `eseguiInizializzatori`, then each attribute through `inizializzaCostante` (promotion, marking,
`-c`, ignoring const/state flags) and `congela` on a const slot; unknown attribute: `m.C has no attribute
w`; invariants after the whole value (`chi` = `Retrieve`). Errors `Retrieve: <file>:<line>: <msg>`
(`MemFile` instead of the name; `fileObj::riga` counts lines read since `Open`/`SetText`).
**`file.MemFile`**: `fileObj` with `memoria` (text in a `string`, read position, mode `'b'` = read and
write; one class, the I/O operations `leggiRiga`/`leggiTutto`/`scrivi`/`fine` choose the form; all
`File` methods rewritten on them, same messages). `memFileType` is a `baseType` registered in the
module like `File`; `fileType::contieneValore`/`accettaSottotipo` accept it, so a `MemFile` is a
`File` for `-c`, `is`, `switch type`, parameters. `fileObj::load` looks in `NATIVE_METHODS(MemFile)`
(`SetText`, `Text`) then in `File`; `nomiDefiniti` lists both. Prints `<MemFile rw>`, `<MemFile x.txt
a>`, `<MemFile closed>`. `Dict` of a `File` now lists `Save`/`Retrieve` (`test/file_mod.out`
updated). No p-code change. Callgrind: `fib(22)` +7k `Ir`, method loop +8.5k (start-up only). Known:
printing a dict/array that contains itself recurses forever and crashes the interpreter (a stack
overflow in `dictObj::print`/`arrayObj::print`, older than this change; the reader is fine: in a test
read a cycle through its elements, never `?` it; `todo.md` 61). Fixtures:
`test/serializzazione.cpl` (+ `test/serializzazione_mod.cpl`, empty `.out`; `test/serializzazione_mod2.cpl`,
compile-only, loaded by `Retrieve` without `import`), `test/serializzazione_err.cpl`. Manual: `docs/moduli
in cpl2.md` 4.2 (`builtin` is now 4.3). Spec:
`openspec/specs/value-serialization` (plus requirements in `file-module`); the change is archived as
`2026-12-20-serializzazione`.

**End of a value, end of a group, files of the old `cpl`** (change fine-valore-e-file-cpl): `Save` writes a line `*--*` (`FINE_VALORE`) after the value and
`Retrieve` requires it (`'*--*' expected at the end of the value`): files written by cpl2 before 2026-12-25 must get that line, accepted by the project
owner, also for an old `.pcd`. `SaveTerm()` writes `*----*` (`FINE_GRUPPO`), `RetrieveTerm()` reads it; on that line `Retrieve(any fallback)` returns `fallback`
(`nil`) without advancing (`fileObj::rigaUguale`: one character looked at, `fgetpos`/`fsetpos` only when it is `*`; **no value may start with `*`**). A value
preceded by U+FFFC (`EF BF BC`, before the whole saved value, never before a nested one) is in the format of the old `cpl`: `lettore::vecchio`, whose lines are read by
`rigaVecchia` (`Nil`, `True`, `L12`, `'text` with no escapes and U+FDEF for a newline, `Im.C`, `#--` = `nil`, `1.#INF`), containers, `O<n>` and instances by the
common code. **`Save` never writes U+FFFC**: it is only for reading old files (owner's decision). Not done: files written with `cpl`'s option `ansi` (not needed); never tried on a file really written by `cpl`. Fixture: `test/fine_valore.cpl`. Manual: `docs/moduli in cpl2.md` 4.2. Spec:
`openspec/specs/value-serialization`, `file-module`; the change is archived as `2026-12-25-fine-valore-e-file-cpl` with one open task, the check on a real
file.

**File headers** (change intestazione-file): `File.SaveHeader(header, major, minor)` writes `* --- <header> Vers. <major>.<minor>` (the line of the old `cpl`),
`RetrieveHeader(header, major, minor, raiseerror)` reads the current line and accepts that name with the same or an earlier version (the line is consumed anyway),
`QueryHeader(str@ header, int@ major, int@ minor)` looks at the first line of the file (`fileObj::primaRiga`) without moving the reading. A BOM is skipped, never written.
**Built-ins with reference parameters**: `P_REF_STR`/`P_REF_INT` (`rifBuiltin` in the default's place, `cppFunc::rif`); the body gets a `refObj*`, `nullptr` when not passed,
and writes with `scriviRif`, which `STORE_REF_LOCAL` uses too: one `storeSlot` call site, a second one cost +4 `Ir` per method call (measured; now `fib(22)` and the
method loop as before, +9 `Ir` per write to a `@` parameter); `controllaRif` repeats the checks of `legaPassato`. `verify` keeps such a call opaque
(`FirmaBI::conRif`). Fixture: `test/intestazione.cpl`. Manual: `docs/moduli in cpl2.md` 4.2. Spec: `openspec/specs/file-module`, `builtin-functions`,
`reference-parameters`; the change is archived as `2026-12-25-intestazione-file`.

The native module **`socket`** (change modulo-socket): TCP connections, IPv4 only. **`rete.cpp`/`rete.h` are a translation unit apart from the
interpreter** (like `archivio.cpp`): system calls on bytes, no interpreter object and no GC (meant to be usable from a thread later), no system header in `rete.h`; the
`_WIN32` branches were never compiled. `rete::presa` is always non-blocking: every operation tries, then waits in `aspetta()` (`poll`, `select` on
Windows) until the deadline of `SetTimeout`. `socketObj` (after the module `file` in `interpreter.cpp`) follows `fileObj`: `socket.Socket()` closed, the destructor closes,
`Clone` shares it, `Save` rejects it, not pure, a step of the interpreter in `native auto`. Four exclusive states (`Closed`, `Bound`, `Listening`, `Connected`; `statoSocketType`, genre
`STATO_SOCKET`), changed **only** by `Bind`, `Listen`, `Connect`, `Close`: a connection closed by the other side or broken off here
(`presa::interrompi`: a timed out write, a message over 16 MB) is still `Connected`. Wrong state or port: a runtime error; what depends on the network: `false`/`nil` with the
reason in `Error`. `Send`/`Recv` are the messages of the old `cpl` (text + a 0 byte), `Write`/`ReadLine`/`Read`/`ReadAll` plain text. `Bind` listens on 127.0.0.1 unless
an address is given, and a user module named `socket` can no longer be imported, old `.pcd`s included (both confirmed by the project owner, 2026-12-25). `conRecupero` runs a
collection and retries when the process has too many open files. `verify`: genre `#socket` beside `#file`: `modo` is the state 0..3 (`condizioneSocket`, `effettoSocket`), after `Bind`/
`Listen`/`Connect` it depends on the result; a loop that closes any socket forgets the state of the others (write `invariant s.Listening`). **A new method that needs or changes the
state goes there, in `socketIn`'s callers and, if it changes it, in the list of `registro->file`.** `elaborate` does not run a program that imports it without `--run`
(`cercaPericolosi`). **A new native module goes also in the lists of `verify_test.sh` (signatures), `nativi_test.sh` (imports of the examples), `moduliInterni[]`,
`moduliNativiBI` and `calcolaStabili`.** Callgrind: start-up only (+25k `Ir`). Not done: IPv6, UDP, encryption, `Ping`, waiting on several sockets, a timeout on name lookup. Tests: `test/socket_mod.cpl`
(one program), `make && ./socket_test.sh` (two processes, needs `python3`), `test/verifica/socket_stati.cpl`, random programs: `socket_casuali.py <first seed> <count> <dir> <interpreter> [<verify>]`
(25 of them in `verify_test.sh`). Manuals: `docs/socket in cpl2.md`, `docs/verify in cpl2.md` 5.4. Spec: `openspec/specs/socket-module` (plus requirements in
`contract-verifier`, `elaborate-tool`, `builtin-descriptions`, `pure-functions`); the change is archived as `2026-12-25-modulo-socket` with one open task, the check on
Windows.

The native module **`ipc`** (change modulo-ipc): a program offers instances of its classes (`Register(name, obj, group)`, `Serve`), another one of the same user on the same
machine calls their methods (`Object(name)` gives a `Proxy`). `ipc.cpp` (`#include`d by `interpreter.cpp`: objects, messages, execution) over two classes of `rete.cpp` (bytes only):
`nodo` (all the connections, one non-blocking `gira()`; a message is its length, a newline, the text) and `iscrizione` (one file per server in a private directory, held with `flock` so that a
dead process leaves nothing; `CPL2_IPC_DIR` moves it: **every suite that may run ipc sets its own**). One port per process on 127.0.0.1; the first message carries a random key read
from the file. **Calls run only at waiting points**: `Serve` and `proxyIpc::chiedi` (waiting for an answer), through `serviUna` -> `eseguiRichiesta`, in an `interp` of its own whose
context is `theBuiltIn` (an outside call for the invariants). A method may be called again before it has finished (owner's decision), 100 nested calls at most. Arguments and results are in the format of
`Save`, all the arguments in one value (sharing kept): `serializzatore::chi`/`argomenti`, `lettore::ipc` (**a message never loads a module**: `module geo is not loaded`). A `Proxy` has no names of its own, except the common `Print`.
Answers are numbered, a late one is dropped. `terminaIpc` runs before the final `Done`s. Too many open files: `conPosto` collects and retries. A user module named `ipc` can no longer be imported, old `.pcd`s included
(confirmed by the project owner, 2026-12-25). `verify`: genres `#server`, `#proxy` without states; `Serve` and any call on a `Proxy` are unknown code (`effetti()` outside a `Muto`), the other functions have no effects.
Callgrind: `fib(18)` 9.903.533 -> 9.919.396, method loop 55.316.073 -> 55.332.809 (start-up only); a call between two processes ~70 us. Not done: other machines, threads, a call that does not wait,
a `Proxy` as an argument. Tests: `test/ipc_mod.cpl` (a program calling itself), `make && ./ipc_test.sh [<interpreter>]` (several processes, needs `python3`), `test/verifica/ipc_effetti.cpl`,
random programs disturbed by another process: `ipc_casuali.py <first seed> <count> <dir> <interpreter> [<verify>]` (25 of them in `verify_test.sh`). The `_WIN32` branches were never compiled. Manual:
`docs/ipc in cpl2.md` (in this one and in `docs/socket in cpl2.md` every ```` ```cpl2 ```` block is a whole program with its output; those with `file=` make an example of several programs, started together), `docs/verify in cpl2.md` 5.4. Spec: `ipc-module` (plus requirements in `contract-verifier`, `elaborate-tool`, `builtin-descriptions`, `pure-functions`, `test-suite`); the change is
archived as `2026-12-25-modulo-ipc` with one open task, the check on Windows.

**`multithread` and `threads` of `ipc.Register`** (change ipc-multithread): each call of that object runs in a thread (`threads := n`: at most `n` at once for that server, the others in `serverIpc::coda`); the object must be `const` (`cessione()` is `COMUNE`). The main thread stays the only one that touches `nodo`, `theClienti` and the servers: it gives
the text of the request to a thread of the pool (`lanciaIpc` in `turni.cpp`, `lavoro::fai`; it does not take a place of `start pool`), which leaves the text of the answer in `theFatte` and calls `nodo::sveglia()`, a UDP socket connected to itself that `gira` watches. Calls start at the same waiting points as before (`smistaIpc` -> `guardaThread`);
`Serve` and the end of the program wait for those already started (`aspettaThread`), an error of the main program stops them. `Unregister` from a thread only sets `daTogliere`: the main thread does it at its next waiting point. `theAnnidate` counts the main thread only. `verify`: `pre of ipc.Register`. 13 us per call to oneself, 34 in a thread. Not done: using a `Proxy` from a thread. Tests:
end of `test/ipc_mod.cpl`, `ipc_test.sh` (several clients), random servers and clients against a model: `ipc_thread_casuali.py <first seed> <count> <dir> <interpreter>` (16 in `ipc_test.sh`, `GIRI=100` for others), `test/verifica/ipc_thread.cpl`. Manual: `docs/ipc in cpl2.md` 9. Spec: `ipc-module`, `contract-verifier`; the change is archived as `2027-01-01-ipc-multithread` with one open task, the check on Windows.

The native module **`param`** (change modulo-param): the command line, pure. `Args()` (the program's arguments), and the functions of the old `cpl`: `Count`, `Param`
(0 = interpreter, 1 = program, 2.. = arguments: the numbers of the old source, not of its manual), `Opt`, `Val` (first `-n`/`-n=v`, then the attached `-n5`), `RunningProgram`, `WorkingPath`.
`cliScansione::soloPrimo` (set only by the interpreter) stops the scan after the first path; `main` fills `theArgomenti`. If nobody imports `param`, a note on stderr lists the
ignored arguments, so that an option written after the program is not lost in silence. `rete::argomenti`/`eseguibile` hold the system parts (`GetCommandLineW` on Windows, never compiled). A user module
named `param` can no longer be imported (confirmed by the project owner, 2026-12-25). `verify`: `FirmaBI::risNil` now makes a `str` result possibly `nil` in `risultatoBI`: before, `Socket.Recv` and the other
reads of `socket` were believed never `nil` and a `str!` slot was wrongly `proved`. **A built-in with `RETURN_NIL` must be in `risNil`.** Callgrind: start-up only (+21k `Ir`). Not done: declared options with
generated help, an exit code chosen by the program. Tests: `test/param_mod.cpl`, `make && ./param_test.sh [<interpreter>]` (needs `python3`), `test/verifica/param_argomenti.cpl`. Manual: `docs/moduli in cpl2.md` 4.7. Spec:
`openspec/specs/param-module` (plus requirements in `interpreter-cli`, `jit-compilation`, `contract-verifier`, `builtin-descriptions`); the change is archived as
`2026-12-25-modulo-param` with one open task, the check on Windows.

The native module **`zip`** (change modulo-zip): zip archives, over zlib and minizip. **`archivio.cpp`/`archivio.h`** work on names and bytes only (no interpreter object, no GC, no zlib header in
`archivio.h`), with their own I/O functions given to minizip. The aim is one file out of a huge archive: `archivio::indice` reads the whole central directory in one go at the first search and
builds a hash table name -> position (keys point into the bytes read), then `unzGoToFilePos64` and minizip do the rest (6 ms from 461 MB with 100,000 files; the old `cpl` 236-294 ms); if a signature or a
length does not add up, the slow way with minizip only (`indiceDaMinizip`). Extraction writes `.cpl2zip-<pid>-<n>` beside the destination and renames it only after the CRC. `Extract` skips names that
leave the folder (`pericoloso`) unless `unsafe := true` (asked by the project owner); `ExtractFile` with `save_as` takes any name. `zipObj` (after `socket` in `interpreter.cpp`) has the states of
`fileObj` (`statoZipType`, genre `STATO_ZIP`); a wrong state, mode or level is a runtime error, what depends on the archive or the disk is `false`/`nil` with the reason in `Error`. `z["a"]` and `for each f, name in
z` (`archivioIter`; `zipIter` is the parallel `for each`) give a read-only `file.MemFile`; `zipInMemoria` asks for a collection every 64 MB read, because the GC counts objects, not bytes. New
parameter kind `P_ARRAY_STR` (`array[str]`, nil allowed; without `-c` the elements must be checked in the body: `zipNomi`). Not pure; a step of the interpreter in `native auto`; `Save` rejects it, `Clone` shares it.
A user module named `zip` can no longer be imported, old `.pcd`s included. `verify`: genre `#zip` beside `#file` (`moduloFile` tells the native types of different modules apart), conditions in
`condizioneFile`; `zip.CREATE_NEW_ZIP`... are strings with a known text (`costantiTestoBI`); `ExtractFile` without `crc32` is an ordinary call; the `for each` obligation is repeated at every turn; `z[name]` is `key`, never
proved. `elaborate` does not run a program that imports it without `--run`. Callgrind: `fib(22)` 55.537.332 -> 55.561.860 (start-up only), method loop ~+1 `Ir` per turn of ~2,200. Not done: passwords, adding a text
from memory, removing a file, Unix permissions and links. Tests: `test/zip_mod.cpl`, `make && ./zip_test.sh [<interpreter>]` (needs `python3`; archives exchanged with Python, 1,200 altered at
random; `GRUPPI=250` tries 25,000, to be run with a sanitizer build; `GRANDE=1` adds 500 MB and a file over 4 GB, ~10 GB in `TMPDIR`), `test/verifica/zip_stati.cpl`. The `_WIN32` branches were never compiled. Manuals:
`docs/zip in cpl2.md` (every ```` ```cpl2 ```` block is a whole program, followed by its output), `docs/moduli in cpl2.md` 4.8, `docs/verify in cpl2.md` 5.4. Spec:
`openspec/specs/zip-module` (plus requirements in `foreach-statement`, `contract-verifier`, `elaborate-tool`, `builtin-descriptions`, `pure-functions`); the change is archived as
`2026-12-26-modulo-zip` with one open task, the check on Windows.

The native module **`os`** and the type **`file.Pipe`** (change modulo-os): files, directories, launched programs. **`sistema.cpp`/`sistema.h`** work on names, bytes and processes only (no interpreter object, no GC). What
depends on the system is `false`/`nil` with the reason in `os.Error()` (`sistema::errore`, also for the functions shared with `file`: `FUNZIONI_FILE_E_OS`); a wrong state or argument is a runtime error. `Exec` uses `posix_spawn`
(`CreateProcess` on Windows, never compiled): a `str` goes to the shell, an `array[str]` does not. **Every file the interpreter opens must be opened with `sistema::apri`** (close-on-exec), or launched programs inherit it. The pipes of one `Exec` (and of a
chain) are a `gruppo`: while waiting on one, `motore::attendi` reads the others into memory, so nothing blocks; `Exec(wait := true)` and `Wait` do the same, and return when the program ends even if a background child keeps its output open. A `Pipe`
already partly read and passed to `input` reaches the program through an anonymous temporary file. `SIGPIPE` is held only inside `canale::scrivi`. After `os.Cd`, relative paths of the interpreter go through `sistema::daIniziale` (imports, `Retrieve`, `--jit`,
`WorkingPath`): **a new use of a relative path kept from the start must too**; a relative `CPL2_IPC_DIR` is not covered. `file.Pipe` is not a subtype of `File`; its `Open()` only asks. Parameter kinds `P_COMANDO`, `P_CANALE` (without `-c` the elements of
the list are checked in the body). A user module named `os` can no longer be imported, old `.pcd`s included. `verify`: genre `#pipe`, foreign to `#file`; `condizioneExec`/`effettoExec` (the pipes are open when the result is not nil). `elaborate` does not run
a program that imports it without `--run`. Callgrind: start-up only (+45k `Ir`). Not done: killing a program, environment variables, recursive delete. Tests: `test/os_mod.cpl` (+ `os_mod_dopo.cpl`), `make && ./os_test.sh [<interpreter>]` (needs `python3`; also with a
sanitizer build), `test/verifica/os_pipe.cpl`, random programs: `os_casuali.py <first seed> <count> <dir> <interpreter> [<verify>]` (40 of them in `verify_test.sh`). Manuals: `docs/os in cpl2.md` (every ```` ```cpl2 ```` block is a whole program, followed by
its output), `docs/moduli in cpl2.md` 4.9, `docs/verify in cpl2.md` 5.4. Spec:
`openspec/specs/os-module` (plus requirements in `file-module`, `contract-verifier`, `elaborate-tool`, `builtin-descriptions`, `pure-functions`); the change is archived as `2026-12-26-modulo-os` with two open tasks, the comparison with
the old `cpl` and the check on Windows.

The native module **`term`** (change modulo-term): the terminal in full screen: keys, mouse, lines of text with styles. **`terminale.cpp`/`terminale.h`** work on keys, cells and bytes only (no interpreter object, no GC), ANSI sequences written directly on `/dev/tty`,
never on stdout. `Draw` takes the whole screen as `array[str]` (and a parallel array of style names, one character per character) and writes only the cells that changed (`theSchermate`). Widths from the tables `strette`/`larghe` (generated from
Python's `unicodedata`, Unicode 16; the rule is `larghezza` in `term_test.py`). **The terminal must always be restored**: `ripristina` runs in the signal handlers, so it and what it calls may use only async-signal-safe functions; `gestoreFine` then gives the signal back to its previous
action. `terminaTerm` (end of `main`, each `-b` turn) and `termChiudi` (after each piece of `-i`): **any new way of ending a program needs one of them**. While it is open, `cout` and `cerr` go to `trattieni` if they are a terminal, and are
written at closing; **code that prints on a terminal without `cout`/`cerr` would spoil the screen.** Only `TextWidth` and `Fit` are pure (namespace `puro_term`). `term` is not a reserved word, only `import term` takes the native module. `verify`: no effects, `Key`, `Width`, `Height`, `MouseRow`, `MouseCol` may be nil, conditions of
`Key`, `Fit`, `Style` in `condizioniBI`; whether the terminal is open, and unknown styles, are not checked. `elaborate` does not run a program that imports it without `--run`. Callgrind: start-up only (+12k `Ir`); a `Draw` of 200x50: 0.09 ms unchanged, 0.33 ms all
changed. Not done: controls and windows, pasted text as one piece, more than 16 colours. Tests: `test/term_mod.cpl`, `test/term_nome.cpl`, `make && ./term_test.sh [<interpreter>]` (needs `python3`: a pseudo-terminal and a small emulator in `term_test.py`; `SEME=2 GIRI=60` for other random screens; the
interpreter given needs a `cpl2-comp` beside it), `test/verifica/term_mod.cpl`. The `_WIN32` branches were never compiled. Manuals: `docs/term in cpl2.md`, `docs/moduli in cpl2.md` 4.10, `docs/verify in cpl2.md` 5.4. Spec:
`openspec/specs/term-module` (plus requirements in `contract-verifier`, `elaborate-tool`, `builtin-descriptions`, `pure-functions`); the change is archived as `2026-12-27-modulo-term` with one open task, the check on Windows.

**`time`: clock, waits, `time.Timer`** (change modulo-time): `ClockTime`, `DateTime`, `Seconds`, `Sleep`; `Timer(interval, once, at)` with the event `elapsed()`. **Timers fire only at waiting points** (owner's decision): `time.Sleep`, `term.Key`, `ipc.Serve`, through `scattaTimer`; **a new wait that should let them fire calls it and
uses `prossimoTimer` for its timeout.** The class is written in cpl2, **`timer.cpl`, whose p-code `make` puts in `timer.h`** (used by the interpreter and by `verify`; commit both, regenerate at a new `PCODE_VERSIONE`), and is loaded by `import time` in a module `time` of its own, whose hidden funcs `timer...` are in **`tempo.cpp`** (included before
`ipc.cpp`) with the list of the active timers. That list keeps them alive (owner's decision) until `terminaTimer`, at the end of `main` and of each `-b` turn, before the `Done`s. An observer runs in an `interp` of its own, as an ipc request; the same timer is not re-entered. `term.Key` gives `"timer"` after a shot (owner's decision), only when some timer is active, and a
key already arrived goes first. `erroreTimer` reports the caller's line. `event e(...) native` only in a `builtin module`. `verify`: `theModuloTimer`, a module read from the p-code inside, only when a program names `time.Timer`; then `Sleep` and `Key` are unknown code, otherwise they (and all of `time`) have no effects. Callgrind: start-up only (+7.5k `Ir`; `import time` +240k). Not done: timers during the waits of
`socket`, `os` and of an ipc answer. Tests: `test/time_timer.cpl`, `test/verifica/timer.cpl`, `timer_senza.cpl`, cases in `term_test.py`, `tui_test.py`, `ipc_test.sh`, `nativi_test.sh`. Example: `docs/orologio con tui.cpl`. Manual: `docs/moduli in cpl2.md` 4.11. The `_WIN32` branches were never compiled. Spec:
`openspec/specs/timer-events`, `time-module` (plus requirements in `term-module`, `ipc-module`, `tui-library`, `builtin-descriptions`, `contract-verifier`); the change is archived as `2026-12-27-modulo-time` with one open task, the check on Windows.

**The library `tui`** (change libreria-tui): windows and controls over `term`, written in cpl2 only: `lib/tui.cpl`, one file, found by `import tui` through `lib/` (see "Module search"); `make` compiles every `lib/*.cpl` (the `.pcd`s are not in git). English
names, Italian comments. Keys go down with methods (`Key`, `Mouse`: `true` = used, else up to the container), what happens is told with events. `Draw` is `pure` and everything is redrawn at every turn; so `Block` must have neither `Init` nor initializers. Methods of the exported classes that are internal are named
`tui_...` (a program's class deriving from them must not redefine them by accident): **a new internal method or attribute of a class gets that prefix**. The library's styles are upper case letters (`T B F I S`). `disegna`/`giro` serve both `Run` and `Play` (`daMandare` not nil = `Play`). `Dialog`
is `Message` and `Confirm`. With a `lib/` in the repository the message for a missing module names that folder too (`moduli_test.sh`). **Menus** (change tui-menu): `MenuBar`, `Menu`, `MenuItem` (event `chosen`, emitted after the menu has closed); an open menu is a `MenuWindow` run over the others; `Control.Shortcut(key)` gets the keys nobody used; `Frame`, `Input`, `Choose`, `List.styles`.
`os.IsLink` (same change): **look at it before entering a folder to delete it**, `IsDir` follows a link. Example: `docs/commander con tui.cpl`, a two-panel file manager, tested on real files at the end of `tui_test.py` (**a lost step raises `Perso`: never go on pressing keys, the next one may delete something**). Manual: ch. 7. Spec: `tui-library`, `os-module`; the change is archived as `2026-12-27-tui-menu`. Not done: submenus, tables, moving windows, scroll bars, selecting text. Tests: `test/tui_controlli.cpl`, `test/tui_finestre.cpl`, `test/tui_menu.cpl`, `make && ./tui_test.sh [<interpreter>]` (needs `python3`; the terminal
emulator is the first part of `term_test.py`, **up to the line `# --- i tasti ---`: keep it**; random overlays and layouts against a Python model: `SEME=2 GIRI=40` for others), and in `verify_test.sh` the outcomes of `cpl2-verify lib/tui` against `test/verifica/lib_tui.esiti` (no `refuted`; after changing the library read
the new `not proved` one by one, then regenerate). Manual: `docs/tui in cpl2.md` (every ```` ```cpl2 ```` block is a whole program, followed by its output). Spec:
`openspec/specs/tui-library`; the change is archived as `2026-12-27-libreria-tui`.

**`tui.TextArea`** (change tui-textarea): a text of several lines to edit, in `lib/tui.cpl`; `lines` is an array of rows, `text` an accessor that joins them (so `changed()` passes nothing). **Every edit goes through `tui_cambia`** (the text between two points replaced by some lines): it records the `TextEdit` for `Undo`, merges
typed and deleted characters, and emits the events last. `modified` compares version numbers, so undoing back to the saved text makes it `false`. Undo is `ctrl-u`, because the terminal keeps `ctrl-z`. The clipboard belongs to the program. `Arrange` scrolls to the cursor (`tui_segui`), `Draw` only reads. `giro` does not
draw while other keys are already waiting (at most 50 ms), **but `disponi` always runs: programs update their controls in `Measure`**. Example: `docs/editor con tui.cpl`. Not done: wrapping long lines, line numbers, syntax colours, backward search, the system clipboard. Tests: `test/tui_testo.cpl`; in `tui_test.py` random
keys against a model that keeps one flat string (`SEME=2 GIRI=40` for others) and the editor on real files. Manual: `docs/tui in cpl2.md` 2.1. Spec: `tui-library`; the change is archived as `2026-12-29-tui-textarea`.

**`tui.Canvas`** (change tui-canvas): a work area with shapes (`Shape`, to derive: `Measure`, pure `Draw`) and lines between them (`Link`, a `Shape` too, drawn by the `Canvas`, which joins the lines meeting in a cell). Undo keeps deep copies: **`Checkpoint` puts the copy aside and keeps the live objects**, so the shape being
dragged or edited stays the one on the screen; after `Undo` the shapes are other objects. So a `Shape` must not refer to the window or the `Canvas`. A click on a selected shape emits `opened` at the `release`, if it was not dragged. Layers: `container` shapes, lines, the others (`tui_strato`; the model in `tui_test.py` repeats it). `HOLE` is
transparent. Every position goes through `tui_pos` before a sum (else `verify` refutes it). Example: `docs/casi uso con tui.cpl`, a use case editor, whose files are a list of dicts. Tests: `test/tui_tela.cpl`; in `tui_test.py` random mouse and keys against a model, every line followed cell by cell, the editor on real files.
Not done: lines around the shapes, copying shapes, scrolling while dragging past the border. Manual: `docs/tui in cpl2.md` 2.2. Spec: `tui-library`; the change is archived as `2026-12-29-tui-canvas`. Another example, in several modules: `docs/progetti/` (work breakdown structure and Gantt chart, `LEGGIMI.md`), whose architecture `progetti.arch` is checked by
`docs/architettura/verifica` (a `.arch` file may `import` others: `lettore.cpl`, `Nodo::nome` is the full name; manual: `docs/Guida architetture.md` 3.5); tests: its `prova.cpl`, and the end of `tui_test.py`.

**The library `sqlite`** (change libreria-sqlite): `lib/sqlite.cpl` with its C++ in `lib/sqlite.cpp` (`native link "sqlite3"`), no language change. `DB(file, readonly, timeout, foreign_keys)` only describes, `Connect()` gives a `Connection` (`Query[T]`, `Exec`, `Uses`, `Close`); `ResultSet[T]` reads one row at a time
(`Next`, `Eof`, `Close`: an `Iterable[T]`; `Columns`), each row a new `T()` filled by column name with `StoreAttr`, or a dict when `T` is one. A column without attribute is an error of `Query` (`AttrType` on a sample). `converti` turns ints into `bool` and texts into dates only when the value does not fit the attribute's type.
**`Next` steps the statement right after reading the row (`avanti`)**: otherwise reading a single row leaves it open and locks writers; an error of that step is kept in `guasto` for the next call. The C++ holds connections and statements in tables by number: closing a connection finalizes its statements, and a missing number is `the connection is closed`.
`make` builds `lib/sqlite.so` only if `sqlite3.h` is found, else prints a note and succeeds; `.so` and generated files are not in git. It replaced `docs/web/sqlite.*`; the examples in `docs/web`, `docs/documenti`, `docs/concetti` use it. A million rows of 3 columns: ~3 s, 22 MB. Not done:
prepared statements to reuse, blobs, Windows (never tried). Tests: `make && ./sqlite_test.sh [<interpreter>]` (skipped without the library; random rows against Python: `sqlite_casuali.py`, `SEME=2` for others), and in `verify_test.sh` the outcomes of `cpl2-verify lib/sqlite` against
`test/verifica/lib_sqlite.esiti` (no `refuted`; read the new `not proved` before regenerating). Manual: `docs/sqlite in cpl2.md` (every ```` ```cpl2 ```` block is a whole program, saved as `persone.cpl`, followed by its output). Spec: `sqlite-library`; the change is archived as `2026-12-29-libreria-sqlite` with one open task, the check on Windows.

**`Write` and its newline** (change write-a-capo): `Write(text := "", newline := true)` of `File`, `MemFile`, `Socket` and `Pipe` ends the line, as in the old `cpl`; `Write(text, false)` does
not. `File` and `Socket` used not to: p-code `0.0.4`, although the format is the same, because an old `.pcd` must keep its behaviour. `loadPcd` builds `pcodeLoadXWrite003` for `LOADX Write` in a
`.pcd` up to `0.0.3`: on a `File`/`MemFile`/`Socket` it binds the old method, kept in the tables `File@0.0.3`/`Socket@0.0.3` (`METODO_003`); new p-code pays nothing. `verify`: `Ins::write003` and the
signatures `Write@0.0.3`, not listed by `VERIFY_FIRME`. **Whoever changes the behaviour of a built-in method of a published type can do the same.** The newline is always `\n`. The old `File.Write` had a third parameter, `EndOfFile` (truncate), not
done: there is no `Seek`. Tests: end of `test/file_mod.cpl`, `test/pcd_vecchi/write_0_0_3.pcd`. Spec: `openspec/specs/file-module`, `socket-module`, `pcode-format`; the change is archived as `2026-12-26-write-a-capo`.

The native module **`math`** (change modulo-math): pure math functions. It is declared between
`NATIVE_MODULE_PURO(math)` (like `NATIVE_MODULE`, but `bi_puro=true`: its `cppFunc`s pass the `P`
check of a pure context; `time`/`file` stay impure) and `END_NATIVE_MODULE`, after the `file` module.
Constants `Pi`, `E`, `Inf` (floats, registered by hand-written factories like `File`); `Exp`, `Ln`,
`Log(x, base:=10.0)` (`log10` for the default base), `Log2`, `Pow(base, exponent)`, `Sqr`, `Sqrt`,
`Cbrt`, `Hypot`, `Sin`, `Cos`, `Tan`, `Arcsin`, `Arccos`, `Arctan`, `Arctan2(y, x)`, `Sinh`, `Cosh`,
`Tanh`, `Radians`, `Degrees`, `Abs`, `Sign`, `Min`, `Max`, `Clamp(x, low, high)`, `Gcd`, `Lcm`,
`Floor`, `Ceil`, `Round` (half away from zero), `Trunc`, `IsNan`, `IsInf`, `IsFinite`. New macro
kinds: `P_NOTFLOAT`/`P_NOTFLOAT_DEF` (`float!`, a `double` in the body: an int argument is already
promoted by `adattaTipo`), `P_NOTNUM` (`(int|float)!`, an `obj*`; `tipoNumero()` builds the `orType`
per signature), results `BI_RIT_float` and `BI_RIT_num` (`int|float`), `defaultBuiltin(double)`.
`Abs`, `Sqr`, `Min`, `Max`, `Clamp` with all-int arguments and `Pow` with int base and int exponent
>= 0 give an `int` (`erroreTrabocco`: `integer overflow`); `Sign`, `Floor`, `Ceil`, `Round`,
`Trunc`, `Gcd`, `Lcm` an `int`; the rest a `float`. Errors: a `nan` result from non-`nan` arguments is
`<Name>: argument out of domain: <x>` (`arguments ... : <x>, <y>`, `mathReale`); an infinite result
follows IEEE (`Ln(0.0)` is `-inf`); `Floor`/`Ceil`/`Round`/`Trunc`/`Sign` of `nan`, inf or out of
`int64` are `<Name>: the value does not fit an int: <x>` (`mathVersoInt`); `Clamp: low is greater
than high`. `<cmath>`, `<numeric>`, `<limits>` are included; `Pi` is a literal (`M_PI` is not
standard). **Names of the old `cpl`** (change math-vecchio-cpl, archived as `2026-12-25-math-vecchio-cpl`): `Power`, `Root` (always a float; `Root(-8, 3)` is a domain error, as there), `ArcSin`, `ArcCos`, `ArcTan`, `PI`,
beside the cpl2 ones; `Log(x)` stays base 10 (the old one was natural: changing it would change old `.pcd`s). **A new function or constant goes in `cpl2_math.h`, `biTab`/`P_LOADX` of
`traduci.c`, `testiFirme`/`costantiBI`/`condizioniBI` of `verify.cpp`, `nativi/math.cpl`.** **`Round(x, digits)`** (change divisione-float) is a float rounded on the
decimal digits `x` prints with (`RoundDec`: `Round(2.675, 2)` is `2.68`; checked against Python's `decimal`), `Round(x)` still an int: the result is `int|float`, so `chiamataBuiltin` in `verify.cpp`
and `chiamaBuiltin` in `traduci.c` choose by the argument. `Rand(range)` and `Randomize(seed)` (splitmix64, namespace `impuro_casuali`) are the only functions of `math` that are not pure; for `verify`
they touch nothing of the program and `0 <= Rand(n) < n`; in `native auto` they are a step of the interpreter. The change is archived as `2026-12-25-divisione-float`. No p-code change. Callgrind: start-up only (+37.5k `Ir` on a one-line program, `fib(22)`
and a method loop the same amount whatever the number of turns). `verify`: calls are opaque (`LOADX`
on the module + `CALL`). Results depend on the system's libm in the last digit (`Cbrt(27.0)` is
`3.0000000000000004` on this machine): fixtures compare those with a tolerance. Fixtures:
`test/math_mod.cpl`, `test/math_mod_err.cpl`. Manual: `docs/moduli in cpl2.md` 4.1. Spec:
`openspec/specs/math-module` (plus a requirement in `pure-functions`); the change is archived as
`2026-12-20-modulo-math`.

`thismodule` (a reserved word: it can't be declared or assigned bare) is a `ref`, like `result`,
that pushes the context of the module **the code is written in**: `thismodule.x`,
`thismodule.x := 5`, `thismodule.f(1)`, `var any m := thismodule`, `? thismodule` (`<module
name>`). It compiles to `THISMODULE` (pcode 123, no operand, not in `pcodejump[]`) followed by
the usual `LOADX`/`STOREX`/`CALL`, so promotion, `--typecheck`, errors, builtins and the inline
cache are those of `q1.x`. It reaches a module name hidden by a parameter, a local or an instance
field. It is lexical by construction: the pcode pushes `interpreter.prg->modulo`, and `prg` is
always the program of the running source (`guardiaChiamata` sets it on every call, also for a
method inherited from another module). `pcodeProgram::modulo` is set by `sys::loadModule` and
`runPCode`; **any new place that runs a `pcodeProgram` as a module must set it**, otherwise
`THISMODULE` throws `thismodule: the program does not belong to a module`. A name a method uses
only as `thismodule.nome` is not blocked in the class (no `CLASSUSE`: it never goes through
`emitAccessoNome`). Fixtures: `test/tm_mod.cpl`, `test/tm_uso.cpl`.

`builtin` (a reserved word, `TOK_BUILTIN`) is a `ref` that pushes `theBuiltIn` (`BUILTIN_MOD`, pcode
139, no operand, not in `pcodejump[]`): `builtin.At("a","casa")` reaches a built-in even when a
module, frame or instance name hides it, `? builtin` prints `<module builtin>`
(`builtInContainer::print`). Built-in names **cannot be assigned** (change nomi-dict):
`builtInContainer::store` throws `builtin: names of a native module cannot be assigned` for a
declared name — so also a bare `At := 5` that no inner context declares, which used to replace the
built-in for the whole process — and keeps `<name> name not found` for any other name.

`v.Dict` (change nomi-dict) is a read-only accessor on **every** value: a new `array[str]` (marked,
type `theTipoNomi`, created at the first use, released in `releaseSysObjs`) with the names the
value defines, order unspecified. `Dict` is a reserved word (`TOK_DICTNOMI`, case-sensitive:
`dict` is the type), so it can't be declared or assigned and no object can have a member `Dict`;
the grammar has a `... DOT DICTNOMI` twin of every read form `... DOT ID` of `ref`, emitting `NOMI`
(138, no operand, not in `pcodejump[]`) instead of `LOADX`, so `LOADX`, its cache
and `caricaNativo` are untouched. `pcodeNomi` calls the virtual `obj::nomiDefiniti(vector<int>&)`
and drops `Dict`, repeats and names with a dot (`campi.init`, `catch.e`, `old.x`):
`contextObj` gives the names of its declared slots (modules, native modules, `builtin`, classes:
own and inherited members), `instanceObj` every name of its class layout (materialized or not),
`enumType` its values; the default (`obj`) gives the built-in methods of the type named by the
virtual `nomeTipoMetodi()` (`"str"`, `"array"`, `"dict"`, `"tuple"`, `"date"`, `"datetime"`,
`"clocktime"`, `"error"`; `nullptr` = none, so `int`, `nil`, procs, types give `[]`), read from
`metodiNativi()[t].fabbriche` without preparing the table: accessors appear as `get_Len`, class
accessors as `get_x`/`set_x`. **A type that gets built-in methods must override
`nomeTipoMetodi()`.** Fixtures: `test/nomi_dict.cpl` (+ `test/nomi_dict_mod.cpl`, empty `.out`),
`test/nomi_dict_err.cpl`.

`this` is a `ref` too, decided **at compile time** by `emitThis()` in `parser.c`: in a method
(`scopeInMetodo`) it emits `THIS` (pcode 124, no operand, not in `pcodejump[]`), which pushes
`interpreter.context->istanzaThis()` — the instance of the method frame (`methVars`/
`methFuncVars` override the virtual, every other context returns `nullptr` and `THIS` throws
`this: not inside a method`; **any future frame that runs a method must override it**).
Outside classes (module level, module func/proc) it emits `THISMODULE`, so it is exactly
`thismodule`. In an attribute initializer (`var any me := this`) it is the instance, as in a method
(`varInitApri` opens a function scope, see "Attribute initializers"), and in the condition of a class
`with` too; the compile error `this outside a method in a class body` (`emitThis`) is left for a
class body outside those, where no statement can reach it today. Inside the `with` predicate of a type
(`type int with this>0 positive`, `var int with this<0 jj`) it compiles to `LOAD this`, the value
being checked by the predicate (see below): `with_apri` raises `parserState::inWithTipo`,
`with_type` lowers it; the `with` of `for each`, comprehensions and class states don't touch it.
`this.x` is `LOADX`/`STOREX` on the instance (dynamic, sees derived members and overrides) and,
like `thismodule.x`, never goes into `CLASSUSE`. `this` is reserved: `var int this`, `this :=
x` are syntax errors. Fixture: `test/this_kw.cpl`.

`enum` runs (it used to compile to a `COMMENT`). `enum alfa a1,a2,a3` emits `ENUM alfa a1 a2 a3`
(pcode 125, names interned at load time, not in `pcodejump[]`), which creates an `enumType` with one
`enumVal` per value and declares `alfa` in the current context with no declared type — the module,
or the class being built, so a class enum is a member (`C.colore.rosso`, `c.colore`, bare in methods,
inherited). The compiler declares the name in the scope (`emitEnum` in `parser.c`: module position,
class member). `alfa.a1` is a plain `LOADX` on the `enumType` (no inline cache:
`contestoPosizionale()` stays `nullptr`); an unknown value is `name 'a4' not found in enum alfa`,
`alfa.a1 := x` is `enum alfa: values cannot be assigned`, a repeated value fails at `ENUM`. A value
prints `alfa.a1`, the type prints `alfa`. `=`/`<>` compare by identity and never throw; `< <= >
>=` throw `enum: only = and <> are allowed`. As a type `enumType` implements the `tipo`
interface (`--typecheck`: only values of that enum, plus `nil` unless `alfa!`; same for `is`). `for each`
visits the values in declaration order through `enumIter` (no key: `<k>: enums have no key`). `case` also takes a qualified reference with at least one dot (`case_const ::= dottedid
DOT ID`: `case alfa.a1`, `case C.colore.rosso`); `case x` is still a syntax error.

`type` runs (it used to compile to a `COMMENT`). `type <type-expr> <name>` at module level
emits the type's p-code and then `TYPEDECL <name>` (126, name interned, not in `pcodejump[]`),
which pops the type and declares `<name>` in the current context with no declared type: the
name's value is the type object, so `btype ::= dottedid` loads it and every existing type rule
applies unchanged. It is a transparent alias, not a new type: `type array[int] int_a` makes
`int_a` indistinguishable from `array[int]` (prints `array[int]`; `--typecheck` and `is` use
the underlying type; two aliases of the same type are equivalent). `emitTipoAlias` in
`parser.c` adds the name to the scope, so later uses are `LOAD_LOCAL`/`LOAD_MODULE` while uses
before the declaration are plain `LOAD`. Top-level only: `type` is in `cmd`, not in
`classcmd`/`stm`, so in a class or function body it is a syntax error. After `import q`,
`q.int_a` is `LOAD q` + `LOADX int_a`; a method using the bare name blocks it like any module
name (`CLASSUSE`). Runtime errors as for `var`/`enum`: a name already present is `name already
in context`, use before the declaration is `name not found`; the name is a constant (change
nomi-dichiarati-costanti). Not
covered: nominal/distinct types, parameterized aliases, aliases in class/function bodies. Types
with `with` run (see the next paragraph), without closures in the predicate and without a
recursion guard. Fixtures: `test/type_alias.cpl`, `test/type_alias_mod.cpl` +
`test/type_alias_uso.cpl`, `test/type_alias_err.cpl`.

Types with `with` run. `type <base> with <predicate> <name>` and `type <base> not with
<predicate> <name>` are still aliases declaring `<name>` with no declared type; the value is a
`withType` holding the base type, the predicate's p-code interval and the declaring `pcodeProgram`.
The grammar emits `WITH_TYPE` **before** the predicate and `ENDWITH` after it (pcodes 127/128,
`MAX_PCODE` 128, no operands, neither in `pcodejump[]`); for the `!` form (`int not with`, `int! with`)
`NOT_TYPE` comes before `WITH_TYPE`, so the not type wraps the `with` and the value's `print()` is
`int! with(...)`.
`pcodeWithType::exec` consumes the base, sets `start=pc+1`, finds the matching `ENDWITH` with a
**depth-aware** scan (a predicate may itself contain a `WITH_TYPE` … `ENDWITH`, e.g. `is(e, int
with …)`), builds the `withType` and sets `pc=end`, so the predicate is never executed at the
declaration. `pcodeEndWith::exec` only sets `interpreter.stop`. `withType::trace()` follows only
the base; `print()` prints the base followed by ` with(...)` (the predicate source is not in the
`.pcd`). The `pcodeProgram*` and the module context are raw, non-GC pointers: modules live for the
process and the main program lives during every check; `print()` never dereferences them.

The predicate runs in a nested `interp::run()` from `withType::valuta`, with an RAII guard that
saves and restores `pc`/`prg`/`context`/`stop` (also on exceptions) and a `lockgc_ptr` around the
new `withContext` so the GC sees it. `withContext` has the declaring module as `superlevel`, so
the predicate sees `this` plus the module's names but **no** enclosing frame. `this` is bound to
the checked value by position, read-only: its `add`/`store` overrides throw `with: this cannot be assigned` (source-level `this :=` is already a syntax error); module names stay assignable.
The result is taken and popped from the stack and must be `theTrue`/`theFalse`, otherwise
`with: the predicate is not a bool`. There is no recursion guard, by design.

Checking is `tipoCompatibile(const obj* tipo, const obj* valore, interp* i=nullptr)`: `nullptr`
means **probe** and a `withType` is then just its base (no predicate); non-null means the real
check — base first with the same `i`, and the predicate only if the base accepts, so a base
rejection never runs it. `checkTipoLento` passes the file-scope `interp* interpCorrente`, which
`interp::run()` sets to `this` and restores on exit (nested runs included); outside a run it is
`nullptr` and a probe is the result. `adattaTipo`/`tipoAdattabile` keep the `nullptr` default, so
the `int` -> `float` promotion looks only at the base and **never** runs the predicate, while the
predicate sees the value already promoted (`var float with this>0 f := 1` prints `1.0` and the
predicate sees `1.0`). Like the other types, the predicate is executed only under
`--typecheck`/`-c`. `is` puts the running interpreter in `verifica.intp`, so `withType` checks the
base with the `is` rules and then always runs the predicate, even without `--typecheck`, so `? (5 is positivo)`
is `true` and `? (-1 is positivo)` is `false`. `nil` follows the base first: a plain `with` whose
base accepts `nil` runs the predicate with `this=nil` (`var int with this=nil t := nil` works);
a `T!` base rejects `nil` before any predicate. Fixtures: `test/with_types.cpl`,
`test/with_types_stato.cpl`, `test/with_types_err.cpl`.

Parameter types are looked up in the declaring context: `procParm` is built with the declaring
context as `superlevel` (it used to be the builtins, so `proc p(Px x)` with a class failed with
`Px name not found`). An error in the parameter list no longer leaves `procObj::procObj`: it is
stored in `theErroreParametri` and rethrown by `lanciaErroreParametri()` right after the `new` in
`pcodeProc`/`pcodeFunc`, because an exception out of a `GCObject` constructor frees memory the GC
still points to (that was a segfault at exit).

Built-ins are registered in `theBuiltIn` and declared with their whole signature in one macro:
`BUILTIN_FUNC(int, At, (P_NOTSTR(find), P_NOTSTR(source), P_NOTINT_DEF(occurrence, 1)))` ...
`END_BUILTIN(At)`, or `BUILTIN_PROC(name, (params))` ... `END_BUILTIN(name)` for one with no
result (the body returns nothing and the call leaves `nil`, like a pcode proc: `Append`, `Insert` and
`Clear` of array/dict, `Open`, `Close`, `Write`, `WriteLine` of `File`).
`BUILTIN_FUNC(int, x, ())` takes no parameter. Each `P_*` is a cpl2 type (`INT`/`STR`/`BOOL`, or
the `NOT` forms that reject `nil`) plus a name and, with `_DEF`, a default; at most 8. The list
is walked twice by the `BI_MAP` macros: once for the signature table in `cppFunc` (names, type
objects, defaults, created once at registration with the GC paused) and once for the body's
variables, already checked: the C++ value for a `NOT` parameter, a `std::optional` (empty for
`nil`) otherwise. Parameters follow the pcode func rule: a parameter not passed is its default,
or `nil`; an explicit `nil` stays `nil`; a mandatory parameter is a `NOT` one, so `At("a")` fails
with `At: source: value nil is not compatible with type str!` (there is no "missing
parameter" error any more). `builtinArgs` binds through `abbinaArgomenti` (the same helper
`procParm::initParmsPerNome` uses, so positional/named rules and those error messages are
shared), then runs `adattaTipo` + `tipoCompatibile` on every parameter **always**, also without
`--typecheck` (the C++ body needs the right type); the message is `checkTipoLento`'s with the
built-in's name in front. `ritorna()` replaces the callee and its arguments with the single
result; a func body returns an `obj*` (`RETURN_INT`, `RETURN_BOOL`, `RETURN_NIL`, or a `new`
object). `print()` shows the signature like a pcode func, qualified with the module:
`<func int builtin.At(str! find, str! source, int! occurrence:=1) -- built-in>`,
`<func date time.Date(bool! utc:=false) -- built-in>` (defaults as cpl2 literals; a proc
prints `<proc <module>.name(...) -- built-in>`). `builtin.` exists only in the printout: in
source a built-in is a bare name, and error messages use the bare name (`At: ...`). Named calls reach a built-in
because `obj::callPerNome` is now virtual (the default
throws `named parameters are allowed only calling proc, func or methods`) and
`pcodeCallNamed::exec` simply dispatches it; `procObj` overrides it. The built-ins are
`typecheck(bool on)` (reads the check flag, or sets it to `on` and returns the previous value;
`nil` is the same as no argument; the only built-in of `theBuiltIn` that is **not pure**, change
funzioni-pure: the functions of the native modules `time`/`file` and the methods of `File` are not
pure either, every other built-in and built-in method is),
`At(find,source,occurrence:=1)` and `RAt(...)` (0-based **character** index — UTF-8, not bytes — of the occurrence, overlapping
occurrences counted, `-1` when absent). `Asc(text)` gives the code of the first character as `int` and
`Chr(code)` the one-character string of a code (change asc-chr): the **Unicode code point**, UTF-8
encoded (`utf8Carattere`/`utf8Codifica`), so 0-127 are the ASCII codes and `Chr(10)` is the only way
to put a newline (or `Chr(13)`, `Chr(9)`) in a string, literals having no escapes; errors `Asc:
empty string`, `Asc: invalid UTF-8 string`, `Chr: invalid code: <n>` (negative, above 1114111, or a
surrogate 55296-57343). Fixture: `test/asc_chr.cpl`. `Str(any value)` (change builtin-str) is the text of a value,
its `print()`: what `?` prints and the key a dict would use, `"nil"` for nil, no errors; `+` still never converts. In `native
auto` it is `cpl2::rt::print` (parameter kind `*` of `biTab`: any translatable value, containers too). A class's own text
(a special method) is not done. Fixtures: `test/str_builtin.cpl`, `test/str_builtin_mod.cpl`. Spec:
`openspec/specs/builtin-functions` (plus a requirement in `native-translation`); the change is archived as
`2026-12-24-builtin-str`. Every built-in parameter name is an English word (it is
part of the interface through named calls: `At("a", "casa", occurrence:=2)`), like every
diagnostic and runtime error message. `hello` no longer exists. Fixtures:
`test/typecheck_builtin.cpl`, `test/typecheck_builtin_err.cpl`, `test/at.cpl`,
`test/at_err.cpl`.

**Numbers from text, `Max`/`Min`, float `mod`** (change numeri-dal-testo): `IntVal(text, fallback)`, `FloatVal(text, fallback)`, `Val(text, fallback)`
(`cpl2::testo::formaNumero`/`aInt`/`aFloat`, no locale) give `fallback` (default `nil`) unless the whole text, blanks around it apart, is a number that fits;
the old `cpl` gave 0 and read a prefix (owner's decision). `Max(any values ...)`/`Min(...)` compare with `<`, skip `nil`, keep the first of equals; `math.Max`/`math.Min`
stay. **Variadic built-ins**: `P_ANY_VA(name)` (last parameter only; an `arrayObj*` in the body, `cppFunc::posVA`), printed `any values ...`, read by `leggiFirme` in
`verify.cpp` (`ParBI::va`). `mod` with a float operand is `cpl2::mate::Mod` (`fmod`, sign of the left operand, `nan` for a zero divisor), shared with the translated C++;
`div` with a float is still an error. Same pcode, no version bump: an old `.pcd` that stopped there now gives a value. `verify`: `numeroDalTesto`, `estremo`
(exact between ints). In `native auto` the five built-ins are steps of the interpreter. Fixtures: `test/numeri_dal_testo.cpl`, `test/verifica/numeri_dal_testo.cpl`. Spec:
`openspec/specs/builtin-functions` (plus requirements in `interpreter-pcodes`, `contract-verifier`, `native-translation`); the change is archived as
`2026-12-25-numeri-dal-testo`.

**Built-in methods** are built-ins registered for a **type** and called on a value:
`s.Left(3)`. They are written with the same macros between `NATIVE_METHODS(str)` and
`END_NATIVE_METHODS`, a namespace that redeclares `bi_modulo` (the type name), `bi_metodi=true`
(so `END_BUILTIN` registers into `metodiNativi()`, type -> factories) and `bi_self`: in the body
`self` is the receiver with its C++ type, read by `BI_SELF_<type>` (`const string&` for `str`;
a new type needs its own `BI_SELF_*`). The body calls `(bi_self)(...)` in parentheses to stop
ADL from finding the file-scope placeholder too. A type's factories run at the first lookup of
one of its methods (`cercaMetodo`, GC paused), the `cppFunc`s stay locked until
`releaseSysObjs` (`rilasciaMetodiNativi`). `strObj::load(name)` returns a new `metodoLegato`
(receiver + `cppFunc`, both traced) whose `call`/`callPerNome` go to `cppFunc::chiamaSu`, so
positional/named arguments, defaults, the always-on type check and the messages are those of
the built-ins (bare method name: `Left: count is negative`); it prints as the method,
`<func str str.Left(int! count) -- built-in>`, and is a value (`var any f := s.Left`). One
allocation per method call: a `CALLX` pcode could avoid it if it ever shows in a profile.
Errors: `str: method 'Pippo' not found`, `s.Left := 1` is `str: methods cannot be assigned`; a
type with no methods (int, ...) keeps `load not implemented`. Every `<tipo>Obj::load`/`store` of a
type with methods goes through `caricaNativo`/`assegnaNativo`.

**`Print`** (change metodo-print): `v.Print()` on every non-nil value is the text of `Str(v)`, and `func str Print() pure` in a class is a special method
that decides the text of its instances. **Two ways to print a value in C++**: `testoDi(o)` for a text the program chose (`?`, `??`, `Str`, `Print`, dict
keys, messages of `raise` and contracts), which turns on `theTestoProgramma` so that `instanceObj::print` runs the class's `Print`
(`testoDaPrint`, also inside containers); plain `o->print()` for the interpreter's own messages, which never runs code. **New code must choose, and
whoever calls `testoDi` keeps the value reachable** (stack or `lockgc_ptr`): a `Print` may allocate and modify what is being printed (so
containers print by index or on copied keys). `inStampa`: an instance reached again while printing is `<instance of ...>`. The common method is
`value.Print` (`NATIVE_METHODS(value)`), found only by `pcodeLoadXPrint`, which `makePCode` builds for `LOADX Print`: other accesses pay nothing;
a declared name wins (`printComune`), a bare `Print()` and `v.Dict` don't see it. `classObj::posPrint`, checked by `checkMetodiSpeciali` (`Print must be a
func with no parameters`, `cannot be generic`, `Print must be pure`): an old `.pcd` whose class has another member `Print` fails or prints
differently (accepted by the project owner). `verify`: `stampaEffetti` = `effetti()` for a printed value or key that may be an instance, only when some module
read declares `Print` (`nomePrint`); a `Print` whose result is not a str has no obligation. `traduci.c`: entry `m` with `n==-2`, same C++ as `Str`;
`misto.c` leaves the common `Print` to a step. Callgrind: `fib(22)` 55.421.283 -> 55.422.875, method loop 139.496.043 -> 139.499.127 (start-up only), `d[k]` ~+18 `Ir`.
Not done: a format parameter, `Print` for enums, a container that contains itself (`todo.md` 61). Fixtures: `test/metodo_print.cpl` (+
`metodo_print_mod.cpl`), `test/metodo_print_err.cpl`, `test/verifica/metodo_print.cpl`, end of `test/native_contenitori.cpl`. Manuals: `docs/classi in cpl2.md` 1.5,
`docs/tipi in cpl2.md` 2.3. Spec: `openspec/specs/value-text`, `class-special-methods`
(plus requirements in `interpreter-contexts`, `native-translation`, `contract-verifier`); the change is archived as `2026-12-24-metodo-print`.

**Built-in accessors** (change len-accessore), the rule of class accessors applied to built-ins:
a built-in method named `get_<X>` with no parameters makes `v.X` run it at once
(`eseguiAccessore`, `noinline`, on the stack of `interpCorrente` like `instanceObj::slice`,
no `metodoLegato` allocated). `cercaMetodo` fills `tabellaMetodi::accessori` (X -> `cppFunc`)
when it builds the table; `caricaNativo` tries the method `X` first, then the accessor, then the
error, so other methods cost the same. `v.X := ...` on an accessor is `<tipo>: X is read-only`. `get_X` stays a method (`s.get_Len()`, printed `<func int str.get_Len() -- built-in>`;
the protocol's messages name it `get_Len`, the body's own messages still say `Len:`). The only
accessor so far is `Len` of `str`/`array`/`dict`/`tuple`: `s.Len`, not `s.Len()` (that calls an
int: `call (with interpreter) not implemented`). Measured: a loop on `a.Len` ~20% fewer `Ir` than
it took with `a.Len()`. Other properties (`Year`, `Hour`, `Message`, ...) are still methods.

The methods of `str` are `Left(count)`, `Right(count)`, `Substr(start, int count)` (count
absent or `nil`: to the end), `Len` (accessor), `Upper()`, `Lower()`, `Trim()`, `At(find,
occurrence:=1)`, `RAt(...)`. They count **UTF-8 characters**, 0-based, with a hand-written
decoder (`utf8Carattere`/`utf8Conta`/`utf8Offset`, no locale, no `wchar_t`): an invalid string
(receiver or `find`, also for the free `At`/`RAt`) is `<name>: invalid UTF-8 string`. A count
past the end stops at the end, a start past the end gives `""`, a negative count/start is
`<name>: <param> is negative`. `Upper`/`Lower` convert ASCII and Latin-1 letters (U+00E0–U+00FE <->
U+00C0–U+00DE except ÷/×); `ß`, `ÿ` and everything else stay. `Trim` strips space, tab, CR, LF
(cpl2 literals have **no escapes**: a tab in a literal is a real tab character). A string literal
or a parenthesized expression can be the receiver (`ref ::= STR_CONST DOT ID`, `ref ::= LPAR
expr RPAR DOT ID`): `"pippo".Left(3).Upper()`, `(a+b).Right(3)`; the literal alone is not a
`ref`, so `"a"[0]` and `"a".x := 1` are still syntax errors. Fixtures: `test/str_methods.cpl`,
`test/str_methods_err.cpl`.

The methods of `array` (`NATIVE_METHODS(array)`, receiver `arrayObj*` via `BI_SELF_array`) are
`Len` (accessor), `Append(any value)` and `Insert(int! index, any value)` (procs: result `nil`; index
`0..Len`) and `Remove(int! index)` (func `any`: returns the removed element; index
`0..Len-1`), plus `Clone()` (deep copy, see "`Clone`" in "Wiring"); an index out of range is `<name>: index out of range`. A parameter `any` not
passed is `nil`, so `a.Append()` appends `nil`. On a marked array `Append`/`Insert` adapt and, under
`--typecheck`, check the element like `a[i] := x` (see "Type model"); an open array takes anything.
Arrays are visited live by `for each`, so an `Append` in the body lengthens the
loop. `[1,2,3].Len` works (`ref ::= array_const DOT ID`). `a[i]` and `a[i] := x` on arrays
and **tuples** check the index (`indiceValido()`): valid from 0 to size-1, otherwise
`array: index <i> out of range` (`tuple: ...`), a normal runtime error; writing past the end
does not grow the array (use `Append`). Fixtures: `test/index_bounds.cpl`,
`test/index_bounds_err.cpl`. For these signatures the built-in macros
gained the parameter kind `P_ANY(name)` (cpl2 type `any`, C++ `obj*`, accepts `nil`) and the
result type `any` (`BUILTIN_FUNC(any, ...)`, `BI_RIT_any`). Fixtures: `test/array_methods.cpl`,
`test/array_methods_err.cpl`.

The methods of `dict` (`NATIVE_METHODS(dict)`, receiver `dictObj*`) are `Len` (accessor), `Has(key)`,
`Get(key, fallback)` (the value, or `fallback`/`nil` when the key is absent, no error),
`Remove(key)` (returns the value; absent key: `Remove: <k>: key not found in dict`), `Keys()`
(`array[str]`, marked, **sorted** with `std::string`'s `<`: byte by byte, no locale, so `"10"` comes
before `"9"`), `Values()` (`array[any]`, marked, in `Keys()` order), `Clear()` and `Clone()`. The key goes through
`print()` as in `d[k]`. The parameter is `fallback`, not `default`: the macros turn each
parameter name into a C++ variable and `default` is reserved. `for each` on a dict keeps the
hash-map order and skips keys removed during the loop. The methods of `tuple` are `Len` (accessor),
`ToArray()` (`array[any]`, a copy) and `Clone()`; nothing changes a tuple's length. `{"a":1}.Len` and
`|1,2|.Len` work (`ref ::= dict_const DOT ID`, `ref ::= tuple_const DOT ID`). For these the
macros gained `P_NOTANY(name)` (any value but `nil`) and the result types `array_any`/
`array_str` (`BUILTIN_FUNC(array_str, Keys, ())`: there is no bare `array` type in cpl2).
Fixtures: `test/dict_methods.cpl`, `test/tuple_methods.cpl`, `test/dict_methods_err.cpl`.

The methods of `date` (`NATIVE_METHODS(date)`, receiver `const dateObj*`; a date never changes,
calculations return a new one) are `Year()`, `Month()`, `Day()`, `DayOfWeek()` (**ISO**: 1 =
Monday … 7 = Sunday), `DayOfYear()`, `IsLeapYear()`, `DaysInMonth()`, `AddDays(days)`,
`AddMonths(months)`, `AddYears(years)` (a day that doesn't exist in the target month becomes its
last day: `#2026-01-31#.AddMonths(1)` is `2026-02-28`), `DaysTo(other)` (negative if `other`
comes first), `StartOfMonth()`, `EndOfMonth()`. Day arithmetic goes through days since
1970-01-01 with Howard Hinnant's civil algorithm (`giorniDaCivile`/`civileDaGiorni`, integers
only: no time zone, no C++20 `<chrono>`, year 0 included, proleptic Gregorian); months and years
work on the absolute month in `long long`. Every produced date must stay in 0000–9999
(`nuovaData`), otherwise `<name>: date out of range 0000-9999`. The free built-in
`MakeDate(year, month, day)` builds a date (`MakeDate: invalid date: 2026-2-30`, the three
ints as given). `#2026-10-11#.Year()` works (`ref ::= DATE_CONST DOT ID`, through
`emitDateConst`, so an invalid literal is still a compile error). Parameter kind `P_NOTDATE`.
Checked against Python `datetime` on ~27k random dates. Not done: parsing (`ParseDate`),
operators. Fixtures: `test/date_methods.cpl`, `test/date_methods_err.cpl`.

`d.Format(str pattern:="YYYY-MM-DD")` writes a date with Moment.js-style tokens, always the
longest one at each position: `YYYY`, `YY`, `MMMM`/`MMM` (month name full/3 letters), `MM`/`M`,
`DD`/`D`, `dddd`/`ddd` (weekday name, ISO order from Monday). Text between `[` and `]` is copied
verbatim (`[` without `]`: `Format: unclosed [ in pattern`), any other byte is copied, so
non-ASCII passes untouched (tokens and brackets are ASCII). Capital `D`/`M`/`Y` outside brackets
are tokens: `"Data DD"` gives `4ata 04`. Names are Italian, lower case, hard-coded
(`nomiMesi`/`nomiGiorni`, no system locale). No pattern or `nil` gives the ISO form (same as
`print`). Date tokens are upper case and weekday names lower case so that `HH`/`mm`/`ss` stay free
for `datetime`/`clocktime` (below). `giornoSettimanaIso()` is shared by `DayOfWeek` and
`Format`. Fixture: `test/date_format.cpl`.

The methods of `datetime` (`NATIVE_METHODS(datetime)`, receiver `const datetimeObj*`) are
`Year()`, `Month()`, `Day()`, `Hour()`, `Minute()`, `Second()`, `Millisecond()`,
`DayOfWeek()` (ISO), `DayOfYear()`, `IsLeapYear()`, `DaysInMonth()`, `Date()` (`date`),
`Time()` (`clocktime`), `AddDays`/`AddMonths`/`AddYears` (the time stays; a missing day becomes
the last of the month, `mesiAggiunti` shared with `date`), `AddHours`/`AddMinutes`/`AddSeconds`/
`AddMilliseconds` (crossing days and years), `DaysTo`/`SecondsTo`/`MillisecondsTo(other)` and
`Format(pattern:="YYYY-MM-DD HH:mm:ss")`. `istanteDiviso` splits the milliseconds into days (floor)
and milliseconds of the day; every produced instant goes through `nuovoIstante` (years 0000-9999,
else `<name>: date out of range 0000-9999`). Distances are `other - this`, truncated
towards zero (`DaysTo` counts whole elapsed days, not date changes: `Date().DaysTo` for those);
with 64-bit ints every distance between 0000 and 9999 fits, milliseconds included (`risultatoInt`
is gone). `clocktime` (`NATIVE_METHODS
(clocktime)`) has `Hour()`, `Minute()`, `Second()`, `Millisecond()`, `Add*` that **wrap around
midnight** in both directions (`oraSpostata`, modulo 86 400 000), `SecondsTo`/`MillisecondsTo`
(always fit) and `Format(pattern:="HH:mm:ss")`. `Format` is `formattaParti(partiTempo, pattern)`,
shared with `date` (`formattaData` fills it): Moment tokens `HH`/`H`, `mm`/`m`, `ss`/`s`, `SSS`
are active only for a value with a time, the date tokens only for one with a date, so
`date.Format("HH")` and `clocktime.Format("YYYY")` copy them as text; no 12-hour tokens. The
defaults have no milliseconds. `date.WithTime(clocktime t)` gives the `datetime` (no argument or
`nil`: midnight). Free built-ins `MakeDateTime(year, month, day, hour:=0, minute:=0, second:=0,
millisecond:=0)` and `MakeClockTime(hour, minute:=0, second:=0, millisecond:=0)` validate like
the literals (`MakeClockTime: invalid time: 24:0:0.0`, numbers as given). New macro kinds:
`P_NOTDATETIME`, `P_NOTCLOCKTIME`, `P_CLOCKTIME` (nil -> `nullptr`), `BI_RIT_datetime`,
`BI_RIT_clocktime`, `BI_SELF_datetime`, `BI_SELF_clocktime`. Checked against Python `datetime`
on 39k random operations. Fixtures: `test/datetime_methods.cpl`, `test/datetime_methods_err.cpl`.

The type `any`/`?` **is `theNil`** at runtime, so every place that prints a type as a component
goes through `stampaTipo(t)` (`any` for `theNil`, else `t->print()`): `array[...]`, `dict[...]`
(it used to print `array[...]`), tuples, unions, `T!`, func types, `with` bases, the signatures
of pcode procs/funcs/methods (parameters and result) and of built-ins, and the type-check
messages. Any new place that prints a type must use it. A type
that rejects `nil` prints as **`T!`** (`notType::print`): `int!`, `array[str!]`, `any!`, and with a
predicate `int! with(...)` (the `!` sits on the base, not after the predicate); signatures and
type-check messages follow (`il tipo int!`). In source `T not` and `T!` are synonyms, both still
accepted. A bare alias still prints `nil`
(`type any a` then `? a`): the value is `theNil` itself. Fixture: `test/type_print.cpl`.

## `verify`: the contract verifier

`./cpl2-verify [--all] [--no-overflow] [--types] [--effects] [--solver <path>] prog.pcd` (change verificatore-contratti) proves, without
running anything, the checks of a compiled program. It reads the `.pcd` (no extension: `.pcd`
appended, as in the interpreter), writes no file, and asks an SMT solver: `z3` from the `PATH`,
or `--solver` (any solver speaking SMT-LIB2 with `-T:10`). Errors on stderr, exit 2: `verify:
cannot open p-code file: x.pcd`, `verify: x is not cpl2 p-code`, `verify: x has errors` (no
`PCODEEND`, or `PCODEEND <n>` with n > 0: a failed compile still writes the `.pcd`, and `verify`
used to verify it as if it were good, e.g. `1 proved` on a pure func reading a module variable;
fixed in change verifica-dichiarazioni-classi), `verify: solver not found: z3`, `verify: solver error: ...`, an unknown option
(+ usage). Report on stdout, in line order: `<module>:<line>: <obligation> <outcome>` for every
obligation `refuted` or `not proved` (with `--all` also `proved` and `proved assuming laws`), then `  counterexample: a = 5,
b = nil` (or `  possible counterexample:` for a `not proved` one), last line `verify: <p> proved,
<r> refuted, <n> not proved`. Exit 1 if something is refuted, else 0. `--no-overflow`
(2026-12-23) drops the `overflow` obligations in `obbligo()` (not listed, not counted) while the path
still assumes there is none, so the other results hold "if there is no overflow"; the interpreter is
unchanged. Test: `test/verifica/no_overflow.cpl` (its `.ver` has the overflows; `verify_test.sh` also
checks the output with the option; its three refuted cases run in `controesempi.cpl`).

Obligations: `assert`, `invariant` (loop invariants: at loop entry and at the end of each turn, see "Invariants"), `for <i>` and `for each` (loop heads, see below), `post` (in the function's own unit), `pre of f` (at each resolved call),
`overflow` (`+ - *`, unary minus, `/`, `div`, `FOR_NEXT`), `division by zero` (`/ div mod`),
`operand` (an operand that makes the operation a runtime error: nil or a bool in arithmetic and `<
<= > >=`, a non-bool condition of `if`/`while`/`not`/`and`/`or`, and the real rules of `=`/`<>`,
see below), `type of x` (a write into a slot declared `int`, `int!`, `bool`, `bool!`, a class of
the module, `C`/`C!`, or `str`, `float`, `date`, `datetime`, `clocktime`, `array[...]`,
`dict[...]`, `tuple[...]` with or without `!`: `VAR_STORE`, stores, `result :=`, arguments of a resolved call; `VAR` without
a value is not checked, like the interpreter), `name x` (a `LOAD x` or `STORE x` by name where
neither the module nor the func/proc declares `x` anywhere: `nomiModulo`, `Unita::nomiDichiarati`,
`var`s, parameters, `catch`, func/class/type/enum names, `import` symbols and `from` names; at
runtime `x name not found`, or `cannot be assigned` for a built-in; in methods too, with the class's
member table (change nomi-membri-verify, see below); a `LOAD` of a name of `theBuiltIn` is fine: `nomiBuiltin` is now derived from the
built-in table (see "Built-ins" below), plus `error`; `@x` (`LOADREF`) is
checked the same way, but a built-in counts as undeclared too: `@At: not a variable`), `member x of C` (`o.x`, `o.x := v`, `C.x` on a module class), `index` and `key` (see "Indexes and
keys" below), `type of element` and `modifiable` (see "Container writes" below), `argument p of f` and `arguments of f` (the arguments of a call to a built-in, see "Built-ins"
below), `pre of f` and `overflow` also for the domain errors of built-ins (see "Domain errors of
built-ins"), `class C`
(each non-generic class of the module: the declaration rules the interpreter checks at `ENDCLASS`,
see "Class declarations" below; refuted ones print `  error: <message>`). `unsupported <PCODE>` (not proved) means the unit stopped there:
`COMMENT` (generics), an unbalanced stack (`LOCAL` is a no-op: it only restricts dotted access). **`proved` must never be wrong** for a run
with `--typecheck` (a runtime error earlier on the path counts as not violating), and it never uses
a law: `proved assuming laws` is only as good as the one-line laws of the module, which `verify` takes
as true (change leggi-in-verify, see "Pure funcs and laws" below); `refuted` means
the solver found inputs reaching the failure on a path with no approximation, **assuming that
every call before it returns normally** (as every earlier implicit check is assumed to pass):
a call (and anything that counts as one: `LOADX`, `SLICE`, `LOAD_PARTIPO`, a constructor with
`Init`...) makes the values it may change arbitrary and approximate (`effetti()`), so an
obligation or a branch depending on them is approximate, but it does not make the path
approximate any more. Returning normally also means the receiver was an object: the callee of an
unresolved `CALL` and the container of `LOADX`/`STOREX`/`SLICE`/`STORESLICE` are assumed to have
tag 3 (`riceventeOggetto`; nil, an int or a bool would stop the run there), so a counterexample
never gives them `nil` (`h = nil` before `h()` never reached the `assert`); a type value (tag 0 in
the model) is a valid receiver, and a receiver certainly nil assumes nothing. Test:
`test/verifica/riceventi.cpl`. **A certain error
does not stop the verification**: when the hypothesis "no error" of an obligation is literally
`false` (`obbligo`: a wrong constant, `nil` into `T!`, an exact instance of another class, a name
never declared, `assert 1 = 2`), the obligation is recorded but the path is not closed: the code
after it is verified as if the error were fixed (`erroreCerto`; a slot written with a certainly
wrong value gets any value of its declared type, the result of the operation is approximate). So
an obligation after a certain error may be `refuted` although a real run stops earlier, at the
first one; errors decided only by the solver (inputs that fail) are still assumed away.

How it works (`verify.cpp`, one file; it includes only `pcodes.h`/`pcodes.c`/`cli.c`):
- **Units**: the module code (skipping func/proc/class bodies) and every `FUNC`/`PROC` up to its
  `ENDFUNC`/`ENDPROC` (methods too, named `C.m`). The module unit runs first and records the
  declared types of module variables (`tipiModulo`, `valoriModulo`). Each unit is verified alone:
  parameters are inputs of their declared type, `pre`s are hypotheses, a module variable read by
  a function is any value of its type (approximate). Header (`dividiInUnita`): result type =
  type pcodes between the previous `LINE` and `FUNC`; the head `[corpo, testaFine)` = `old.` saves
  and `pre`s (all `PRE`s are at the start, the compiler enforces it); the tail `[codaInizio, fine)`
  = the `post`s, moved to the end by the compiler, found walking back from the first `POST`
  (`inizioEspressione`, `IF_AND`/`IF_OR` segments skipped whole; if it fails, calls just don't use
  the posts).
- **Values** (`Val`): a triple of SMT terms `tag` (0 nil, 1 int, 2 bool, 3 anything else),
  `i`, `b`, plus `approx` (may differ from a real run) and `opaco` (tag may be 3). Every non-atomic
  term gets a named constant defined by an axiom (`Ctx::def`), so merges never blow up. Strings,
  floats, dates, containers, objects are tag 3. Types (`Ty`): `int`, `int!`, `bool`, `bool!`, `any`,
  other base types and containers (`T_OTHER`), a class of the module (`T_CLS`/`T_CLSN`, the name
  in `Val::di`/`Var::cls`/`Parm::cls`) and `T_UNK` (`with` types not modelled by change with-verify, unions with an unmodelled alternative,
  classes, aliases and enums of other modules, generic classes, states: a store there gives a fresh
  value and counts as a call, since a `with` predicate runs code). **Unions, aliases, enums** (change
  unioni-alias-enum-verify): a union whose alternatives are all modelled is a `TipoS` of genre `|`
  (`unione()`: alternatives flattened in `args`; `T_UNK` if one is unmodelled, `T_ANY` without a full
  type if one is `any`), built by `OR_TYPE` in `passo` and `valutaTipi`; the slot's value type is
  `T_ANY` (no effects on a store), `ts` the union; `NOT_TYPE` on it gives `T_OTHERN` in the full type
  (in source only through an alias: `(int|str)!` is a signature type). `entra` = OR of the
  alternatives (each with its nil rule), `sottotipoCerto` handles unions on both sides, `adattaS`
  (after `adatta`) gives a `#float` value when `promuoveInt` (a float alternative and none taking an
  int) and drops `dich`. Aliases: `aliasModulo` (each module `TYPEDECL`: the pcodes from the previous
  `LINE`), resolved by `risolviAlias` (memoized, recursion guard) in `valutaTipi`'s `LOAD*` and by
  `tipoDiModulo` in `passo` (`LOAD_MODULE`; `LOAD_LOCAL` only in the module unit; `LOAD` of a name the
  unit does not declare, not in methods). Enums: `enumModulo` (from module `ENUM`), genre
  `#e:<name>` (a `#` genre: not an instance, `delGenere` compares names); `LOADX v` on an enum type
  with `v` one of its values is an exact non-nil value of that genre, no effects. `appartieneS` (for
  `IS`/`CASE_TYPE`, `is` rules: nil only in `any`, no promotion, a container only when its `dich`
  proves it) decides base genres, enums, unions, aliases and classes without effects. `entra` and
  `appartieneS` take `tag 3` as false for a value that is not `opaco`. Test:
  `test/verifica/unioni_alias_enum.cpl` (six refuted cases in `controesempi.cpl`);
  `inferenza_valori.cpl`'s `d6` (an alias argument) is no longer `not proved`. A union as the type
argument of a resolved generic call is substituted whole (`tipoParm`); `f[ios]` with one argument
compiles to `SLICE` and stays opaque. Spec: `openspec/specs/contract-verifier`; the change is archived as
  `2026-12-20-unioni-alias-enum-verify`. **Classes** (`classiModulo`, from `CLASS` + the `LOAD`s before
  `INHERIT`/`IMPLEMENTS`; a base that is not a simple name makes the hierarchy unknown):
  `derivaDa(a,b)` answers yes/no/unknown, bases and interfaces alike. A value knows its class in
  `Val::di` (+ `esatta`): an instance built by `C()` is exactly `C`, a slot or parameter of type `C`
  holds `C` or a derived class; string, float, date constants and array/dict/tuple literals are
  `#str`, `#float`, `#date`, `#container`, exactly (never an instance). The check is
  `nil` (without `!`) or tag 3 and `derivaDa`: exact and not derived = refuted, derived = proved,
  anything else a fresh bool on an approximate path (not proved). **Genres**: the other base types
  and the containers carry their genre the same way (`genereTipo`: `#str`, `#float`, `#date`,
  `#datetime`, `#clocktime`, `#array`, `#dict`, `#tuple`; `""` for signatures, never checked), in
  the type value, in `TipoD::cls`/`Var::cls`/`Parm::cls` and in the values (constants, literals,
  a slot of that type after its check). The check is `nil` (without `!`), an int for `#float` (the
  promotion), or tag 3 of the same genre (`delGenere`: an instance or another genre is `false`).
  **Container elements**: a container type has its full type `TipoS` (`args`: the element type of
  `array`/`dict`, one per position of a `tuple`; in `Val::tipoS` for a type on the stack,
  `TipoD::s`, `Parm::ts`, `Var::ts`, `tsModulo`), and the check is recursive (`entra`). A literal
  just built (`ARRAY`, `DICT`, `TUPLE`) keeps its element values (`Val::elementi`; of a dict the
  values) and is checked element by element, as the interpreter does for an open container
  (promotion included, a tuple by length and position). Once stored anywhere the elements are
  dropped (`segnaClasse`, and the value a `STORE` leaves on the stack): the container may be
  modified or aliased afterwards, and a typed slot has marked it. A container read from a slot of
  type `S` (`Val::dich`, an upper bound of its mark) fits `T` only if `sottotipoCerto(S, T)`
  (identical, `T!` from `T!`, derived classes, `any`; int is **not** a subtype of float);
  anything else is unknown (not proved): `array[int]` into `array[float]` really fails. `is C` is the same rule, with no
  effects. A variadic parameter is `#array` (`...`) or `#dict` (`*`), never nil at entry (its slot
  stays nullable: the body may assign `nil`), and `LOADX Len` on a value of genre `#str`/`#array`/
  `#dict`/`#tuple` is a non-negative int (approximate) with no effects: the accessor runs no code. A class name read as a value carries `Val::classe`, so `tipoDa()` gives the type of
  `var C x` and `C!`.
  A variable has a declared type (checks writes) and a values type (`tv`: `int!` declared with
  `var int! x` and no value may still be nil).
- **Paths**: one state, forks at conditional jumps, merge (`ite` on the path conditions) at each
  `LABEL`. After every implicit check the path assumes no error (the run would have stopped),
  except after a certain error (see above).
  Loops: a `LABEL` reached by a backward `GOTO`/`IF_FALSE` is a loop head: the variables written
  in the loop (and, if it calls anything, the module variables and `@` parameters) become any value
  of their type, and the path is approximate. `for`: `FOR_TEST` gives `i <= end` (`>=` with a
  negative step) in the body. `for each`: the iteration variables are any value of their
  **declared** type (`FOREACH_NEXT` stores with `--typecheck`, so `for each int! v` is never nil); the
  loop heads' own errors are the obligations `for <i>`/`for each` (see "Loop heads" below). `try`: the body
  runs on the current state; catches and the code after `finally` start from the entry state with
  everything the `try` writes made arbitrary.
- **Calls**: `CALL n` (no `S` flag; names, `@` and variadics are matched first, see "Argument
  matching" below; `V` and `P` do not count) on a func/proc of the module read with `LOAD_LOCAL`/`LOAD_MODULE`
  (the value carries `func`) is **resolved**: type
  obligations on the arguments, the callee's head re-run with the parameters bound (`M_TESTA`: its
  `PRE`s become `pre of f` at the call line; the head's `Esec` gets the caller's `ingressi`, so a
  refuted `pre of f` prints the caller's inputs as counterexample — before 2026-12-19 it printed
  none: `chiamataRisolta` did not copy them), then module variables and `@` parameters arbitrary,
  the result a fresh value of the result type **or nil** (a func may never assign `result`;
  **not nil** when its summary says so, see below), and
  the callee's tail re-run (`M_CODA`: `POST`s are hypotheses; parameters the body writes are
  arbitrary there). An instantiation `f[T1,...](args)` of a module generic func **without value
  parameters** (`funcGeneriche`) whose constraints certainly hold is resolved the same way: the template value carries
  `generica`, `GENERIC_INST` makes it `istanziata` with the type arguments (`targs`, no effects:
  the signature holds only types) and `chiamataRisolta` substitutes them in the parameters and the
  result declared exactly `T` or `T!` (`Parm::par`, `Unita::risPar`, from `valutaTipi` with the
  `GENERIC_FUNC` names); a call to the template (inference) is resolved only when every type
  parameter is deduced exactly (change vincoli-verify, see "Constraints of generics" below). `C()` on a class of the module with no arguments, no `Init` and no attribute
  initializers, in itself and its bases (`classeSemplice`), runs no code: an exact instance and no
  effects; otherwise the instance comes with the effects of a call. Nesting stops at depth 3. Any other call, `LOADX`, `STOREX`, `SLICE` (not on arrays, tuples, dicts: see "Indexes and keys"),
  `STORESLICE`, `is` with an unmodelled type (`with`, signatures; base genres, enums, unions, aliases and module
  classes are decided by `appartieneS`): an arbitrary (approximate) result and module variables
  arbitrary; the path itself is not approximate (see "refuted" above).
- **Summaries** (`riassunti()`, before the verification): the module code is run silently (for
  the types of module variables), then every func of the module that is not a method is run and
  the solver is asked whether a path reaches the end of the body with `result` still nil; if not
  (or no path reaches the end: every path raises), `Unita::risNonNil` is set and a resolved call
  gives a non-nil result. Repeated until nothing changes (at most 4 rounds), so a func using
  another summarized func is summarized too. The obligations of these runs are dropped and the
  module tables are emptied: the real verification runs afterwards. Sound like `proved` (runs with
  `--typecheck`): only the absence of nil is learned, not the value. Test:
  `test/verifica/risultato_non_nil.cpl`.
- **Loop heads** (change cicli-verify): `FOR_TO`/`FOR_DOWNTO` give the obligation `for <i>`
  (`forInit`: start, end and step ints, step `> 0` with `to`, `< 0` with `downto`; a literal step of
  the wrong sign is a certain error), then assume it as before; `FOR_NEXT` gives `for <i>` on the
  variable being an int (`pcodeForNext`, on the `end` line), so its `+` no longer lists an `operand`.
  `FOREACH_INIT` gives `for each` per collection (`iterabile`: `#array`/`#dict`/`#tuple` tag 3, an
  enum of the module read as a type; another genre, an instance, nil, int, bool are false; an opaque
  value of unknown genre a fresh bool, with `cattivo` = "not tag 3", so `any x` is refuted with
  `nil`/`0` but a method result is `not proved`); a parallel one (`FOREACH_INIT 2`) also equal
  lengths (`lunghezzaNota`: literals with `elementi`, module enums; else not proved). The genre is
  kept in `foreachGenere` for `FOREACH_KEY`: a tuple or an enum is refuted, unknown not proved. The
  path becomes approximate at `FOREACH_NEXT` (it used to be at `FOREACH_INIT`, which would have hidden
  the key obligation). Quantifiers and comprehensions get the same obligations (same pcodes). A
  nullable parameter `array[int] a` iterated is now refuted with `a = nil`: real (the interpreter
  stops), so `quantificatori.ver`, `variabile_testa.ver`, `invarianti.ver`, `cicli.ver` changed and
  three cases joined `controesempi.cpl`. Test: `test/verifica/cicli_errori.cpl` (13 refuted cases in
  `controesempi.cpl`). Spec: `openspec/specs/contract-verifier`; the change is archived as
  `2026-12-20-cicli-verify`.
- **Names in methods, dotted members** (change nomi-membri-verify): `Unita::classe` is the
  non-generic class a unit belongs to; `MembroClasse` got `locale` (from `LOCAL`) and `costante`
  (`CONST`, methods, enums, named states). `dichiarazione(n)` replaces the old method exclusion of
  `maiDichiarato`: in a method a name is declared if the unit, the module or the class table
  (`nomeInClasse`, own and inherited members) has it; a table `incerto` or a generic class declares
  everything; a name only a derived module class declares (`ereditaDaLetta`, `INHERIT` only) gives
  `name x` not proved (`nomeForse`). Accessors do not count for a bare name. `THIS` in a method of
  such a class is an opaque non-nil value with `di` = the class (not exact). `LOADX`/`STOREX` in the
  opaque branch, after `riceventeOggetto`, call `controllaMembro`: on a value whose `di` is a module
  class, or on the class itself (`Val::classe`), `esitoMembro` repeats `instanceObj::load`/`store`
  and `classObj::load`: a member (not `local`; not constant when written), on an instance also the
  accessor of the half used (`get_x`/`set_x`, the other half alone is `read-only`/`write-only`) and
  `Clone` (`cloneDiDefault`) when read. The obligation `member x of C` is certain (`refuted`) for a
  flag error, an exact instance or the class; for a missing member on a possibly derived value it is
  `not proved`. Not done: `q.x` on modules, guarded attributes, frozen instances. Test:
  `test/verifica/nomi_membri.cpl` (12 refuted cases in `controesempi.cpl`); no other `.ver` changed. Spec:
  `openspec/specs/contract-verifier`; the change is archived as `2026-12-20-nomi-membri-verify`.
- **Indexes and keys** (change indici-chiavi-verify): `SLICE`/`STORESLICE` on a value of genre
  `#array`/`#tuple`/`#dict` are modelled (`indicizza`), with no effects (no code runs); another `#`
  genre (string, float, date...) is a certain `index` error; an instance, a type or an unknown genre
  stays opaque. **Length**: `lunghezza(v)` is a tuple's element count (or `tuple[...]` arity), a
  literal's size while `letterali[id]` is at the current state version, else the uninterpreted
  `(lun id stato)` (bounds `0..2^62`), else a fresh int; `esatta` (every value possible in a real run:
  an input at `statoIngresso` in `M_UNITA`, a constant, a term in `lunEsatte`) decides whether an index
  beyond it is `cattivo`. `LOADX Len` on these genres returns it (not approx when exact). The callee of
  an array/dict/tuple method keeps its receiver (`Val::ric`): `Insert`/`Remove` conditions use its
  length, and `Append`/`Insert`/`Remove`/`Clear` bind the length after to the one before as a **path
  fact** (`assumi`, `fattoSulCammino`; `Remove` only when `l0 > 0`): a global axiom made the whole unit
  contradictory after a certain error, whose path goes on without assuming the `pre` (found by the
  comparison: everything became `proved`). A write `a[i] := v` bumps the state (`scritturaContenitore`)
  keeping lengths; `COMPR_APPEND` bumps it. **`index`**: int and `0 <= i < length`. **`key`**: `(ha id
  stato tag i b o)` (a constant string key has a symbol per text, `termineChiave`); `d.Has(k)` returns
  it, `d[k] := v` assumes it; a dict literal with constant keys (`chiaveCostante`, the printed form)
  decides; otherwise `not proved` (kept visible without `--all`: owner's decision, 2026-12-20, 71 new
  lines over 18 sources). Not done: element values, `MULTISLICE`, dict length after `Remove`/`Clear`,
  `Clone()`, frozen containers. Test: `test/verifica/indici_chiavi.cpl` (8 refuted cases in
  `controesempi.cpl`); `domini_builtin.ver` (`togli`: `a.Remove(i)` on an input array is now refuted
  with an empty array, run in `controesempi.cpl`).
- **Module constants in functions** (change costanti-modulo-verify): `P_CONST` in the module unit
  copies the value of the constant into `costModulo` when it is **portable** (`valorePortabile`, next
  to `argomentiPortabili`: not approximate, and `nil`, an int or bool literal, or an exact tag-3 value
  of genre `#str` (with `testo`), `#float`, `#date`, `#datetime`, `#clocktime`) and the declared type
  is not `T_UNK` (a `with` predicate runs code); otherwise, or with two different values, the name goes
  to `costNonPortabili`. Both are emptied with the other module tables in `riassunti()`. In a function
  `leggiModulo` (`leggiCostanteModulo`) makes the slot `m:<n>` a `cost` `Var` holding that value
  (exact, a fresh `id` for tag 3), not an input of the counterexample; `effetti()`/`havoc()` no longer
  erase a `cost` `m:` slot. `P_LOAD` of such a name the unit does not declare uses it too (a func
  declared before the constant; in a method only when the class has the name in its `CLASSUSE`,
  `classeBloccaNome`: no member of the hierarchy can hide it; generic classes: unchanged). Sound
  because a read succeeds only once the slot is declared (before: `name not found`) and nothing runs
  between `VAR_STORE` and `CONST`. Not done: containers, instances, computed values, constants of
  other modules. `c4.cpl`'s `result := i + zzz` with `const int zzz := 100` is now `overflow refuted`
  with `i = 9223372036854775708` (it was `operand not proved` with `zzz = nil`). Test:
  `test/verifica/costanti_modulo.cpl` (three refuted cases in `controesempi.cpl`). Manual: `docs/verify
  in cpl2.md` 5.1. Spec: `openspec/specs/contract-verifier`; the change is archived as
  `2026-12-21-costanti-modulo-verify`.
- **Method calls on an exact receiver** (change chiamate-metodi-verify): `LOADX m` on a value with
  `esatta` and `di` a non-generic module class whose member table (`tabellaClasse`) is not `incerto`
  and has `m` as a non-generic, non-`local` method (`metodoDiClasse`, forward-declared before `Esec`)
  runs `controllaMembro`, **no `effetti()`** (a member is never an accessor), and pushes an opaque value
  with `Val::metodo` = the unit `<origine>.<m>` (the nearest redefinition) and the receiver in `ric`.
  `chiamata()` resolves it like a module func (no `N`/`S`, depth < 3, `g.ok`, `narg <= parms`, no
  `@`/variadic) with `chiamataRisolta(g, arg, qui, nullptr, &receiver)`, which sets `Esec::haThis`/
  `thisLegato` on the head and tail runs: `P_THIS` gives the receiver there. Obligations are `pre of
  A.m` (the declaring class, also for an inherited method). Receivers that may be of a derived class
  (parameters, attributes, `this`, bare `m()`) are not resolved: only the contract of the declared class
  is used (change contratti-ereditati). Also: in a method `LOAD` of a
  module class, alias or enum is that type when the class has the name in its `CLASSUSE`
  (`classeBloccaNome`; `tipoDiModulo`, or `leggiModulo` for a class, also in a func for a class
  declared after it), so `is(this, C)` works in methods. Not done: generic
  methods and classes, class invariants after the call, pure-method applications (constructors: change init-e-valori-enum-verify). Test:
  `test/verifica/chiamate_metodi.cpl` (seven refuted cases in `controesempi.cpl`). Manual: `docs/verify
  in cpl2.md` 5.4. Spec: `openspec/specs/contract-verifier`; the change is archived as
  `2026-12-21-chiamate-metodi-verify`.
- **Operators on genres, attributes** (change attributi-verify). **A**: in `aritmetica`, `confronto`,
  `uguale` and `UMINUS`, when both operands have a known genre (`genereNoto`: not opaque, or opaque
  with `di`), `okAritmetica`/`okConfronto` repeat the interpreter's `check_*` (a comment at
  `floatObj::check_num` says so): float with float/int in `+ - * /`, unary minus and comparisons give
  a `#float` (exact, fresh `id`) or a bool, `str + str` a `#str`, comparisons str/str, date/datetime,
  clocktime/clocktime are defined; anything else of known genre is a certain `operand` error. A value
  with `di` is never an int, so no `overflow`/`division by zero` obligation. **B**: `leggiClassi`
  records per attribute the type p-code (`MembroClasse::tipoDa/tipoA`, the type before the first
  `VAR` of a list), `iniziale` (a `STORE`/`STORE_INIT` in `campi.init`), `inizialeCodice`, `guardato`
  (`GUARD`), and per class `invarianti` (`CLASS_INVARIANT`); `infoAttributo(cls, n)` (memoized,
  table not `incerto`, a typed attribute whose type `valutaTipi` evaluates and is not `T_UNK`) gives
  the key `K` (per declaring class), the `TipoD`, `iniziale`, `guardato`, `libero` (not local, const
  or guarded); `gerarchiaInvarianti(cls)` (bases and conformance, unknown classes count as yes).
  `LOADX x` on an instance of such a class (`attributoDi`), and in a method a bare `LOAD x` the unit
  does not declare (`attributoNudo`, needs `haThis`: `preparaUnita` now gives every method unit a
  stable `thisLegato`) read the attribute with no `effetti()`. A `T!` attribute (with an initial value; since change uso-prima-assegnazione every one not inside a `with`)
  is non-nil outside `campi.init` units: an axiom on an `esatta` receiver, else an entry of
  `Ctx::ipotesiAttributi`. **C**: `Ctx::vers` records how a version was born (1 attribute write
  `K`, object id, value terms; 2 container write; 3 creation of an object with nil attributes; 4 merge
  with mothers and path conditions); unlisted versions (entry, `effetti`, `havoc`) are bases. A read
  climbs the chain (`attrIn`: `ite(p = id, value, mother)`), down to the uninterpreted
  `at<K>_t/i/b/o(id, version)` with the type (nil allowed) as axiom. `sCont` skips attribute writes
  and creations for lengths and keys (`lunghezza`, `haChiave`, `letterali`). Writes (`STOREX`, bare
  `STORE`, `STORE_INIT`) check `type of x` and are precise (`scriviAttributo`) on `thisLegato` or an
  exact instance whose hierarchy has no invariants, for an unguarded attribute; otherwise
  `effetti()` (owner's decision, 2026-12-21: an invariant of a derived class may run code). `C()`
  (`oggettoNuovo`) assumes the new id differs from every id in variables, stack, inputs and `this`;
  for a simple class it adds a creation version. A read at the entry version of an input (parameter,
  `this` outside `Init`/`campi.init`) adds `<input>.<x>` to `ingressi` and is exact when the
  attribute is `libero` and the receiver's hierarchy has no invariants, so methods reading `int`
  attributes now get real `operand`/`overflow refuted`. Report: after a `sat` plain query a unit
  with attribute hypotheses asks again with them (`chiedi(..., conAttributi)`): `unsat` is `proved
  assuming attributes`, `sat` takes that model for the refutation; after laws, `proved assuming laws
  and attributes`; the summary is `verify: <p> proved (<l> assuming laws, <a> assuming attributes),
  ...` (non-zero parts only). Also: in a method a `math`-like native import symbol is recognized when
  the class blocks the name. Not done: generic classes and classes of other modules, `with` types,
  `C.x`, writes through `@x`, attributes after a loop that writes them, invariants as hypotheses,
  float values. Tests: `test/verifica/aritmetica_generi.cpl`, `attributi_tipi.cpl`,
  `attributi_valori.cpl` (19 refuted cases in `controesempi.cpl`, with `stati_classi`); `.ver` changed:
  `dichiarazioni_classi`, `invarianti`, `nomi_membri`, `stati_classi`, `uguaglianza_istanze`,
  `leggi_ipotesi` (all reviewed against the previous binary). Manual: `docs/verify in cpl2.md` 4 and
  5.5. Spec: `openspec/specs/contract-verifier`; the change is archived as `2026-12-21-attributi-verify` (the summary requirement was split in two after archiving, for the 500-character limit).
- **Class states** (change stati-verify): `leggiClassi` (now called inside `dividiInUnita`, before the
  units, so a parameter type `C.Nome` resolves) reads `CLASS_WITH` into `ClasseLetta::stati` (k ->
  parent, line, name) and gives `MembroClasse::statoK` to a named state, a `STATE_PRE` method and a
  `GUARD` attribute (`guardiaK`); `VERIFY_UNITA=1` prints `with<k><<parent> Name` and `member@k`. A
  state type is the class string `"C$k"` (`classeBase` strips it, `derivaDa` handles it: a state of the
  same class equal or nested). `Esec::condizione(cls,k,r)` runs the unit `C.with.<k>` in a child `Esec`
  (`modoLegge`, a copy of the state, `this` = `r`, `nomeThis` for the counterexample names), memoized
  per (unit, receiver, state version); an opaque call inside gives `effetti()` to the caller
  (`effettiCatena`), recursion (`catenaInCorso`) or depth 3 give a fresh bool. `catena()` chains from
  the outermost state with guarded hypotheses. `STATE_PRE`: hypothesis in `M_UNITA`, obligation
  `state of C.m` in `M_TESTA` (an exact receiver); `chiamata()` gives it, `cattivo` false (never
  refuted), for an unresolved call of a protected method (`Val::statoCls/statoK/statoMet`, set by
  `LOADX`/a bare `LOAD` in a method). `LOADX Nome` on an instance and a bare `Nome` are the chain (no
  effects), `C.Nome` on the class a type (`T_CLS` with `di` `"C$k"`, `istanzaDi` evaluates the chain);
  `LOADX m` of a method on a non-exact instance no longer has effects. `scriviAttributo` gives `state
  for x` before the write and stays precise when the chain ran no opaque call. `preparaUnita` assumes
  the chain for a parameter `C.Nome`. Also: `C()` of a class with no `Init` whose initializers are all
  scalar literals (`costruzioneNota`, `ClasseLetta::iniziali`) writes them precisely
  (`valoriIniziali`); a resolved **proc** runs its tail (`post`s after the call, the arrow `>> S`); an
  attribute read decided entirely by precise writes is exact (`attrIn` stops at a write of the same
  id; so `clonazione`, `metodi_speciali`, `assert` fixtures in `test/` got real `refuted` lines, checked
  with the interpreter); `idTermine` of a value without `id` is named `on<n>` (it clashed with
  `o<n>`). Not done: states of generic classes and of other modules, `refuted` on a non-exact
  receiver, conditions calling opaque methods. Test: `test/verifica/stati_verify.cpl` (7 refuted cases
  in `controesempi.cpl`); `.ver` changed: `stati_classi`, `attributi_tipi` (an `operand proved` line
  gone: now an obvious obligation), `attributi_valori` (an `assert` now proved). Manuals: `docs/stati
  nelle classi.md` 8, `docs/verify in cpl2.md` 3 and 5.4. Spec: `openspec/specs/contract-verifier`
  (the change is archived as `2026-12-21-stati-verify`). Fixed afterwards (2026-12-21): `Unita::scrittiCorpo` is
  computed from `testaFine`, not from `corpo`, so the `old.x` saves of the head no longer count as body
  writes and the tail re-run at a call sees the saved value (`post saldo = old.saldo + n` now proves
  the next call's `pre`; only `test/contratti.cpl:81` changed, `not proved` -> `proved`).
- **Class invariants** (change invarianti-classe-verify): `ClasseLetta::invK` (the `k` of each own
  `CLASS_INVARIANT`), `invariantiGerarchia(cls, out)` the list in `calcolaInvarianti`'s order (each
  `INHERIT` base without repeats, then the own ones; false when the hierarchy is not known: a base that
  is not a class of the module), `VERIFY_UNITA=1` prints it (`invariants C.1 D.1`, `?` if unknown).
  `Esec::invarianteDi(cls, r)` runs each hidden unit `C.invariant.<k>` through `condizioneUnita` (the
  body of `condizione`, now shared with the states: child `Esec`, `this` = `r`, memo per state
  version) and ands them. Obligation `invariant of C` (`obbligoInvariante`): at the end of every unit
  of a method that is not `local` nor dotted (`invarianteAllaFine`, after `risultatoAllaFine`, on the
  last `LINE`; `Init` included), at `C()` of a class without `Init` (exact when `costruzioneNota`, else
  never refuted), after a write `o.x := v` from outside (`scriviAttributo`: on an exact instance the
  write stays precise even with invariants, then the obligation; on a non-exact receiver of a module
  class with known invariants a precise version, the obligation with `cattivo` = "outside (`r` is not
  `this`) and the invariants false", `ok` a fresh bool, then `effetti()`: refutable, never proved, as
  a derived class has at least those invariants). Hypothesis (`ipotesiInvariante`, in
  `Ctx::ipotesiAttributi`, so `proved assuming attributes`; once per class, object and state version):
  `this` at the entry of a method other than `Init` (`preparaUnita`), an instance whose `di` is a class
  the first time an attribute of it is read from outside (`leggiAttributo`), and before the write on a
  non-exact receiver. A method inherited from a base is checked only in its own unit, with the base's
  invariants. Choices of the design (D2, D3), not yet confirmed by the owner: the hypothesis goes into
  `assuming attributes`, the obligation is at the end of every method, not only of external calls (a
  `refuted` stays reproducible by calling it from outside). Callgrind not relevant (no interpreter change); `verify` on
  every fixture 43.1 s -> 44.6 s. Test: `test/verifica/invarianti_classe.cpl` (five refuted cases in
  `controesempi.cpl`); `.ver` changed: `attributi_valori` (an `assert` proved assuming attributes, two
  `invariant of I proved`). Manuals: `docs/verify in cpl2.md` 3 (table), 4 and 5.5, `docs/classi in
  cpl2.md` 10, `docs/esempi di leggi.cpl`. Spec: `openspec/specs/contract-verifier`; the change is
  archived as `2026-12-22-invarianti-classe-verify`.
- **Imported modules** (change moduli-verify): `verify` reads the `.pcd` of every module the program
  imports (recursively, once per path: `moduliLetti`), found like the interpreter (dotted name ->
  path relative to the importer's directory; `time`/`file`/`math`/`socket`/`ipc` are never looked up). The tables of
  a unit set (`prg`, `unita`, `classiLette`, `tipiModulo`, `costModulo`, the memos...) are globals for
  the **current** module `M`; each `Modulo` keeps the others in `Modulo::tab` (`struct Tabelle`, at the
  end of the file, `decltype` of each global and `scambia()`), and `attiva(m)`/the RAII `InModulo`
  swap them (a new global table must be added to `Tabelle`). `Modulo` (early, before `Val`'s users)
  holds `nomeQ`, `percorso`, `esito` (0 read, 1 `.pcd` missing with a `.cpl`, 2 neither, 3 errors /
  other version / not p-code), `importi` (index of `IMPORT`/`FROM` -> names), `perNome`, `simboli`
  (import symbol -> module), `presi` (`from` names), and the module-level name sets (`variabili`,
  `costanti`, `locali`, `dichiarati`, `daFrom`, from `leggiImportENomi`). `leggiPcd` (shared with
  `main`) reads a `.pcd`; `caricaModulo` then runs `dividiInUnita`, `tabellaClasse`, `collegaImport`
  and `eseguiModuloInSilenzio` (`riassunti()` plus a silent run of the module code; obligations
  dropped). A `.pcd` older than its `.cpl` is used with `verify: note: <pcd> is older than <cpl>` on
  stderr. `VERIFY_UNITA=1` lists the modules read. Read modules are **not verified**. Obligations:
  `import q` (`obbligoImport`: proved; `not proved` when only the `.pcd` is missing; `refuted` when
  neither exists or it has errors; listed with `--all` like `assert`), `name x of q` (`obbligoNomeModulo`,
  decided without the solver: declared and not `local`; for a write a variable, not `const` nor
  declared by func/class/type/enum/import; a `from` name of `q` written is undecided; an unknown name
  that is a built-in is skipped). `Val::simbolo` is the value of an import symbol (`simboloModulo`
  at `LOAD_LOCAL`/`LOAD_MODULE`, and a bare `LOAD` in a method of a class that blocks the name);
  `LOADX x` on it is `valoreDi` (a func with `Val::modF`, a type through `tipoDiAltroModulo`: class
  `q.C`, enum `#e:q.colore`, alias resolved and qualified; a nested symbol; a variable as any value of
  `q`'s declared type, a portable constant its value), no effects; `STOREX` checks the name and `type
  of x` with `q`'s type (a `T_UNK`/`with` type: `effetti()`). `FROM` checks `import` and each name and
  declares it with `q`'s value; `leggiModulo` gives a func/class/symbol taken with `from` in a function.
  **Calls**: a callee with `modF` != `M` goes to `chiamataAltroModulo`: arguments and result go through
  `traduci` (qualify `di`/`classe` with `qualifica`, keep `modF`, drop what holds only in one module:
  generics, `tipoS`, `dich`, elements, `ric`, states), then `chiamataRisolta(..., qual="q.")` inside
  `InModulo(q)`, so obligations read `pre of q.f`; `Esec::casa` is the module of the code, and the
  caller's `effetti()` runs in it (`stabiliDi()`). `q.C()` is an exact instance (no effects when
  `costruzioneNota` and no invariants in `q`), `LOADX m` on an exact `q.C` instance a method with
  `modF`. `derivaDa` on a class of a read module switches to it (the other name translated with
  `qualifica`); a base written `q.A` (`LOAD q LOADX A` before `INHERIT`, stored as text and resolved by
  `baseEsterna` with the importer's symbols) is followed the same way. `tabellaClasse` copies the table
  of such a base from `q` with qualified origins (the `qual` lambda keeps a dotted name), so `class C` is
  decided with the interpreter's message (`attribute 'n' already defined in base class q.punto`); the
  copied members hold `q`'s p-code, so the table gets `TabClasse::altri` and every other user
  (`membroCerto`, `metodoDiClasse`, `infoAttributo`, `nomeInClasse`, `esitoMembro`) treats it as
  uncertain. The module's tables are built after `collegaImport` (`main` creates the temporary directory
  first, since loading a module runs its summaries). In `controllaTipo1`, an obligation approximate
  only because of unknown answers about the type is re-evaluated with `ottimista` (every unknown true):
  if that is still false, the value certainly fails (`var q.punto v := x` with `x = 0`, and an existing
  case of `astratte_tipo.cpl`). `verify_test.sh` compiles every `.cpl` before the loop, so a module has
  its `.pcd`. Not done: generic classes and funcs, states, invariants and attributes of other modules'
  classes; a read module is not verified. `verify` on every fixture 42.6 s -> 47.7 s (`controesempi`
  reads 34 modules). Tests: `test/verifica/moduli.cpl` (+ `moduli_q.cpl`; seven refuted cases in
  `controesempi.cpl`), `moduli_import.cpl` (module level, exit 1; the script checks the interpreter
  stops with `moduli_import:4: from moduli_q: name 'zz' not found`); `astratte_tipo.ver` changed (a
  `type of f refuted`, run in `controesempi.cpl`). Manuals: `docs/verify in cpl2.md` 1, 3, 3.1, 5.4, 8,
  `docs/moduli in cpl2.md` 7.2, 11. Spec: `openspec/specs/contract-verifier`; the change is archived as
  `2026-12-22-moduli-verify`.
- **Attributes of imported classes** (change attributi-importati): `attributoEsterno` gives the declared type of an attribute that `infoAttributo` does not know because the class is of a module read, or inherits from one (`TabClasse::altri`); evaluated in the module that wrote it (`MembroClasse::mod`), carried here by `portaTipo`.
  Type only, never the value: `leggiEsterno` gives any value of that type, always approximate, the same one until the state version changes (`Ctx::lettiEsterni`), with no effects; a write gives `type of x`, then `effetti()` as before. In a sum a string plus an unknown value is a string. `valutaTipi` knows the types taken with `from`. Fixed in
  passing: an attribute of a union type could be a value of no alternative (a false `refuted`); **the axioms on its tag go in `baseAttr`, never on the value read**, which may come from a write checked only on its own path. Test: `test/verifica/attributi_importati.cpl` (+ `_q`; six refuted cases in `controesempi.cpl`). Manual: `docs/verify in cpl2.md` 5.5. Spec:
  `openspec/specs/contract-verifier`; the change is archived as `2026-12-27-attributi-importati`.
- **Container writes** (change contenitori-verify): obligations `type of element` and `modifiable`.
  `Val::marchioEsatto` says `dich` is exactly the container's mark: `segnaClasse` sets it when a fresh
  literal (`elementi` still there, never stored) goes into a slot `array[T]`/`dict[T]`; also a typed
  constructor (`CALL` on a type value with a container `tipoS`: a new exact `#array`/`#dict`, each
  element/value checked, its length/keys in `letterali`), `Keys`/`Values`/`ToArray` (`risultatoBI`) and
  `Clone()` of array/dict/tuple (same `dich`, a new object). **Freezing**: `Val::congelato` (1 frozen; 2
  built here at `epocaNuovo`) and `Stato::epoca`, bumped by `eventoCongelo()` at `CONST` (which also sets
  `congelato=1` and, for an exact value, puts its `id` in `Stato::congelatiId`, kept by a merge only
  when in every branch), `STORE_INIT`, `effetti()`, `havoc()`; `congelo(v)` = 1 / 2 (built here,
  same epoch, path not approximate) / 0. `nuovoOggetto` marks literals, constructors, `C()`
  (`oggettoNuovo`'s callers), `Clone`; a non-portable module constant read in a function is frozen.
  `obbligoModificabile(r)`: 2 nothing, 1 a certain `modifiable` error (also on an approximate value),
  0 the hypothesis. `obbligoElemento(r, v)` (array/dict with one element type, not `any`): exact mark
  -> `entra`, refutable; upper bound -> refuted only when `entra` is literally false, else `ok` = `entra
  and h`. Hypotheses are fresh bools `hc<n>` in `Ctx::ipotesiContenitori` (`ipotesiContenitore()`),
  asserted only by `chiedi(..., conContenitori)`: after every other query a `not proved` asks with them
  (`proved assuming containers`), then with laws/attributes too (`proved assuming laws, attributes and
  containers`); summary `<c> assuming containers`; hidden without `--all`. Only an obligation built
  with a hypothesis (`Obbligo::ipotesiC`, `obbligoIpotesi`) asks those queries, and it skips the ones
  without them (certainly `sat`: `hc` is free and appears nowhere else, so assumed afterwards it
  constrains nothing) and the refutation query when `cattivo` is `false`: asking for every `not
  proved` of a unit with hypotheses took `verify` on every fixture from 47 s to 74 s, now 47 s. Side
  effect: an obligation whose path is unreachable is `proved assuming containers`, not `proved`
  (`domini_builtin:59`, `index_bounds:50`, `int64:47`). Hooks: `indicizza(true)`
  (`modifiable` then element, as `elemento()`), `chiamataBuiltin` (`modifiable` before `condizioniBI`,
  like the bodies: `erroreCongelato` comes before the index check; element for `Append`/`Insert`),
  `STOREX` on an instance (`di` a class name, not `this` in `Init`/`campi.init`). `elementoLetto`: an
  element read from a container with a `dich` is a value of its element type (approximate), frozen if
  the container is. Owner's decision **pending** (design D5): hypotheses hidden as `proved assuming
  containers` instead of a visible `not proved`. Not done: union slots, unresolved calls marking
  arguments, `COMPR_APPEND`, `MULTISTORESLICE`, `@x`, a container inside a frozen instance. Test:
  `test/verifica/contenitori_scritture.cpl` (11 refuted cases in `controesempi.cpl`); `.ver` changed:
  `attributi_tipi`, `attributi_valori`, `domini_builtin`, `indici_chiavi`, `invarianti_classe`,
  `leggi_ipotesi`, `nomi_membri`, `stati_verify` (new `assuming containers` lines; `stati_verify:8`
  `type of result` now proved: an element of a marked `array[int]` is an int), `riceventi` (one z3
  value). Manual: `docs/verify in cpl2.md` 3, 4, 5.5, 8. Spec: `openspec/specs/contract-verifier`
  (the change is archived as `2026-12-22-contenitori-verify`).
- **Class enums** (change enum-di-classe-verify): the enum `e` of a non-generic class `C` is in `enumModulo` as `C:e` (`:` cannot be in a name), genre `#e:C:e`, `#e:q.C:e` from another
  module; `C` is the class that declares it, so `D.e` of a derived class is the same type. `enumDiClasse(cls, n)` finds it through the member table (`MembroClasse::enumerazione`; a base of another module is fine): used by `LOADX`
  on a class, an alias of it or an instance, and by a bare `LOAD` in a method. In the types written in a class body (`valutaTipi`) the lookup is by position (`enumClassi`, `enumQui`): an own enum already declared hides the module's
  one, an inherited one is not visible there (the interpreter says `name not found`). Generic classes: unknown, each instantiation has its own. The interpreter's messages print only the enum's name (`nomeCortoEnum`), the
  `found`/`expected` line and `--types` write `C.e`. Which value a variable holds: next entry. Test:
  `test/verifica/enum_di_classe.cpl` (+ `_q`; seven refuted cases in `controesempi.cpl`). Spec: `openspec/specs/contract-verifier`; the change is archived as `2026-12-26-enum-di-classe-verify`.
- **Enum values, constructors, attributes after a call** (change init-e-valori-enum-verify). **Values**: each value of an enum has a fixed identity `ev<k>` (`identitaEnum`, key = the enum's full name `chiaveEnum`; in SMT the literal `-k`), the
  same in every unit and module; `ugualiEnum` decides `=`, `<>`, `CASE`; an unknown value is one of the enum's (`idDiEnum`); `unisciId` keeps the identity at a merge (enums only); enum constants are portable; a counterexample prints
  `k = colore.blu`. **Constructors**: `costruisci` runs a construction with `Init` or with initializers that run code: nil attributes, `campi.init` of the bases first, then `Init` (`chiamataRisolta` with `inLinea`, so its arguments and `pre`s are obligations). `corri` runs a body
  silently in the caller's state and gives up (effects of a call, exact instance kept) on a loop, a `try`, a certain error, an unmodelled pcode, depth 3. An inherited `Init` gives `invariant of C` on the construction line.
  **Attributes**: `Effetti::attributi` = the names of the attributes the code may write, on any object (fixed point in `calcolaEffetti`; `contratti` = invariants and inherited `post`s run around the call); after a resolved call a state version of kind 8
  keeps the attributes with other names, not the contents of containers. **A new pcode that writes an attribute must add its name to `registro->attributi`; a new `effetti()` inside a `Muto` drops them all (`attrIgnoti`) unless the `Muto` has `noto`**,
  which says that they are already recorded. `attrIn` is memoized (`Ctx::letti`): without it the time is exponential. Random programs against the interpreter: `enum_casuali.py <first seed> <count> <dir> [<interpreter> [<verify>]]` (60 of them in `verify_test.sh`; it finds
  `verify` broken on purpose). Not done: constructors of generic classes and of other modules, `C(1)` without `Init`, bare calls in a method (`q()`, `this.m()`: still unknown code), bodies other than `Init`. Test: `test/verifica/init_e_valori_enum.cpl` (+ `_q`; nine refuted cases in
  `controesempi.cpl`). Manual: `docs/verify in cpl2.md` 5.4, 5.5. Spec: `openspec/specs/contract-verifier`; the change is archived as `2026-12-26-init-e-valori-enum-verify`.
- **Calls of abstracts** (change astratte-verify): a call `verify` resolves (a module func by name,
  the method of an exact receiver, an instantiation of a generic, `chiamataAltroModulo`) whose unit is
  abstract (`astratta()`: `prg[g.fine].code == P_ABSTRACT`) gives, after `preparaLegame` returns 1 and
  before `chiamataRisolta` (which still runs), `obbligoFisso("implementation of <f>", 0, "abstract
  function called")`: `p`, `A.m`, `q.p`; on the call line, while the interpreter reports the line of
  the declaration. An argument matching error comes first and suppresses it. Only certain errors
  (owner's decision, 2026-12-23): a value known only by its abstract type (`t1 f`, the `@a` branch),
  a method on `this` or a non-exact receiver, `inherited` give no obligation. `tipoDa` now gives
  `T_CLS "@f"` for a value `func` of a module abstract (`var f k := f` kept `func` only with `var any`).
  No existing `.ver` changed. Test: `test/verifica/astratte_chiamate.cpl` (+ `astratte_chiamate_q.cpl`;
  eight refuted cases in `controesempi.cpl`). Manual: `docs/verify in cpl2.md` 3, 5.4, 8. Spec:
  `openspec/specs/contract-verifier`; the change is archived as `2026-12-23-astratte-verify`.
- **`with` types** (change with-verify): `TipoS::with` is the index of the `WITH_TYPE` (`-1` none);
  `valutaTipi`/`passo` build it on a base `baseWith` accepts (`int`/`bool` with or without `!`, `any`, a
  `#` genre, a module class), the rest stays `T_UNK`; `senzaWith` drops it inside unions, containers,
  tuples and generic arguments; `ugualiTipi` compares it, `sottotipoCerto` is true only for the same
  `with`, `sottotipo3` unknown. The parameter scan of `dividiInUnita` and of laws skips the predicate
  (`j=fineDi[j]`: a `with` written in a parameter used to stop the unit as `unsupported parameters`).
  The predicate is the hidden unit `with@<k>` (`unitaWith`, in `Tabelle`), run by
  `Esec::predicatoWith(k, v)` like `condizioneUnita`: child `Esec` with `modoLegge`, `this` = `v`, the
  module names it reads (`LOAD`/`LOAD_LOCAL`/`LOAD_MODULE`) copied from the caller (`leggiModulo` in a
  function; also as `m:` slots); a certain error gives `false`, a non-bool `false`; memo per
  (`k`, module, value, state version); from code of another module or at depth 3: a fresh bool.
  `conPredicato` = base ∧ pc ∧ predicate (a `float` base sees a `#float`); `entra`, `appartieneS` and
  `appartiene` (`is`, `switch type`) use it. Hypotheses: a parameter in `preparaUnita`; a module
  variable in `leggiModulo` and a resolved call's result only when `predicatoStabile` (no module
  variable read, no call). Out: `with` attributes (`infoAttributo`), `with` types of other modules
  (`tipoDiAltroModulo`, `varDi`). Tests: `test/verifica/tipi_with.cpl` (six refuted cases in
  `controesempi.cpl`), `tipi_with_modulo.cpl` (module level, exit 1; `verify_test.sh` checks the
  interpreter stops with `tipi_with_modulo:5: s: value 7 is not compatible with type int! with(...)`);
  `costanti_modulo.ver` changed (`const positivo cinque` now `type of cinque proved` and `assert cinque
  > 0` proved). Manuals: `docs/tipi con with.md` 7, `docs/verify in cpl2.md` 3.1, 5.1, 8. Spec:
  `openspec/specs/contract-verifier` (the change is archived as `2026-12-23-with-verify`).
- **Constraints of generics** (change vincoli-verify): `leggiTemplate()` (in `dividiInUnita`) fills
  `templateModulo` (in `Tabelle`): each module `GENERIC_CLASS`/`GENERIC_FUNC` outside classes, its
  genre (proc/func/class), parameters, which are value parameters, and per type parameter the
  constraints as full types (`valutaTipi` on the pcodes between the declaration's `LINE` and the
  `GENERIC_*`; an alias is resolved; `T_UNK` when not modelled). `VERIFY_UNITA=1` prints `template proc
  q T<array[any]>`. `sottotipo3(S, T)` is the interpreter's `sottotipo` with three answers (1, 0
  certainly not, -1 unknown: signatures, `T_UNK`, classes of other modules). **Written
  instantiations** (`passoIstanzia`, the body of `GENERIC_INST`/`MULTISLICE`, also called by `SLICE`
  on a template of the table: `q[a_any]` with a name compiles to `SLICE`): `controllaIstanziazione`
  repeats `templateObj::istanzia` with fixed obligations (`obbligoFisso`, `error:` with the
  interpreter's message, types printed by `stampaTipoS(T, true)` like `nomeArgomento`: `m.C`,
  `tuple[int,int]`): the count, then each argument a type (`argomentoTipo`: an int, bool or string
  literal is certainly not, printed as the interpreter does) as **`type arguments of f`** (only when
  certainly wrong), then **`constraint T of f`** per constrained parameter (proved/refuted/not
  proved). Templates with value parameters: nothing, as before. A func instantiation becomes
  `istanziata` (resolvable) only when every check is certain. **Inferred calls**
  (`controllaInferiti`, in `chiamata()` before the instantiation branch; positional only, no `@` or
  variadic parameter): for each argument of a parameter declared `T`/`T!` with constraints, the
  obligation `constraint T of f` (`obbligo`, listed with `--all` like `assert`) with `ok = tag0 ∨
  (tag1 ∧ [int ≤ C]) ∨ (tag2 ∧ [bool ≤ C]) ∨ (tag3 ∧ X)`: `X` from `tipoDedotto` (the interpreter's
  `tipoDi`: an open literal `array[any]`/`dict[any]`, `marchioEsatto`'s mark, a tuple literal's element
  types, an exact instance's class, a `#` genre: exact; `dich` or a non-exact instance: an upper bound,
  true only when the bound is in the constraint), unknown = a fresh bool in `ok`, false in `cattivo`. A
  certainly nil argument gives no obligation (`cannot infer`, not modelled). When every type parameter
  has an exact, concordant deduction and every `ok` is literally true, the call is resolved with those
  `targs` (`preparaLegame` + `chiamataRisolta`). Not done: generic methods (`templateLegato`), generics
  of other modules, constraints in parameter types, `cannot infer T`, deduction through `array[T]` or
  `pila[T]`, named arguments in inferred calls. `.ver` changed: `classi_generiche`, `funzioni_generiche`
  (`conta[ordinabile](nil, 3)` resolved: `type of r` proved). Tests: `test/verifica/vincoli.cpl` (8
  refuted cases in `controesempi.cpl`) and `test/verifica/vincoli/v*.cpl` (one certain message each:
  `verify_test.sh` compares the first `constraint`/`type arguments ... refuted` + `error:` with the
  interpreter's stderr). Manuals: `docs/verify in cpl2.md` 3, 5.4, 8; `docs/generici in cpl2.md` 11.
  Spec: `openspec/specs/contract-verifier`; the change is archived as `2026-12-23-vincoli-verify`.
- **Argument matching** (change argomenti-nome-verify): `NAMEDPARM b` pushes a marker (`Val::nomeArg`),
  `LOADREF x` a value with `rif` (no longer making the path approximate: every call, resolved or not,
  makes `x` arbitrary when the callee may write it); `Ins::spreadFlag` is the `S` of `CALL` (spread
  calls stay opaque). `Esec::abbina` repeats `abbinaArgomenti` (messages included, `?` for a marker
  without a value); `preparaLegame(g, raw, chiamato, nomeObbligo, targs, consentiRif, Legame&)` runs it
  on a unit's parameters, then the checks of `legaPassato` in parameter order (`is by reference: pass
  @name`; the type of `@x`, `tipoDiVar` of the caller's slot found by `chiaveRif`, equal to the
  parameter's: `ugualiTipi` or `sottotipoCerto` both ways; certainly different only for base types and
  containers (`tipoStrutturale`), two module classes, or int/bool against another kind, printed by
  `stampaTipoS` as `stampaTipo` does; unknown: `not proved`). An error is `obbligoFisso("arguments of
  f", 0, message)` (decided without the solver like `class C`, `error:` line; `-1` = not proved) and the
  call stays opaque; positional calls with too many arguments too (they used to be unresolved
  silently). The name in messages is `nomeChiamato` (a method's bare name; an instantiation `f[int]`
  only with printable base type arguments). `chiamataRisolta(g, Legame, ...)`: a parameter not passed
  is its literal default (`Parm::defIni/defFine`, `defaultLetterale` runs the pcodes through `passo`),
  any value of its type for a computed default, `nil` without default (checked: a `T!` not passed is
  `type of a refuted`, as `-c`); a `@` parameter holds the caller's value in the head, the caller's slot
  becomes `nuovoVar` of its declared type when `Unita::rifScritti` (a `STORE*`/`LOADREF` of the name in
  the body) has it, and in the tail the parameter is the new value (`old.p` stays); a variadic is a new
  exact `#array`/`#dict` marked with `Parm::elem` (`va` tells `...` from `*`), each extra checked with
  `obbligoElemento`, its length/keys in `letterali` of the head and, when `Unita::corpoSenzaChiamate`,
  of the tail. `applica` only when every parameter is passed and none is `@`/variadic. Built-ins:
  `chiamataBuiltinPerNome` (any non-spread call) matches with names, fills skipped defaults from
  `ParBI::defTesto` and calls `chiamataBuiltin` with `passati`; too many arguments is now the fixed
  obligation with `error:`. Other modules: names and variadics, no references. Tests:
  `test/verifica/argomenti_nome.cpl` (8 refuted cases in `controesempi.cpl`, plus two of
  `chiamate_metodi.cpl`) and `test/verifica/argomenti/a*.cpl` (one matching error each: `verify_test.sh`
  compares the first `arguments of ... refuted` + `error:` with the interpreter's stderr). `.ver`
  changed: `chiamate_builtin_modulo`, `chiamate_metodi`, `classi`. `verify` on every fixture 45.9 s ->
  47.1 s. Manual: `docs/verify in cpl2.md` 3, 5.4, 8. Spec: `openspec/specs/contract-verifier` (the change is
  archived as `2026-12-22-argomenti-nome-verify`).
- **`found T, expected U`** (change tipo-trovato-atteso): a line under a `type of x`/`argument p of f` that is not proved. `tipiInizio(expected, value)`/`tipiFine()` around `obbligo()` store
  `Obbligo::atteso`/`trovato` (`tipoMsg`, `trovatoDi`); `stampaTipi`, called by `main`, asks the solver which tags the failing values may have, only for the lines printed. The obligation's own line must keep
  ending with the outcome: `elaborate` reads it. **A new genre or kind of type needs a case in `tipoMsg`, a new kind of `Val` one in `trovatoDi`.** No line when either type is unknown or both are
  equal. Test: `test/verifica/tipi_trovati.cpl` (+ `_q`). Spec: `openspec/specs/contract-verifier`; the change is archived as
  `2026-12-26-tipo-trovato-atteso`.
- **`begin` blocks**: `inBlocco[k]` (computed in `dividiInUnita`) is the `BEGIN`/`ENDBEGIN`
  depth of each pcode. A block's `PRE` is the obligation `pre` in `M_UNITA` (a function's `PRE` stays
  a hypothesis there and `pre of f` in `M_TESTA`), its `POST` the obligation `post`; both are
  assumed afterwards. `dividiInUnita` skips block pcodes when computing a function's head and tail,
  so block contracts are neither `pre of f` nor hypotheses after a call. The block is verified
  inline, not as a separate unit. `BEGIN`/`ENDBEGIN` are no-ops in `passo()` (a row in `effetto()`
  alone would make them opaque). Tests: `test/verifica/blocchi.cpl`, `blocchi_modulo.cpl` (a
  module-level refutation, checked by hand like `rifiutato.cpl`, see "Tests" below).
- **`CASE_TYPE`** (`switch type`) is modelled as `IS` (`appartiene()`, shared): `int`/`int!`/
  `bool`/`bool!`/`any` jump on the selector's tag, so in a `case int` branch the variable read as
  selector is known to be an int until it is reassigned; base genres, enums, unions, aliases and
  module classes are decided without effects (`appartieneS`, change unioni-alias-enum-verify); any
  other type is an unknown bool, with the effects of a call and an approximate path. Test: `test/verifica/switch_type.cpl`.
- **`=`/`<>` follow the interpreter**: with a nil operand they are always defined (no
  obligation); an int or bool on the left with a non-nil value of another kind is an `operand`
  error; an int against a float, or an opaque left operand, gives an unknown result. An opaque left
  operand not of a base genre may be an instance whose `Eq` runs code: `effetti()` as for a call; a
  left operand of a module class makes `operand` hold (change uguaglianza-istanze; test
  `test/verifica/uguaglianza_istanze.cpl`).
- **Pure funcs and laws** (change leggi-in-verify): `funzioniPure()` (after `dividiInUnita`) gives
  every pure (`PURE` first in the body) non-generic module func with an `int`/`int!`/`bool`/`bool!`
  result and no `@`/variadic parameter the symbols `ap<k>t`/`ap<k>i`/`ap<k>b` (`funzPure`, key the
  name, `"@a"` for an abstract). A resolved call of it with all arguments (`chiamataRisolta`), and a
  call of a value of a pure abstract's type (`di` `"@a"`, the implementation as an extra argument),
  call `Esec::applica`: the result's three terms equal the application to the arguments, each
  flattened to tag, int, bool and **identity** (`Val::id`: `vOpaco`/`nuovoDi` give every opaque value
  a fresh name, declared in the SMT file only when an application uses it, `Ctx::dichiara`; a merge of
  different objects clears it; a module func value is `fn<unit>`, `idFunz`), plus the **state version**
  when a parameter is not `int`/`bool` (`Stato::stato`, an int literal bumped by `effetti()`, `havoc`
  and merges of different versions: every call is an effect, a pure func may still modify the objects
  it gets). A direct call of an implementation `g <a>` is also the application of `a` with `g` as
  implementation. These are axioms (facts): no `.ver` changed. The applications are recorded in
  `Ctx::applicazioni`. `leggiDelModulo()` keeps the **one-line** laws (`PURE` first) of a subject in
  `funzPure` with parameters `int`/`bool`/`any`/module classes and at least one **schema** (a call
  `LOAD_LOCAL s`, `LOAD_LOCAL <law param>`..., `CALL n` binding every parameter); the others go to
  `leggiEscluse` (`VERIFY_UNITA=1`: `law s.n: used (2 patterns)` / `not used: <reason>`). After each
  unit `istanziaLeggi` (two rounds) runs the law unit `law.s.n` on every application of its subject and
  schema in an `Esec` with `modoLegge` (no obligation recorded, nested heads/tails too; a certain error
  kills the path), parameters bound to the arguments, the subject bound to the func or the
  implementation, the application's state; it adds to `Ctx::leggi` `(=> (and guard pc) result-true)`,
  guard = argument types by `is` rules (`int` excludes nil) and equal arguments for a repeated
  parameter. The obligation's query is as before; if `not proved` and the unit has law hypotheses, a
  second query with them (`chiedi(..., conLeggi)`): `unsat` is `proved assuming laws` (counted among
  `proved`, hidden without `--all`, summary `verify: <p> proved (<l> assuming laws), ...` only when
  l > 0), `sat` gives the counterexample. Test: `test/verifica/leggi_ipotesi.cpl`. Spec:
  `openspec/specs/contract-verifier` (plus a requirement in `function-laws`); the change is archived as `2026-12-20-leggi-in-verify`.
- **Built-ins** (change argomenti-builtin-verify): `testiFirme` in `verify.cpp` holds every built-in
  signature **as the interpreter prints it** without `<`, `>` and ` -- built-in` (`func int
  builtin.At(str! find, str! source, int! occurrence:=1)`): `builtin`, the methods of `str`,
  `array`, `dict`, `tuple`, `date`, `datetime`, `clocktime`, `error`, `File`, `MemFile`, the native
  modules `math`, `file`, `time`, `socket`, `ipc`. `leggiFirme()` (first thing in `main`) parses them into `firmeBI`/
  `indiceBI` with three hand-written annotations: `puro` (false for `typecheck`, `time`, `file`, `socket`,
  `File`, `MemFile`, like `bi_puro`), `muta` (array `Append`/`Insert`/`Remove`, dict `Remove`/`Clear`:
  they bump the state version, so applications of pure funcs on the objects no longer hold),
  `risNil` (`any` results and `file.Open`, the only `RETURN_NIL` of a non-`any` built-in: a comment
  at `RETURN_NIL` in `interpreter.cpp` says so). The callee carries `Val::bi`: a `LOAD` of a builtin
  name never declared (`maiDichiarato`; in a method also not a member of the class, change
  nomi-membri-verify), `BUILTIN_MOD` (`Val::nativo="builtin"`)
  + `LOADX`, `LOADX` on the symbol of an `import` of a native module (`nativiImportati`, from
  `IMPORTID x IMPORT` in `dividiInUnita`; `simboloNativo` after `LOAD_LOCAL`/`LOAD_MODULE`, unless the
  func declares the name), `LOADX m` on a value whose `di` is a genre with methods (the receiver is
  assumed tag 3; `Len` is still the accessor); `math.Pi`/`E`/`Inf` are non-nil floats. `CALL n`
  without `N`/`S` on it is `chiamataBuiltin`: the obligation `argument <p> of <f>` (a call to `typecheck` makes the path approximate: it may switch the checks off; `f` = `At`,
  `str.Left`, `math.Sqrt`) per parameter with `accettaBI` (`entra` on the parameter type, `int|float`
  as `#float`, which takes an int; a `T!` not passed without default is `nil`; a literally true one
  is not listed), `arguments of <f>` (certain error) with too many arguments, `effetti()` only for
  impure ones, the result from `risultatoBI` (approximate, non-nil except `risNil`; `array[str]`/
  `array[any]` with `dich`). Not done: value/domain errors of the bodies, named/spread calls, `from
  math import Sqrt`, a built-in in a variable. `VERIFY_FIRME=1 ./cpl2-verify` prints the table and exits;
  `verify_test.sh` builds from it a program printing each signature and the `Dict`s of `builtin`, of a
  value of each type and of the native modules, runs it with the interpreter and fails if a
  signature differs or a `Dict` name is missing (constants and the `File`/`MemFile` types excepted):
  **a new or changed built-in must go into `testiFirme`** (a comment at `BUILTIN_FUNC` says so).
  Tests: `test/verifica/chiamate_builtin.cpl` (its two refuted cases run in `controesempi.cpl`),
  `chiamate_builtin_modulo.cpl` (module-level certain errors, exit 1; the script checks that the
  interpreter stops with `chiamate_builtin_modulo:4: too many parameters calling At`); `tipi.cpl`'s
  opaque case became a method on an `any` parameter, `chiamate.ver` lost two `not proved`
  (`time.Milliseconds()` is a non-nil int). Manual: `docs/verify in cpl2.md` 5.4. Spec:
  `openspec/specs/contract-verifier`; the change is archived as `2026-12-20-argomenti-builtin-verify`.
- **Domain errors of built-ins** (change domini-builtin-verify): after the `argument` obligations
  `chiamataBuiltin` calls `condizioniBI(f, nome, arg, lunRic)`, which repeats by hand the `throw`s of
  the bodies (a comment `verify ripete questa condizione` at each one in `interpreter.cpp`): `pre of
  <f>` for `Chr`, `str.Left`/`Right`/`Substr`, `At`/`RAt` (`find` non-empty, `occurrence >= 1`),
  `Asc`, `MakeDate`/`MakeDateTime`/`MakeClockTime` (`dataValida`: leap years with `mod`; `oraValida`),
  `Format` of date/datetime/clocktime (`[` closed), `Add*` of `date`/`datetime` (the
  `spostamentoAmmesso` limits as literals), array `Insert`/`Remove`, dict `Remove`, `math` (`Sqrt`,
  `Ln`, `Log`, `Log2`, `Arcsin`, `Arccos`, `Clamp`; `Sin`/`Cos`/`Tan`/`Floor`/`Ceil`/`Round`/`Trunc`/
  `Sign`/`Pow` only for floats), and `overflow` for `math.Abs`/`Sqr`/`Gcd`/`Lcm`/`Pow` (int `Pow`
  exact only for a literal exponent 0..8). An int condition is `preIntBI` (`ok` = int -> c, a float
  where allowed gives a fresh bool); a condition on a value `verify` does not model (array length,
  a date, a computed string, a float, dict keys) has a fresh bool in `ok` and in `cattivo` only what
  certainly fails (`negato` false), so it is never `proved` and `refuted` only when certain. `Val::
  testo`/`haTesto` (set by `STR_CONST`, in `ugualiVal`, lost by any operation) decide `find`/`text`/
  the pattern; `Val::lunRic` on the callee is the length of an array literal receiver
  (`caricaBuiltin`). A literally true condition is not listed; the obligation is recorded only in
  `M_UNITA`. Not done: UTF-8 validity, frozen containers, `file`/`File` errors, keys of a dict
  literal. Test: `test/verifica/domini_builtin.cpl` (13 refuted cases run in `controesempi.cpl`);
  `chiamate_builtin.ver` gained real `pre of` lines (`At` gives -1, so `s.Left(k)` may fail). Manual:
  `docs/verify in cpl2.md` 5.4 (table of conditions). Spec: `openspec/specs/contract-verifier`; the
  change is archived as `2026-12-20-domini-builtin-verify`.
- **Class declarations** (change verifica-dichiarazioni-classi): the obligation `class C` for every
  non-generic `CLASS` of the module, on the line where the interpreter reports a declaration error
  (first `LINE` before `ENDCLASS`). Decided **without the solver** (`Obbligo::fisso`: 1 proved, 0
  refuted, -1 not proved; a refuted one prints `  error: <the interpreter's message>` instead of a
  counterexample). `leggiClassi()` (after `dividiInUnita`) reads each class body into `classiLette`:
  bases (`INHERIT`) and interfaces (`IMPLEMENTS`) separately (`InfoClasse::basi` still merges them
  for `is`), members in layout order (`VAR`/`VAR_STORE`/`BLOCK_*`, `ENUM`, a named `CLASS_WITH`:
  attributes; `FUNC`/`PROC` without a dot: genre, parameter count, a variadic, first parameter by
  reference, `PURE`/`STATE_PRE` right after `ENDPARM`, `GENERIC_FUNC` kinds and its type pcodes as
  text, result/first-parameter type pcodes as text), `CLASSUSE` names. `tabellaClasse(name)`
  (memoized, recursive over the bases) repeats `pcodeEndClass::exec`: `expandBaseClasses` (method
  identity = declaring class, attribute origin likewise), `checkNomiBloccati`, `checkMetodiSpeciali`,
  `checkAccessori` (types compared only as written or as base types: `nomeTipoSemplice`),
  `checkImplementClasses`, with the same messages (`class <module>.C: ...`); the first error is kept
  and the expansion goes on, so a derived class is checked as if the base were fixed. A base or
  interface that is not a class of the module (`m.A`, `from`, `mia[int]`) makes the table `incerto`:
  not proved unless an error is found among the known parts (absence errors such as `does not
  implement` are then not reported). Not proved also: different constraints/value types of a
  redefined generic method, accessor types that are not base types. Not done: generic classes,
  `checkIstanziazioni`, two classes with the same name (one obligation, the last). **Whoever changes a
  rule in `pcodeEndClass::exec` changes `tabellaClasse` too** (a comment there says so).
  `VERIFY_UNITA=1` prints the tables. Every `.ver` with classes gained `class C proved` lines. Tests:
  `test/verifica/dichiarazioni_classi.cpl` (exit 1: a blocked name and an `assert` after it) and
  `test/verifica/dichiarazioni/c*.cpl`, one interpreter-rejected class per rule: `verify_test.sh`
  checks that `verify`'s first `class ... refuted` + `error:` equals the interpreter's stderr line, and
  that a `.pcd` written with errors is `verify: <x>.pcd has errors`, exit 2. The open gaps between
  `verify` and `./cpl2 -c` are listed, with examples and priorities, in the note `verify.cpl`
  (root; comments only). Manual: `docs/verify in cpl2.md` 3.2. Spec: `openspec/specs/contract-verifier`;
  the change is archived as `2026-12-20-verifica-dichiarazioni-classi`.
- **Solver**: per obligation a file `q<n>.smt2` in a `mkdtemp` directory (removed at the end): the
  unit's declarations and axioms, the path condition, `not ok`, `(check-sat)` and a `get-value` per
  input; `z3 -T:10`. `unsat` = proved; `sat` on an exact path = refuted, but when an obligation
  only knows when it surely fails (`cattivo`, e.g. an operand that may be a float) a second query on
  `cattivo` decides; else not proved. Nonlinear arithmetic (`*`, `div` of two variables) is left to
  the solver (no `set-logic`).
- **Adding a pcode**: give it a row in `effetto()` (stack effect) — then it is opaque and counts
  as a call, which is always sound — or model it in `passo()`. A pcode with no row stops the unit
  (`unsupported`).
- `VERIFY_UNITA=1 ./cpl2-verify x` lists the units with their head and tail on stderr (debug).

Tests: `test/verifica/<x>.cpl` + `<x>.ver` (stdout of `cpl2-verify --all`), not seen by `runtest`
(it does not recurse); `verify_test.sh` compiles every `.cpl` first (imported modules need their `.pcd`).
`controesempi.cpl` + `.out` runs every refuted case with its
counterexample values through the interpreter (`-c --jit`) and must fail at the obligation with
the matching message; `rifiutato.cpl`, `blocchi_modulo.cpl`, `classi_modulo.cpl`, `inferenza_valori.cpl`, `dichiarazioni_classi.cpl` and `moduli_import.cpl` check a module-level refutation
(`verify` exit 1). `verify_test.sh` does it all (`make && ./verify_test.sh`): it compiles each
`<x>.cpl` in a temporary directory, runs `./cpl2-verify --all <x>.pcd`, compares the stdout with
`<x>.ver`, checks the exit code, and runs `./cpl2 -c --jit controesempi.cpl` against
`controesempi.out`, and that `rifiutato.cpl` stops with `rifiutato:9: assert failed`; by hand, do
the same in a scratch copy of the directory. The counterexample values come from z3: the `.ver` files were made with 4.13.3, on 2026-12-13
regenerated with 4.8.12 (same outcomes, three values differ) and on 2026-12-19 regenerated again
with **4.13.3**, the version installed here: `aritmetica.ver`, `chiamate.ver`, `contratti.ver`
changed one counterexample value each, and the two of them in `controesempi.cpl`
(`aritmetica.quadrato`, `contratti.scambia`) were updated after running them through the
interpreter (same `controesempi.out`). Also on 2026-12-19, with the `pre of f` counterexample fix,
`chiamate.cpl` got `preDaIngresso(int! n)` at its end (`chiamate:67: pre of dividi refuted`,
`counterexample: n = 0`), run by `controesempi.cpl` as `prova(chiamate.preDaIngresso, 0)`; the two
`pre of` refutations already in the fixtures have no inputs, so no other `.ver` changed.
`verify_test.sh`: 41 passed, 0 failed (with `leggi.cpl`, `uguaglianza_istanze.cpl`,
`astratte_tipo.cpl`, `risultato_assegnato.cpl`, `invarianti.cpl` and `indici_multipli.cpl`, 2026-12-19;
`leggi_ipotesi.cpl`, 2026-12-20); 74 passed with `dichiarazioni_classi.cpl`, the 31 cases of
`dichiarazioni/` and the `PCODEEND` check (2026-12-20); 78 with the built-in tests and the signature
check (2026-12-20); 79 with `domini_builtin.cpl`, 80 with `unioni_alias_enum.cpl`, 81 with `cicli_errori.cpl`, 82 with `nomi_membri.cpl`, 83 with `indici_chiavi.cpl` (2026-12-20); 84 with `costanti_modulo.cpl`, 85 with `chiamate_metodi.cpl`, 88 with `aritmetica_generi.cpl`, `attributi_tipi.cpl`, `attributi_valori.cpl`, 89 with `stati_verify.cpl` (2026-12-21); 90 with `invarianti_classe.cpl`, 94 with `moduli.cpl`, `moduli_q.cpl`, `moduli_import.cpl` and its interpreter check, 95 with `contenitori_scritture.cpl`, 108 with `argomenti_nome.cpl` and the 12 cases of `argomenti/` (2026-12-22); 110 with `no_overflow.cpl` and its `--no-overflow` check, 111 with `astratte_chiamate.cpl`, 122 with `vincoli.cpl` and the 10 cases of `vincoli/`, 125 with `tipi_with.cpl`, `tipi_with_modulo.cpl` and its interpreter check, 128 with `native.cpl` and `native_riserva.cpl` (2026-12-23). The script hides `proved assuming ...` lines like `proved` ones in
its check without `--all`.
Another solver or version may print
others again: regenerate after checking.
Not done (the full list, with examples and priorities, is the note `verify.cpl`): class
`invariant`s of generic classes and other modules, `with` types inside unions and containers, strings and containers, generics, states, invariants
and attributes of other modules' classes, states of generic classes,
spread arguments (built-ins too), a built-in taken with `from` or held in a variable, the
UTF-8 validity and `file`/`File` errors of built-ins, removing proved checks from the `.pcd` (planned,
`verify` as an optimizer: `verify` rewrites a call whose `pre of f` and `type of x` are all
proved into `CALL <n> V`; today only the format exists, `V` runs as a plain `CALL` and `verify`
resolves it like one without flags, so a rewritten `.pcd` stays verifiable). Two things stand in
the way of the unchecked entry: the head of a body is
`STATE_PRE` (methods inside a `with`), then the `old` saves, then the `pre`s, so one second
entry point after the last `PRE` would also skip the `old` saves (idea: move them after the
`pre`s); and the state check of `STATE_PRE` (obligation `state of C.m`, change stati-verify) would
have to be proved too.

## Checking `--jit` on Windows

**Compiled for Windows on 2026-12-31, never run**: with the cross compilers of Debian (`x86_64-w64-mingw32-g++-posix` 16) all six programs link, and so do the libraries made by `--native` from the fixtures (the `-win32` variant compiles and links the interpreter too). Where this file says that the `_WIN32` branches were "never compiled", they now are. The
project owner ran `runtest` there on 2027-01-01: 159 fixtures passed (`socket_mod`, `term_mod`, the threads), then it hung in `thread_processi`, because `aspetta` in `sistema.cpp` held `theLuCanali` while waiting for a program (fixed, not yet run again on Windows); the rest is still untested. The commands are those below with that prefix (`...-gcc-posix`, `...-ar`), object by object to use several cores. `-static`: no MinGW DLL to bring along; `--stack`: 8 MB as on Linux (the default is 1-2 MB, threads included). **`windows.h` must not reach `interpreter.cpp`** (its `byte` clashes with `std::byte`):
`attesa.h` declares the few functions it needs, as `libreria.cpp` does.

Only the `--jit` code is meant to be portable; it is verified by hand on a Windows machine with
MinGW-w64, from the repository root (lemon is not needed, `cpl2.c` is committed):

```bat
gcc -O2 parser.c -o cpl2-comp.exe
gcc -O2 -DNOCRYPT -DNOUNCRYPT -Izlib -c zlib\*.c zlib\minizip\ioapi.c zlib\minizip\unzip.c zlib\minizip\zip.c
ar rcs zlib\libzcpl2.a *.o
g++ -std=c++17 -O2 -static -Wl,--stack,8388608 -Izlib interpreter.cpp rete.cpp archivio.cpp sistema.cpp terminale.cpp zlib\libzcpl2.a -o cpl2.exe -pthread -lws2_32
g++ -std=c++17 -O2 jit_test.cpp -o jit_test.exe
jit_test.exe cpl2-comp.exe
```

`runtest.c` builds with MinGW-w64 too (`gcc -O2 runtest.c -o runtest.exe`; 2026-12-21, it used to
fail on `sys/wait.h`): the platform parts are `_WIN32` branches in `creaDirectory`, `creaAppoggio`
(no `mkdtemp`: a random `runtest-xxxxxx` in `TEMP`/`TMP`), `esegui` (the command wrapped in an extra
pair of `"` for `cmd.exe`, `system` gives the exit code), `virgolette` (`"..."` with backslashes),
`compila`, `eseguiInterprete` (`cd /d ... && ... > ...`) and `eseguibile` (`F_OK`), with the binaries
`cpl2-comp.exe`/`cpl2.exe`. Only checked with `-D_WIN32 -fsyntax-only` and stub headers so far.

Then try: `cpl2.exe --jit fib` after editing `fib.cpl` (recompiles), again (no
compilation), `cpl2.exe --jit fib.cpl`, a program in a directory with spaces
(`cpl2.exe --jit "mia dir\fib"`, also with `\` as separator), a program importing a
modified module, and an interpreter copied alone into another directory (`jit: compiler not found: ...\cpl2-comp.exe`).

## Tests

`runtest` is the runner for the fixtures in `test/` (and for any other directory you point it at).
Every `.cpl` in the directory it scans is a test, in one of two forms:

- `<name>.cpl` + `<name>.out` is a **full test**: `runtest` compiles the `.cpl` with the `cpl2-comp`
  binary, runs the resulting p-code with the `cpl2` binary, captures the **standard output**
  of that single run and compares it with the `.out` **byte for byte** — no trimming, no whitespace
  tolerance, no normalisation. Identical output passes, anything else fails. On Windows, where stdout is in text mode, `annullaModoTesto` in `runtest.c` first turns each
  `\r\n` of the captured output back into the `\n` the program wrote (the `.out` is not touched). A `.cpl` that starts with `-- runtest: unix` (`os_mod`: `sh`, signals, messages of the
  system) is only compiled on Windows; `os_portatile` and `thread_processi` choose their commands by `os.PLATFORM_UNIX`. **A new fixture that launches programs must do one of the two.**
- **Runtime error cases live in the full test of their feature** (change errori-nei-test): at the
  end of `x.cpl`, under `-- errori a runtime (prima in x_err.cpl)`, one block per case — `try`, the
  failing statement, `? "NON FALLITO"`, `catch (error err)`, `? err.Line(), ": ", err.Message()`,
  `end` — so `runtest` checks message and line. `x_err.cpl` stays compile-only and keeps only what a
  `try` cannot take, verified by hand: declarations failing at runtime (`class`, `type`, `enum`,
  `import`/`from`: not allowed in a `try` body), compiler errors (in comments), and one uncaught
  case with the expected stderr line and exit 1. A new feature's error cases follow the same split.
- `<name>.cpl` with **no** `<name>.out` is a **compile-only test**: `runtest` compiles it with
  `cpl2-comp` and that is the whole test — it is never run through `cpl2`. Exit 0 from the
  compiler counts it as passed, anything else counts it as failed (named on stderr like any other
  failure). This is how a source whose pcodes aren't implemented yet (`simple_class.cpl`'s `class`,
  `simple_import.cpl`'s `import`) still gets checked.

Both forms are executed the same way otherwise: the source is copied to a temporary directory
first, so a compile-only test leaves no `.pcd` in the test directory either.

```sh
make && ./runtest              # run every test in test/  (the default directory)
./runtest tmp/prove            # run the tests of another directory (at most one, no recursion)
./runtest > /dev/null          # the report is on stderr, so the exit code still tells the truth
```

- The convention is the **only** definition of a test: a `.cpl` with a `.out` beside it is a full
  test, one without is a compile-only test, and an `.out` with no `.cpl` is reported by name and
  counts as a failure.
- Exit code: **0** when every test passed, **1** when at least one failed (or an orphan `.out` was
  found). Every failing test is named on stderr; a full test's differing lines are shown too.
- Nothing is written into the test directory: the `.pcd` and the captured output go to a temporary
  `mkdtemp()` directory — and a full test's interpreter **runs with that directory as its current
  directory** (`(cd '<tmp>' && '<cwd>/cpl2' --check --jit '<name>')`, change modulo-file),
  so files a program writes with a relative path end up there too — removed at the end of the run even when tests failed. Only the `.cpl` files
  are copied there: a pre-existing `.pcd` in `test/` is neither read nor touched — the p-code a test
  runs is the one `runtest` just compiled.
- **Imported modules are compiled by `--jit`** (change runtest-jit): full tests run with
  `./cpl2 --check --jit`, so a module without a `.pcd` in the temporary directory is
  compiled from its `.cpl` by `./cpl2-comp` at the first `import`, whatever its name and whether it
  has an `.out` or not; a module already compiled by its own test is not recompiled. A module that
  does not compile makes its importers fail (`run failed (code 1)`; the first shows the compiler's
  diagnostics, later ones `<x>.pcd has errors!`, since the compiler leaves a partial `.pcd`).
- **Kept p-code of earlier versions** (change parametri-valore): every `<dir>/pcd_vecchi/<x>.pcd`
  with an `<x>.out` beside is copied byte for byte to `<tmp>/pcd_vecchi` and run **without
  recompiling and without `--jit`** (`./cpl2 --typecheck <x>.pcd`), and its stdout compared
  with `<x>.out`; a `.pcd` without `.out` fails. These run after the full tests and are reported as
  `pcd_vecchi/<x>`. The `<x>.cpl` beside is documentation only: never compile it into that `.pcd`
  again — the point is that it was written by an earlier compiler. The first one is
  `test/pcd_vecchi/generici_0_0_2.pcd` (generics, written before change parametri-valore); then
  `const_0_0_2.pcd` (the shallow const of 0.0.2, written before change const-profondo),
  `write_0_0_3.pcd` (`Write` without the newline).
- Full tests run before compile-only ones, each group in name order, so two consecutive runs report
  the same outcome. Tests run in normal mode, never with `--bench`, so a nanobench table never
  enters the comparison.
- Full tests always run with **type checking on**: the command is `./cpl2 --check
  --jit`, the only options `runtest` passes (no `--bench`, no `--gc`), and there is no switch to turn the
  check off. An assignment the check rejects aborts the program with a non-zero exit, so the test fails
  as `run failed (code N)` before any comparison — which is why the rejection cases are wrapped in
  `try`/`catch` (see above): under `runtest` they are verified with the check on. `--check` also turns on `--laws` (change
  leggi-e-test), which runs the fixture's `test` statements: a failing one makes the interpreter exit 1, so
  the fixture fails as `run failed (code 1)`; the `test: ...` summary line goes to stderr and shows up
  in the report (only for fixtures that have a `test`). Failing `test`s live in compile-only fixtures
  (`test/leggi_falliti.cpl`), with the expected stderr in a comment.

**`--test`/`-t` is not this suite.** The interpreter's `--test` branch runs a fixed sequence of
interpreter self-checks (`test_cc_translation()`) and measures inside nanobench; it reads no
directory and compares nothing with a `.out`. Keeping the two systems distinct is deliberate (design
D7); merging them is a separate change. It runs `cnt10000000.pcd` and `fib.pcd` from the current
directory (once each, then measured) and the C++ equivalents, and its exit code is **0** when every
p-code loaded, **1** when one could not be loaded (reported, the sequence goes on) or a runtime error
occurred (reported once as `<module>:<line>: <message>` by the same `try` as a normal run; the
sequence stops). It used to exit 255 (`rc` was never set) and abort on a runtime error.

Verification of the **expected p-code block written inside a source file** stays manual, and it is
what `AGENTS.md` describes with `./cpl2-asm < x.pcd`: several fixtures in `test/` embed their expected
p-code as a comment block inside the same file (`test/simple_class.cpl` is the clearest example).
`runtest` executes programs and compares output; it does not read those comments. `test_expr.txt` is
a scratchpad of cpl2 snippets by feature plus a commented-out C++ reference block; it is not in
`test/`, so `runtest` never sees it.

## OpenSpec

Specs live in `openspec/specs/<capability>/spec.md`, changes in `openspec/changes/<name>` until they
are archived (`openspec archive <name> --yes`, which merges the deltas into the specs and moves the
change to `openspec/changes/archive/<date>-<name>`); archive only when the project owner asks. Since
2026-12-19 every spec passes `openspec validate --specs --strict` (90 of 90 since serializzazione): keep it so. The usual
failure is a warning, a requirement whose text (between `### Requirement:` and its first `####
Scenario:`) is over 500 characters: split it into requirements that each state one behaviour, each
with at least one scenario, rather than cutting content. Check a change with `openspec validate <name>
--strict` before archiving it, and the specs again afterwards: a `## MODIFIED Requirements` delta
replaces the whole requirement, so the merged text can pass in the change and fail in the spec (it
happened with `generic-syntax` in indici-multipli: split there into two requirements). A delta that
changes a requirement must also reflect behaviour the requirement already states (indici-multipli
had to modify "Argomenti letterali di un generico istanziato", which forbade computed arguments in
an expression too): grep the specs for the old rule before writing the delta. Archiving a change
that **creates** a capability writes a placeholder `## Purpose` (`TBD - created by archiving change
...`), which `--strict` rejects: write the purpose in the new `openspec/specs/<cap>/spec.md` right
after archiving (done for `math-module`). Since 2026-12-20 the suite is 90 specs.

## Git hygiene

- `.gitignore` leaves out the built programs, `cpl2.out`, `.pcd` (except `test/pcd_vecchi/`), and in the root and `docs/native/` the
  libraries and the C++ generated by `--native`; **a new binary in the Makefile must be added there**. `test/native_v<n>/` is not ignored:
  its generated files are fixtures. Seven `.pcd` tracked before the rule stay tracked. The project owner's own programs in the root and
  `tmp/` still show as untracked. Never `git add -A` — add sources explicitly.
- `test/` holds three tracked files with `[conflicted]` in the name (`funzioni_pure [conflicted].cpl`
  and `.out`, `funzioni_pure_err [conflicted].cpl`, 2026-12-13): copies left by a sync conflict, run
  by `runtest` like any test. Up to the project owner to remove them.
- The compiler drops each `.pcd` next to its source, so compiling a fixture also litters `test/`
  (`test/simple_class.pcd`, ...). Still build output — don't commit it.
- `tmp/` holds scratch copies of `gc.cpp`/`interpreter.cpp`. Ignore it.
- Work happens on the branch `with_GC` (checked out); `main` is the main branch. Commits are made
  by the project owner: never commit, and don't offer to.
