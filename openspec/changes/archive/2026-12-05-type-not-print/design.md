## Context

`notType` avvolge un tipo (`ty`) e oggi stampa `"not "+stampaTipo(ty)`. Ogni stampa di tipo
(componenti di tipi composti, firme di proc/func/built-in/metodi, messaggi di `checkTipoLento` e
dei built-in) passa da `stampaTipo`, quindi basta cambiare `notType::print`. Quando `ty` e' un
`withType` (`type int not with ... p`: `NOT_TYPE` avvolge il `withType`) la stampa attuale e'
`not int with(...)`.

## Goals / Non-Goals

**Goals:** stampare `T!` ovunque compaia un tipo not, `int! with(...)` per il caso con predicato.

**Non-Goals:** cambiare la sintassi (`int not` resta), il p-code, il lexer o la grammatica;
cambiare la semantica del check o di `is`.

## Decisions

- **Suffisso, non prefisso.** `stampaTipo(ty)+"!"`. Per un'unione non serve parentesi: il `not`
  non si applica a un'unione nella grammatica (le alternative sono `btype` nudi), quindi
  `int|str!` non puo' essere ambiguo. Per un tipo func la stampa e' `func(...)!`, comunque leggibile.
- **Caso `withType`.** Se `ty` e' un `withType` si stampa `stampaTipo(base)+"! with(...)"`, cosi'
  il `!` sta sul tipo base come si legge nel sorgente (`int! with ...`) e non dopo il predicato
  (`int with(...)!`). Serve accedere a `base` del `withType` (membro gia' esistente; se e'
  privato, un accessor o `friend`).
- **Testo.** Le specs cambiano solo nel testo: titoli di requirement e nomi di scenario restano
  (`Tipo NOT`, `parametro not mancante`), gli esempi di sorgente con `int not` restano tali
  perche' sono sintassi valida.

## Risks / Trade-offs

- [Chi confronta stringhe di tipo vede un testo diverso] -> nessun utente esterno; le fixture si
  rigenerano e si controlla che il diff tocchi solo `not X` -> `X!`.
