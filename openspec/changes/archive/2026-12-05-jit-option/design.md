# Design

## Context

Vedi `proposal.md`. Dopo `fix-main-path-derivation` ogni p-code passa da un solo punto:

```
main ── pcodePathFor(arg) ──► runModule(fn) ──► sys::caricaModulo(nome, fn)
import q1 ──► sys::loadModule("q1") ── cache / nativo ──► caricaModulo("q1", dir/q1.pcd)
                                                            └─ prg->loadPcd(path)
```

`benchPcd` ripete `runModule` + `unloadModules` a ogni iterazione. Le opzioni stanno in
`tabOpzioni` (`cliOpzione`, `corto=0` = nessuna forma corta). Il compilatore, con un file come
argomento, scrive `<stem>.pcd` accanto al sorgente, nulla su stdout, la diagnostica su stderr con
il prefisso del file, ed esce con il numero di errori. Il progetto oggi non compila su Windows; si
rende portabile solo il codice di `--jit`.

## Goals / Non-Goals

**Goals:**
- Un solo punto di controllo per programma principale e moduli.
- Codice di `--jit` senza dipendenze dall'interprete, verificabile da solo su Linux e, con il
  cross-compilatore MinGW, per Windows.

**Non-Goals:**
- Portare su Windows il resto dell'interprete (`pcodePathFor`/`modulePathFor` cercano solo `/`,
  `localtime_r` nel modulo `time`, `runtest` POSIX).
- Scrittura atomica del `.pcd`, ricontrollo di un modulo già caricato.

## Decisions

### D1. `jit.cpp`: funzioni pure, incluse come `cli.c`

```cpp
// il percorso del p-code del programma principale con --jit: .cpl -> .pcd, senza estensione + .pcd
std::filesystem::path jitPercorsoProgramma(const std::string& arg);
// esito della preparazione di un .pcd
enum class jitEsito { pronto, compilato, mancano, senzaCompilatore, compilazioneFallita };
// sorgente = pcd con estensione .cpl; compila se serve; non stampa niente
jitEsito jitPrepara(const std::filesystem::path& pcd, const std::filesystem::path& compilatore);
// l'eseguibile del compilatore accanto a quello dell'interprete
std::filesystem::path jitCompilatore(const char* argv0);
```

`jitPrepara` decide soltanto, i messaggi li scrive il chiamante: così `jit_test.cpp` verifica le
decisioni con file veri in una directory temporanea e un "compilatore" finto (uno script, o
l'eseguibile reale). Solo `.pcd` ha un sorgente: un p-code con un'altra estensione è `pronto`.

### D2. Date e file con `std::filesystem`

`exists` e `last_write_time` (C++17), confronto **stretto** fra i due `file_time_type`: date
uguali non ricompilano. Su Linux la risoluzione è al nanosecondo, su Windows a 100 ns. Il
percorso del sorgente è `pcd` con `replace_extension(".cpl")`, quindi `\` e `/` valgono entrambi
su Windows. Gli errori di filesystem (`error_code`) contano come "il file non c'è".

### D3. Trovare e lanciare il compilatore: libreria standard dove possibile

Regola: si usa la libreria standard C++ per tutto quello che offre; un ramo `_WIN32` resta solo
dove lo standard non dà una risposta uguale sulle due piattaforme. Il codice va ricompilato con
MinGW-w64 su Windows, dove lo verifica l'utente.

| Operazione | Come | Specifico della piattaforma |
|---|---|---|
| esistenza, date, percorsi | `std::filesystem` | niente |
| directory dell'interprete | `argv[0]` passato da `main`, reso assoluto con `std::filesystem::absolute`, poi `parent_path()` | solo il nome: `compiler` / `compiler.exe` |
| lancio e attesa | `std::system(comando)` | la quotatura del comando e la lettura del codice d'uscita |

Lo standard non ha una funzione per il percorso dell'eseguibile corrente: `argv[0]` basta quando
l'interprete si lancia con un percorso (`./interpreter`, `bin/interpreter`, `C:\cpl2\interpreter`),
che è l'uso di questo progetto. Se `argv[0]` non ha una directory (interprete trovato nel `PATH`)
il compilatore si cerca nella directory corrente, e se non c'è vale il messaggio
`jit: compilatore non trovato`. Alternativa scartata: `readlink("/proc/self/exe")` /
`GetModuleFileNameW` (funziona anche dal `PATH`, ma è codice di sistema su entrambe le
piattaforme).

`std::system` passa per la shell (`sh -c` su Linux, `cmd.exe /c` su Windows), quindi:
- **quotatura:** su Linux ogni argomento fra apici singoli, con `'` scritto `'\''`; su Windows fra
  virgolette doppie (un `"` non può comparire in un nome di file Windows), e l'intero comando
  racchiuso in un'ulteriore coppia di virgolette, perché `cmd.exe /c` toglie la prima e l'ultima
  quando la riga comincia con una virgoletta;
- **codice d'uscita:** su Linux il valore di `std::system` è uno stato di `waitpid`, da leggere con
  `WIFEXITED`/`WEXITSTATUS` (`<sys/wait.h>`); su Windows è direttamente il codice d'uscita.

Il compilatore riceve un solo argomento, il percorso del sorgente; stdout e stderr sono quelli
dell'interprete, così la diagnostica arriva all'utente senza passaggi.

Alternativa scartata: `posix_spawn` + `waitpid` / `_wspawnv`, senza shell e senza quotatura di
shell, ma con due implementazioni di sistema invece di una funzione standard.

### D4. Il punto di controllo e la verifica una volta sola

In `sys::caricaModulo(name, path)`, prima di `loadPcd`, se `--jit` è attivo e `path` non è in
`sys::jitVerificati` (un `unordered_set<string>` che `unloadModules` non svuota): lo aggiunge,
chiama `jitPrepara` e, per ogni esito diverso da `pronto`/`compilato`, scrive il messaggio e
restituisce `nullptr` (come un `.pcd` che non si carica). `main`, con `--jit`, sostituisce
`pcodePathFor(arg)` con `jitPercorsoProgramma(arg)` e, prima di `benchPcd`, chiama la stessa
preparazione sul programma principale: la compilazione non entra nella misura e le iterazioni
trovano il percorso già verificato. I moduli nativi non arrivano a `caricaModulo`.

### D5. Messaggi

- `mancano`: `cannot open p-code file: <pcd> (ne' <cpl>)`;
- `senzaCompilatore`: `jit: compilatore non trovato: <percorso>`;
- `compilazioneFallita`: `jit: compilazione di <cpl> fallita`.

Per un `import` segue, come oggi, l'eccezione `import failed: <nome>` riportata da `main`.

## Risks / Trade-offs

- [Il `.pcd` lasciato a metà da una compilazione fallita è più recente del `.cpl`: al giro dopo
  non si ricompila e `loadPcd` dice `has errors`] → coerente: il sorgente è lo stesso e darebbe
  gli stessi errori; basta correggerlo per ricompilare.
- [Date nel futuro o orologi sfasati su filesystem di rete] → si confrontano solo le due date
  dello stesso filesystem; nessuna gestione speciale.
- [La parte Windows non si può eseguire qui] → la verifica la fa l'utente su una macchina Windows
  con MinGW-w64: ricompilare interprete, compilatore e `jit_test.cpp` ed eseguire gli scenari.
  Qui si controlla solo che i rami `_WIN32` siano scritti e isolati.
- [`std::system` riceve una stringa `char`: su Windows un percorso con caratteri fuori dalla code
  page ANSI può non arrivare intatto al compilatore] → limite noto; i percorsi ASCII, con spazi
  compresi, funzionano.
- [Con `argv[0]` senza directory il compilatore si cerca nella directory corrente] → l'uso tipico
  è `./interpreter`; documentato.
