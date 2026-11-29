# Proposta

## Perché

Un metodo che legge un nome di modulo (`limite`) lo cerca a runtime per nome partendo
dall'istanza: se una classe derivata dichiara un membro con lo stesso nome, il metodo della
base legge il membro invece della variabile di modulo. È la cattura accidentale della
sezione 1 di `purelexical.cpl`, silenziosa in entrambe le direzioni (2.1 la derivata
riusa il nome, 2.2 la base acquisisce un membro con un nome che la derivata usa come nome
di modulo). La sezione 17 la elimina con i **nomi bloccati**: ogni classe porta con sé i
nomi di modulo che i suoi metodi usano, e nessuna classe della gerarchia può avere un
membro con uno di quei nomi. Con i frame posizionali e `LOAD_MODULE` ormai in piedi, è il
passo che rende le due letture (dinamica e lessicale) indistinguibili nei programmi
accettati.

## Cosa cambia

- Il compilatore raccoglie, per ogni classe, i nomi nudi letti o assegnati nei suoi metodi
  che non sono locali del metodo, non sono membri propri della classe e sono dichiarati
  dal modulo (anche più avanti nel sorgente: `var`, func/proc, class, simboli di
  `import`). I builtin non dichiarati dal modulo non sono bloccati (17.3).
- Nuovo p-code **`CLASSUSE <nome> <nome> ...`** (122), emesso subito prima di `ENDCLASS`
  quando l'elenco non è vuoto; una classe che non usa nomi di modulo produce il p-code di
  oggi, byte per byte.
- `classObj` ha una **tabella dei nomi bloccati** (nome internato -> classe che lo
  blocca), riempita da `CLASSUSE` e, a `ENDCLASS`, estesa con quelle di tutte le classi
  base (accumulo scendendo, unione con l'ereditarietà multipla).
- A `ENDCLASS`, dopo l'espansione delle basi, la creazione della classe fallisce
  (messaggio su stdout + `domain_error`, come gli altri errori di classe) se un nome
  bloccato è un membro della classe, proprio o ereditato. Copre le due direzioni: la
  derivata dichiara un nome bloccato da un antenato; la derivata usa come nome di modulo
  un nome che un antenato ha come membro.
- **BREAKING** (solo in teoria): un programma che oggi gira con una cattura viene
  rifiutato alla creazione della classe. I `.pcd` vecchi non contengono `CLASSUSE`,
  quindi le loro classi non bloccano nulla.

Fuori da questo change: la prenotazione esplicita (17.5, sintassi ancora da decidere), il
blocco dei membri `local` di classe (17.2 c), metodo e riga del primo uso nel messaggio,
il controllo a compile time sull'interfaccia della base (sezione 14).

## Capacità

### Nuove capacità
- `class-blocked-names`: tabella dei nomi di modulo usati dai metodi di una classe, il
  p-code che la trasporta e il controllo alla creazione della classe che vieta a tutta la
  gerarchia di avere membri con quei nomi.

### Capacità modificate
Nessuna.

## Impatto

- `parser.c`: lo scope di classe registra i membri e i nomi usati nei metodi; a fine
  sorgente il compilatore filtra gli elenchi con lo scope del modulo e inserisce i
  `CLASSUSE` nel buffer (`emit_rotate`).
- `pcodes.h`/`pcodes.c`: `P_CLASSUSE` 122, `MAX_PCODE` 122 (ricompilare `asm`).
- `interpreter.cpp`: `pcodeClassUse`, tabella `bloccati` in `classObj` (con `trace`),
  controllo in `pcodeEndClass`.
- Test nuovi in `test/`; `AGENTS.md` (Wiring, conteggio dei p-code implementati).
- Nessun impatto sulle prestazioni delle chiamate: il lavoro è alla creazione delle classi.
