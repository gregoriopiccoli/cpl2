# L'ora, le attese e i timer nel modulo time

## Why
Il modulo `time` ha solo `Date` e `Milliseconds`: un programma cpl2 non puo' sapere che ore sono, ne' fermarsi ad aspettare. Il vecchio `cpl` aveva anche `ClockTime`, `DateTime`, `Seconds` e la classe `Timer`, che emette un evento a tempo. Con gli eventi e `tui` il `Timer` serve di nuovo.

## What Changes
- `time.ClockTime(utc)`, `time.DateTime(utc)`, `time.Seconds()`, `time.Sleep(milliseconds)`.
- Classe `time.Timer`: attributo `interval`, evento `elapsed()`, scatto unico con `once`, primo scatto a un'ora precisa con `at`.
- I timer scattano **solo mentre il programma aspetta**: `time.Sleep`, `term.Key` (quindi `tui.Run`) e `ipc.Serve`. Mai fra due istruzioni.
- `term.Key` da' `"timer"` quando e' scattato un timer, come da' `"resize"`: il programma ridisegna.
- `docs/orologio con tui.cpl`, gia' scritto con `tick` e il comando `date`, passa a `time.DateTime` e a un `Timer` per la sveglia.

```cpl2
import time
class Orologio
  var time.Timer! t := time.Timer(1000)
  proc avanti() observer t.elapsed
    ? time.ClockTime().Format("HH:mm:ss")
  end
end
var Orologio! o := Orologio()
time.Sleep(3500)
```

## Capabilities

### New Capabilities
- `timer-events`: la classe `time.Timer` e quando scatta

### Modified Capabilities
- `time-module`: ora, data e ora, secondi, attesa
- `term-module`, `ipc-module`: i timer durante le attese
- `tui-library`: ridisegno dopo un timer
- `builtin-descriptions`: una classe con un evento nella descrizione di un modulo interno
- `contract-verifier`: le attese eseguono codice se il programma usa un `Timer`

## Impact
`interpreter.cpp`, `ipc.cpp`, `terminale.cpp`, `predefiniti.cpl`, `parser.c` (solo descrizioni), `verify.cpp`, `lib/tui.cpl`, `nativi/time.cpl`, manuali. Nessuna modifica al p-code: si aggiungono nomi al modulo `time`, i `.pcd` di prima girano come prima.
