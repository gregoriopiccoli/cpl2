# Design: il modulo nativo `file`

## Context

- Un modulo nativo e' `NATIVE_MODULE(m)` ... `END_NATIVE_MODULE`: ogni `BUILTIN_FUNC`/`BUILTIN_PROC`
  registra in `moduliNativi()[m]` una coppia nome -> fabbrica (`obj* (*)()`), chiamata al primo
  `import`, che riempie un `nativeModuleObj`. Il registro accetta qualunque `obj`, non solo funzioni.
- I metodi di un tipo built-in sono `NATIVE_METHODS(t)` ... `END_NATIVE_METHODS` in `metodiNativi()[t]`;
  il valore li raggiunge con `load` -> `caricaNativo(t, ...)`, `store` -> `assegnaNativo`, e
  `nomeTipoMetodi()` per `Dict`. Il ricevente si legge con `BI_SELF_<t>`; un tipo di ritorno con
  `BI_RIT_<t>`.
- Un tipo e' un `obj` che implementa `tipo` (`genere`, `contieneValore`, `accettaSottotipo`); i valori
  rispondono `tipoDi()`. `baseType` e' il modello di un tipo foglia.
- Il GC chiama il distruttore virtuale di ogni oggetto raccolto; a fine programma `releaseSysObjs` e
  `collectFull` raccolgono tutto.

## Goals / Non-Goals

**Goals:** file di testo a righe o per intero, con le regole di argomenti, tipi ed errori dei
built-in; nessun costo per chi non importa `file`; portabile a Windows.

**Non-Goals:** file binari, posizionamento (`Seek`), lettura e scrittura insieme, codifiche diverse
da UTF-8 (nessuna conversione), cancellare/rinominare file, elencare directory, un `exit`.

## Decisions

### D1. `fileType`: un tipo foglia chiamabile

`class fileType : public obj, public tipo` come `baseType` (genere `BASE`, `contieneValore`:
`nil` con le regole di `nilFoglia`, altrimenti `v->tipoDi()==this`), stampa `File`, piu' `call`:
con 0 argomenti sostituisce se stesso in pila con un nuovo `fileObj` chiuso; con argomenti
`file.File: the constructor takes no parameters`. Un singleton `theFileType` (lockgc_ptr) creato
alla prima fabbrica, rilasciato in `releaseSysObjs`. Nel modulo il nome `File` si registra con una
riga di registro scritta a mano (una fabbrica che restituisce `theFileType`), non con le macro dei
built-in.

### D2. `fileObj`

Campi: `FILE* f` (`nullptr` = chiuso), `string nome`, `char modo` (`'r'`, `'w'`, `'a'`). `tipoDi()` =
`theFileType`, `nomeTipoMetodi()` = `"File"`, `load`/`store` via `caricaNativo`/`assegnaNativo`,
`print()` `<File a.txt r>` / `<File closed>`, distruttore che chiude (`fclose`, che scrive il buffer).
Apertura sempre in modo binario (`"rb"`, `"wb"`, `"ab"`): su Windows nessuna traduzione di `\n`, e
`\r\n` si toglie in lettura a mano. Una funzione `apri(nome, modo, errore&)` condivisa dal metodo e
dalla funzione del modulo: valida il modo (errore di programma: sempre un'eccezione), poi `fopen`;
il chiamante decide se il fallimento di `fopen` e' un'eccezione (metodo) o `nil` (funzione).

### D3. Lettura ed `Eof`

`Eof()` guarda avanti un carattere (`getc` + `ungetc`), quindi e' vero anche su un file vuoto prima di
leggere. `Read()` legge fino a `\n` o alla fine (con `getc`, senza limite di lunghezza), toglie il
`\n` e un `\r` che lo precede; chiamato quando `Eof()` e' vero e' `Read: end of file`. `ReadAll()`
legge a blocchi (`fread`) fino alla fine.

### D4. Le funzioni del modulo

`Open(name, mode:="r")` e' un `BUILTIN_FUNC(File, ...)` (nuovo `BI_RIT_File` = `theFileType`, che
ammette `nil`); `Exist`/`Size` usano `std::filesystem::is_regular_file` e `file_size` con
`error_code` (niente eccezioni C++ per un file assente), `Size` oltre `INT_MAX` -> `Size: result out
of int range` (il messaggio di `risultatoInt`).

### D5. I messaggi

Prefisso il nome del metodo, come gli altri built-in (`Read: end of file`, `Write: the file is not
open for writing`, `Open: cannot open a.txt: No such file or directory`, con `strerror(errno)`).

### D6. `runtest` esegue l'interprete nella directory temporanea

Il comando diventa `cd '<appoggio>' && '<radice>/interpreter' --typecheck --jit '<nome>.pcd'`: i file
relativi finiscono nella directory temporanea, rimossa a fine giro. Gli `import` non cambiano (sono
relativi alla directory del `.pcd`, che e' la stessa), `--jit` trova il compilatore accanto
all'interprete (percorso assoluto). La fixture riscrive i suoi file in `"w"` prima di leggerli, quindi
non dipende dall'ordine dei test.

## Risks / Trade-offs

- **Un `File` che vive a lungo tiene il descrittore** finche' non e' chiuso o raccolto: e' il
  comportamento normale con un GC; `Close` resta la via esplicita.
- **`strerror` cambia con la piattaforma**: i test controllano solo il prefisso del messaggio.
- **Test con file veri**: oggi `runtest` lancia l'interprete dalla propria directory corrente (la
  radice del repository), quindi una fixture che scrive `a.txt` lascerebbe file li'. D6.
