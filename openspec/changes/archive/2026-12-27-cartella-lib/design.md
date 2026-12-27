# Design

## Context
Verificato il 2026-12-27 con l'interprete di oggi:

- `p/geo/forma.cpl` con `import comune`, e `comune` in `p/`: `import failed: comune`. Gli import scendono soltanto.
- L'interprete lanciato dal `PATH`, o da un collegamento simbolico in un'altra cartella: `jit: compiler not found: <cartella corrente>/compiler`, anche se `compiler` e' accanto al vero eseguibile. `jitCompilatore` guarda `argv[0]`. `param.RunningProgram()` invece trova l'eseguibile vero (`rete::eseguibile`).

Un modulo ha un nome completo, il percorso dalla cartella del programma: e' la chiave della cache, il nome nei messaggi e quello che `Save` scrive nei file.

## Decisioni
D2, D5 e D9 confermate dal proprietario il 2026-12-27; i nomi con il trattino (D9) sono una change a parte, dopo questa.

### D1. L'ordine
1. i moduli nativi (`math`, `os`...), come oggi;
2. la cartella del modulo che contiene l'`import`, come oggi;
3. le cartelle di `--path`, nell'ordine in cui sono scritte;
4. `lib/` accanto all'eseguibile dell'interprete, se c'e'.

Il programma viene prima della libreria: aggiungere un modulo a `lib/` non cambia un programma che gia' funziona. La cartella del programma principale non e' fra quelle cercate da un modulo in una sottocartella: resta l'errore di oggi.

Un modulo della libreria cerca per primo accanto a se': `lib/tui` che importa `util` trova `lib/util`, non quello del programma.

### D2. Quando una cartella ha il modulo
Quando contiene il `.pcd` **o** il `.cpl`. La ricerca si ferma li', anche se poi il modulo non si carica. Con il solo `.cpl` e senza `--jit` si ha quindi l'errore di oggi: passare oltre userebbe in silenzio la libreria al posto di un modulo che ci si e' scordati di compilare.

Conta il file, non la cartella: se il programma ha `tui/` senza `tui/lista`, `import tui.lista` prosegue.

### D3. L'opzione
`--path <cartella>`, corta `-p`, una cartella per volta: `interpreter -p ../comuni -p /opt/ditta prog`. Un elenco in un valore solo vorrebbe un separatore, che su Windows non puo' essere `:`.

- Un percorso relativo parte dalla cartella corrente all'avvio, anche dopo `os.Cd`.
- Una cartella che non c'e' ferma tutto prima di eseguire: `path not found: ../comuni`, codice 1 (2 in `verify` ed `elaborate`). Un errore di battitura darebbe altrimenti un `import failed` lontano dalla causa.
- Va prima del programma, come le altre: quello che segue e' del programma.
- `cli.c` oggi tiene un valore solo per opzione. Serve un tipo in piu' (`CLI_LISTA`), con l'array del chiamante: `cli.c` continua a non allocare.

### D4. Il nome completo
Il percorso dalla cartella in cui la ricerca lo ha trovato: `lib/tui.pcd` e' `tui`, `lib/tui/lista.pcd` e' `tui.lista`, anche per `lib/tui.cpl` che importa `tui.lista` o per `lib/tui/campo.cpl` che importa `lista`.

Scartato un nome con un prefisso (`lib.tui`): si confonde con una cartella `lib/` del programma, che oggi e' permessa, e spostare un modulo nella libreria renderebbe illeggibili i file scritti con `Save`.

### D5. Due file con lo stesso nome
Puo' succedere: il programma ha un suo `tui`, e `geo/forma` importa `tui` che accanto a se' non c'e' e arriva da `lib/`. Il secondo che si carica e' l'errore `module tui is already loaded from p/tui.pcd, cannot load /opt/cpl2/lib/tui.pcd`. Due moduli diversi con un nome solo renderebbero ambigui i messaggi e i file di `Save`; dare a `geo/forma` quello del programma le darebbe un modulo che non conosce.

Lo stesso **file** raggiunto da due strade e' invece un modulo solo, con il nome della prima. Serve quando il programma eseguito sta dentro `lib/` o due `--path` si contengono.

### D6. Dove sta l'eseguibile
L'eseguibile vero, seguendo i collegamenti (`rete::eseguibile`), non `argv[0]`. Vale per `lib/` e per tutti i programmi che stanno insieme: `compiler` per `--jit` e `-i`; `compiler`, `verify` e `interpreter` per `elaborate`. Un solo posto nel codice, `ricerca.cpp`, sa come si chiamano e dove sono.

Cambia una cosa: chi oggi tiene in una cartella un collegamento a `interpreter` e un **altro** `compiler` usera' quello accanto all'interprete vero.

### D7. Tutti con la stessa regola
`ricerca.cpp` contiene la funzione che va dal nome al file. La usano:

- `import` e `from` nell'interprete;
- `Retrieve`: il nome nel file e' completo, si cerca dalla cartella del programma e poi nelle altre. Un'istanza di `tui.Lista` si rilegge anche se il programma non ha importato `tui`;
- `verify`: legge i moduli della libreria come gli altri importati, senza verificarli;
- `elaborate`: non copia i moduli di `--path` e di `lib/` nella cartella temporanea, passa `--path` a `verify` e all'interprete. Li legge pero' tutti per sapere se usano `file`, `socket`, `os`...: altrimenti eseguirebbe senza `--run` un programma che tocca i file attraverso la libreria.

La libreria nativa di un modulo (`.so`, `.dll`) continua a stare accanto al suo `.pcd`.

### D8. `module local`
Un modulo interno di `lib/` si importa solo dalla sua cartella e dalla sua facciata. Oggi si confrontano i nomi, e un programma nella sua cartella e un modulo in cima a `lib/` hanno tutti e due la cartella "vuota": bisogna confrontare le cartelle vere. Per un modulo in cima a `lib/` il messaggio nomina la cartella: `module base is local to /opt/cpl2/lib`.

### D9. I nomi dei programmi: una change a parte
`compiler`, `interpreter`, `verify` in un `PATH` sono troppo generici: sono d'accordo a cambiarli, prima di distribuire cpl2. Non qui, perche' `interpreter` compare in circa 80 file fra prove, manuali e script, e nasconderebbe le modifiche alla ricerca.

Proposta per quella change:

| oggi | nuovo |
|---|---|
| `interpreter` | `cpl2` |
| `compiler` | `cpl2-comp` |
| `verify` | `cpl2-verify` |
| `elaborate` | `cpl2-elaborate` |
| `asm` | `cpl2-asm` |

- `cpl2` da solo per il programma che si usa piu' spesso: `cpl2 prog`.
- Il trattino al posto del punto: su Windows quello che segue l'ultimo punto e' l'estensione, e `cpl2.interp` senza `.exe` non si puo' lanciare. Con `.exe` funzionerebbe, ma e' facile sbagliare.

Dopo D6 i nomi stanno in un punto solo del codice, quindi conviene fare prima questa change.

## Rischi
- **`--jit` con una libreria in sola lettura.** Se in `lib/` un `.cpl` e' piu' recente del suo `.pcd`, `--jit` prova a ricompilarlo e l'errore e' quello del compilatore. La libreria va distribuita con i `.pcd` aggiornati.
- **Un modulo che manca** si cerca in piu' cartelle: il messaggio le elenca, se no non si capisce dove metterlo.
- **Costo**: qualche controllo di esistenza per ogni modulo non accanto a chi lo importa. Niente a regime, da misurare con callgrind.
- `_WIN32`: da provare su Windows, come il resto.
