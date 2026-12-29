# Disegno

- **D1. La sintassi.** `cmd ::= NATIVE ID STR_CONST ...`: `native` e' gia' riservata, `link` e' contestuale come `auto` (un altro nome e' un errore) e resta libera altrove. Con lemon
  la regola non da' conflitti. Solo a livello di modulo, in qualunque punto; mai nella sessione interattiva ne' in un `builtin module`.
  Lo scanner tratta `native` come fine di una firma (`abstractIstr`, `nativeIstr`, `bloccoIstr`): all'inizio di un'istruzione non deve farlo.
- **D2. Non nella firma.** La libreria e' del modulo, non di una func: `x.cpp` e' uno solo, e il comando di collegamento anche.
- **D3. Solo il nome di `-l`.** Vuole il pacchetto di sviluppo (`libsqlite3-dev`): e' ragionevole per chi compila la libreria (deciso dal proprietario del progetto, 2026-12-29).
  Il nome del file esatto (`-l:libsqlite3.so.0`) varrebbe solo su Linux: chi lo vuole usa `CPL2_CXXFLAGS`.
- **D4. Caratteri ammessi.** Lettere, cifre, `_`, `+`, `-`, `.`, e non `-` all'inizio: il nome finisce in un comando della shell, e compilare un sorgente altrui non deve
  poter eseguire altro. Niente percorsi e niente opzioni libere: per quelle c'e' `CPL2_CXXFLAGS`, che sceglie chi compila.
- **D5. L'ordine.** Dopo i sorgenti e dopo `CPL2_CXXFLAGS`, nell'ordine del testo, ogni nome una volta: una libreria statica messa in `CPL2_CXXFLAGS` puo' averne bisogno.
- **D6. Solo `--build`.** Senza `--build` la riga e' controllata e poi ignorata. Non entra nel p-code ne' nelle impronte: cambiarla non rende vecchia una libreria. Il comando mostrato
  da `C++ compilation failed` la contiene gia'.
- **D7. Nessun ripiego automatico.** Se `-lsqlite3` manca non si cercano altri nomi: l'errore del linker e' chiaro, e una libreria scelta da sola potrebbe essere quella sbagliata.

- **D8. Windows.** La stessa riga: MinGW cerca `sqlite3` con le sue regole. `--build` li' compila con `-static`, quindi serve la libreria statica (`libsqlite3.a`), che finisce dentro la
  `.dll`; con la sola `sqlite3.dll` si prova `CPL2_CXXFLAGS=-Wl,-Bdynamic`, che viene prima (D5). Mai provato: compito a parte.

Fuori: altri sorgenti C++ oltre a `x.cpp`, cartelle e `rpath` nel sorgente, `pkg-config`, scaricare librerie.
