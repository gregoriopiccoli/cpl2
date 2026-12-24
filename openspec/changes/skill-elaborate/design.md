# Design

## Context

Il protocollo della risposta (`verdict`, `comment`, `head`, `at`, `after`, `code`) e i controlli esistono gia'. Oggi una risposta pronta si
consegna con `--assistant "cat risposta"`: funziona, ma una risposta sbagliata viene riprovata identica tre volte.

## Decisioni

### D1. Chi fa che cosa

La skill **decide**, `elaborate` **controlla e scrive**. L'impronta la calcola solo il compilatore e l'esito lo scrive solo `elaborate`: una skill
che scrivesse a mano `ok #...` salterebbe tutti i controlli.

Resta un limite: un agente con strumenti di modifica **puo'** cambiare il codice per conto suo. La skill glielo vieta, `elaborate` non lo puo'
impedire. Lo si vede in `git diff`. Con `--assistant` e un assistente senza strumenti la garanzia e' piena.

### D2. --answer

- Vuole `--line`: una risposta riguarda un segno solo. Senza: `elaborate: --answer needs --line`, uscita 2.
- Con `--assistant`, `--list` o `--code`: errore, uscita 2. `CPL2_ASSISTANT` si ignora.
- Si combina con `--dry-run` e `--run`.
- Un tentativo, nessuna richiesta. Rifiutata: `<file>:<riga>: =? "frase" rejected: <motivo>`, uscita 1, sorgente intatto.

I numeri di riga di `at` sono quelli del sorgente com'e'. Una risposta accettata aggiunge righe: con piu' segni si parte dall'ultimo, o si
rilancia `--list`.

### D3. --code

Stampa su stdout quello che oggi finisce nella prima richiesta (`codiceUnita`): il corpo senza `=?` e senza commenti. Non serve un
assistente e non scrive. Con un `-?` e' un errore: non c'e' ancora niente da descrivere.

Leggi, `test` e contratti possono comunque suggerire l'intenzione: i contratti restano perche' fanno parte del codice, leggi e test non si stampano.

### D4. La skill

Il procedimento, per ogni segno, dall'ultimo al primo:

1. `elaborate --list`.
2. Per `=?`: `--code`, e un agente separato che riceve **solo** quel testo e dice che cosa fa. Se non si possono usare agenti, la descrizione si
   scrive prima di ragionare sulla frase.
3. Confronto con la frase. Se si puo' leggere in due modi **si chiede all'utente**; `verdict ask` solo se non risponde o lo preferisce.
4. Prove libere, in una cartella temporanea.
5. La risposta in un file temporaneo, poi `--answer`. Se e' rifiutata si corregge; dopo 3 rifiuti ci si ferma e si riferisce.
6. Alla fine: che cosa e' `ko` e perche', i `pre` aggiunti.

Divieti: cambiare le istruzioni esaminando un `=?` (una correzione si propone, la decide l'utente); scrivere a mano esito o impronta; aggiungere
`assume`; usare `--run` senza che l'utente lo dica; fare commit.

Un `-?` svolto lascia il `=?` **aperto**: la skill non lo esamina nella stessa richiesta, perche' avrebbe appena scritto quel codice.

La skill non ricopia la sintassi: rimanda a `docs/cpl2 per LLM.md` e a `docs/elaborazione in cpl2.md` 5. Un solo posto da aggiornare.

### D5. Dove sta

`.claude/skills/cpl2-elaborate/SKILL.md`, nel repository: Claude Code la trova aprendo il progetto, e chi clona la riceve. Chi scrive cpl2 in un'altra
cartella la copia in `~/.claude/skills/`; per questo la skill non deve supporre che `elaborate` sia nella cartella corrente.

Non in `.agents/skills`, dove oggi ci sono solo le skill di OpenSpec, non tracciate. Se altri agenti leggono `.claude/skills` e' da
provare, non da promettere.

## Rischi

- **Una skill non si verifica con una suite**: il testo e' un'istruzione. `elaborate_test.sh` prova `--answer` e `--code`; la skill si prova a mano su
  un sorgente con errori noti, e il risultato si scrive nel manuale.
- **Conferma di se'**: in una conversazione l'assistente ha gia' letto la frase. L'agente separato riduce il problema, non lo toglie.

## Da confermare

- `--code` non era nella richiesta: l'ho aggiunto perche' senza, togliere la frase e i commenti sarebbe affidato alla skill.
- Il nome `cpl2-elaborate`.
