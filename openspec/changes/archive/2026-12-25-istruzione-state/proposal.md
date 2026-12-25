# Proposta: `state f.Opened`, `switch state` e gli stati di `file.File`

## Why

Gli stati delle classi (`with <cond> Nome`) si possono dichiarare, ma chi usa un oggetto non ha una forma chiara per dire "qui `f` e' aperto". `assert f.Opened` funziona, ma dice solo
`assert failed`, e con `f` a `nil` da' `load not implemented`. Il caso piu' comune, `file.File`, non ha stati: `file.File.Opened` non esiste. Infine `verify` dimentica lo stato scritto
nella firma di una funzione: dopo `var File! h := apri("x")`, con `func File.Opened! apri(...)`, `h.Read()` non e' dimostrato.

## What Changes

- **`state f.Opened`**: un'istruzione, una specie di `assert` che accetta solo stati e ha i suoi messaggi. Vale in quel punto e non vincola la variabile dopo.
- **`switch state f`**: i `case` elencano stati con il solo nome (`case Opened`), oppure `nil`.
- **Stati di `file.File`** (e `file.MemFile`): `Opened`, `Closed`, `Readable`, `Writable`, come tipi (`file.File.Opened`) e come valori `bool` (`f.Opened`).
- **Il tipo di `result`**: con `-c` si verifica alla fine della funzione, per ogni tipo; `verify` lo dimostra li' e lo usa dopo la chiamata.
- `state` **non** diventa una parola riservata: variabili, parametri, attributi e classi possono ancora chiamarsi `state`.

## Impact

- `parser.c`, `cpl2.gram`, `pcodes.h/.c`, `interpreter.cpp`, `verify.cpp`, `traduci.c`, `misto.c`, `domande.c`, `elaborate.cpp`, `nativi/file.cpl`, test, manuali.
- Due pcode nuovi: il formato del p-code non cambia versione e i `.pcd` esistenti si caricano come prima.
- **P-code gia' compilato, solo con `-c`**: una func che modifica l'oggetto dopo `result := ...` fino a farlo uscire dal tipo dichiarato (uno stato, un tipo `with`) ora si ferma alla fine. E'
  un controllo di tipo in piu', come quello sul risultato non assegnato.
- `f.Dict` di un `File` elenca anche i nuovi accessori.
