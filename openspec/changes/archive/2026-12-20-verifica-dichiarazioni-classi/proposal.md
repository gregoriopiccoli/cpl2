# Proposta: verify controlla le dichiarazioni di classe

## Why

L'interprete controlla una classe quando ne esegue la dichiarazione (a `ENDCLASS`), sempre, anche
senza `-c`: nomi bloccati, attributi gia' definiti in una base, forma dei metodi speciali e degli
accessori, ridefinizioni di metodi puri o dentro un `with`, conformita'. `verify` non ha un obbligo
per questi errori e li tace: in `c3.cpl` la classe `cattura` ha un attributo `kkk` che cattura il
`kkk` del modulo usato da un metodo della base (`class c3.cattura: name 'kkk' is blocked by class
c3.beta`), l'interprete si ferma e `verify` non dice niente. L'obiettivo del proprietario e' che
`verify` faccia tutti i controlli che fa l'interprete; questo e' il primo passo, e `verify.cpl`
elenca il resto.

## What Changes

- **Correzione:** `verify` accettava un `.pcd` che il compilatore aveva scritto con errori
  (`PCODEEND <n>` con `n` > 0) e lo verificava come se fosse buono: in `t.cpl` una func `pure` che
  legge una variabile del modulo non compila, ma `verify t` diceva `1 proved`. Ora lo rifiuta con
  `verify: t.pcd has errors`, come l'interprete.

- Un obbligo nuovo per ogni classe del modulo, `class <Nome>`, sulla riga della fine della
  dichiarazione (la riga dell'errore dell'interprete): **refuted** quando una regola di
  dichiarazione e' violata, con una riga `  error: <messaggio dell'interprete>`; **proved** quando
  tutte valgono; **not proved** quando la gerarchia non e' tutta nota (una base o un'interfaccia di
  un altro modulo, o generica) e la violazione non e' certa.
- Le regole controllate: nomi bloccati; attributo gia' definito in una base, metodo ridefinito come
  attributo, attributo o metodo ereditato da due basi; ridefinizione non pura di un metodo puro e
  ridefinizione di un metodo dentro un `with`; forma di `Init`, `Slice`, `Storeslice`, `Multislice`,
  `Multistoreslice`, `Eq`, `Clone` e metodi speciali generici; forma degli accessori `get_x`/`set_x`,
  accessore che e' anche un membro; conformita' a un'interfaccia (`<I>`); metodi generici ridefiniti
  (generico da una parte sola, numero di parametri di tipo, parametri valore).
- Come gli altri errori certi, la violazione non ferma la verifica del resto del modulo.
- Nuovo file di nota `verify.cpl`: l'elenco di tutto quello che `verify` non fa ancora rispetto
  all'interprete (`-c` compreso), con esempi controllati e una priorita'.

## Capabilities

### New Capabilities

(nessuna)

### Modified Capabilities

- `contract-verifier`: il rifiuto di un p-code con errori di compilazione; l'obbligo `class <Nome>` sulle dichiarazioni di classe, la riga `error:` del
  rapporto per un obbligo confutato senza controesempio.

## Impact

- `verify.cpp`: una tabella dei membri di ogni classe del modulo (letta dal corpo della classe nel
  p-code), le regole, l'obbligo nell'unita' del modulo; `classiModulo` distingue basi e interfacce.
- I `.ver` di `test/verifica/` con classi cambiano (righe `class C proved` con `--all`); un test
  nuovo per ogni regola, con le confutazioni a livello di modulo controllate come `classi_modulo.cpl`.
- Nessun cambiamento dell'interprete, del compilatore o del p-code.
- Manuale `docs/verify in cpl2.md` (gli obblighi, il rapporto, cosa non c'e' ancora).
