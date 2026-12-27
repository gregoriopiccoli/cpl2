# module-search Specification

## Purpose
Dove interprete, `verify` ed `elaborate` cercano i moduli importati: la cartella di chi importa, le cartelle di `--path`, `lib/` accanto all'eseguibile; e come trovano i programmi che stanno accanto a loro.

## Requirements

### Requirement: L'ordine di ricerca

Un modulo non nativo che non e' nella cartella di chi lo importa SHALL essere cercato nelle cartelle di `--path`, nell'ordine in cui sono scritte, e poi nella cartella `lib` accanto all'eseguibile dell'interprete. Vale il primo trovato.

#### Scenario: nella libreria
- **WHEN** accanto al programma non c'e' `tui`, `lib/tui.pcd` esiste e il programma esegue `import tui`
- **THEN** si carica `lib/tui.pcd`

#### Scenario: il programma prima della libreria
- **WHEN** `tui.pcd` c'e' accanto al programma e in `lib/`
- **THEN** si carica quello accanto al programma

#### Scenario: --path prima della libreria
- **WHEN** `tui.pcd` c'e' in `a/`, in `b/` e in `lib/`, e l'interprete e' lanciato con `--path b --path a`
- **THEN** si carica `b/tui.pcd`

#### Scenario: un import dentro la libreria
- **WHEN** `lib/tui` esegue `import util`, e `util` c'e' in `lib/` e accanto al programma
- **THEN** si carica `lib/util.pcd`

### Requirement: Una cartella con il solo sorgente

La ricerca SHALL fermarsi alla prima cartella che contiene il `.pcd` o il `.cpl` del modulo, anche se poi il modulo non si carica.

#### Scenario: modulo non compilato
- **WHEN** accanto al programma c'e' `tui.cpl` senza `tui.pcd`, `lib/tui.pcd` esiste e il programma esegue `import tui` senza `--jit`
- **THEN** l'errore a runtime e' `import failed: tui`, e la libreria non si carica

### Requirement: Un modulo che non c'e'

Quando il modulo non c'e' in nessuna cartella il messaggio su stderr SHALL nominare tutte quelle provate, prima di `import failed: <nome>`.

#### Scenario: due cartelle
- **WHEN** il programma `p/main` esegue `import manca`, che non c'e', e `/opt/cpl2/lib` esiste
- **THEN** stderr contiene `p/manca.pcd`, `/opt/cpl2/lib/manca.pcd` e `import failed: manca`

### Requirement: Opzione --path

`interpreter`, `verify` ed `elaborate` SHALL accettare `--path <cartella>` e `-p <cartella>`, anche piu' volte. Un percorso relativo SHALL partire dalla cartella corrente all'avvio.

#### Scenario: dopo os.Cd
- **WHEN** l'interprete e' lanciato con `-p comuni`, e il programma esegue `os.Cd("altrove")` e poi importa un modulo che chiede `comuni/x`
- **THEN** si carica `comuni/x.pcd` della cartella di partenza

#### Scenario: opzione dopo il programma
- **WHEN** si esegue `interpreter prog -p comuni`
- **THEN** `-p` e `comuni` sono argomenti del programma

### Requirement: Una cartella di --path che non esiste

Una cartella di `--path` che non esiste SHALL dare `path not found: <cartella>` su stderr, senza eseguire niente, con codice d'uscita 1 per `interpreter` e 2 per `verify` ed `elaborate`.

#### Scenario: errore di battitura
- **WHEN** si esegue `interpreter --path comuin prog` e `comuin` non esiste
- **THEN** stderr contiene `path not found: comuin`, il programma non parte e il codice e' 1

### Requirement: La cartella dell'interprete

La cartella `lib` e gli altri programmi di cpl2 SHALL essere cercati accanto all'eseguibile vero, anche quando e' lanciato dal `PATH` o attraverso un collegamento simbolico. Se `lib` non c'e' SHALL non essere un errore.

#### Scenario: dal PATH
- **WHEN** `/opt/cpl2` e' nel `PATH`, contiene `interpreter` e `lib/tui.pcd`, e da un'altra cartella si esegue `interpreter prog` con `import tui`
- **THEN** si carica `/opt/cpl2/lib/tui.pcd`

#### Scenario: da un collegamento
- **WHEN** `~/bin/interpreter` e' un collegamento a `/opt/cpl2/interpreter`
- **THEN** la libreria e' `/opt/cpl2/lib`

### Requirement: Due file con lo stesso nome completo

Un modulo da caricare con il nome completo di uno gia' caricato da un file diverso SHALL essere un errore a runtime che nomina i due file.

#### Scenario: programma e libreria
- **WHEN** il programma in `p/` importa il suo `tui`, e poi `geo.forma`, che esegue `import tui` e non ha `tui` accanto, mentre `/opt/cpl2/lib/tui.pcd` esiste
- **THEN** l'errore a runtime e' `module tui is already loaded from p/tui.pcd, cannot load /opt/cpl2/lib/tui.pcd`

### Requirement: Un file e' un modulo solo

Lo stesso file raggiunto da cartelle di ricerca diverse SHALL essere caricato ed eseguito una volta, con il nome completo del primo caricamento.

#### Scenario: cartelle una dentro l'altra
- **WHEN** l'interprete e' lanciato con `-p a -p a/b`, e il programma importa `b.x` e poi `x`, che sono lo stesso file `a/b/x.pcd`
- **THEN** il codice di `x` gira una volta, e i due simboli sono lo stesso modulo
