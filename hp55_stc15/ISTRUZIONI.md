# HP-55 su CAI-150 — Istruzioni d'uso

Firmware che emula la calcolatrice **HP-55** originale sulla CAI-150
(STC IAP15W413AS, LCD 16x2, 20 tasti).

## Accensione

All'accensione il display mostra per circa 1,5 secondi:

```
 HP55 calculator
```

Poi la ROM HP-55 si avvia e compare `0.00` sulla riga 1. Attendere la
comparsa di `0.00` prima di iniziare a digitare.

La riga 2 del display mostra:

- `SHIFT1` … `SHIFT4`: layer di funzione attivo;
- `PRGM` / `TIMER`: modo di funzionamento corrente;
- `ERR`: condizione di errore;
- per circa 1 secondo dopo una funzione, il nome abbreviato della funzione
  eseguita (es. `SIN`, `STO`, `SQRT`, `R->P`).

## Disposizione dei tasti

```
[MODE ] [x<>y] [ +- ] [CLx ]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

> Nota: in layer 0 il tasto `x<>y` invia `EEX`. La funzione `x<>y` vera e
> propria si trova nel layer 1 (vedere la tabella).

## Come funzionano i layer (tasto MODE)

La CAI-150 ha 20 tasti, mentre l'HP-55 ha molte più funzioni. Il tasto
**MODE** (in alto a sinistra) cicla 5 layer:

| Pressioni di MODE | Layer | Contenuto |
|---|---|---|
| 0 | 0 | base: cifre, operazioni, CLX, CHS, EEX, ENTER |
| 1 | 1 | scientifico: trig, logaritmi, potenze, radici, π, n! ... |
| 2 | 2 | memoria, display (FIX/SCI), programma, statistiche |
| 3 | 3 | conversioni blu `g` e modi angolari |
| 4 | 4 | conversioni oro `f`, P→R, L.R., cambio modo, OFF |

Regole pratiche:

1. Premere **MODE** il numero di volte necessario: la riga 2 mostra
   `SHIFT1` … `SHIFT4` per il layer selezionato.
2. Premere il tasto della funzione desiderata.
3. Il layer è **one-shot**: dopo il tasto torna automaticamente a 0.
   Premere MODE 5 volte (o attendere un layer e premere MODE fino a
   tornare a 0) per annullare la selezione.
4. Le funzioni con prefisso oro `f` o blu `g` vengono inviate
   automaticamente dal firmware al posto dell'utente.
5. I tasti non elencati in un layer non eseguono alcuna funzione e
   riportano il layer a 0.

Le sequenze indicate nelle tabelle sono: **MODE × N**, poi il tasto.

## Comandi — Layer 0 (base)

Nessun MODE: premere direttamente il tasto.

| Tasto CAI-150 | Funzione HP-55 | Riga 2 / note |
|---|---|---|
| `CLx` | CLX | Cancella il registro X |
| `+-` | CHS | Cambia segno a X |
| `x<>y` | EEX | Immissione esponente (EEX) |
| `/` | ÷ | Divisione |
| `9` | 9 | Cifra |
| `8` | 8 | Cifra |
| `7` | 7 | Cifra |
| `*` | × | Moltiplicazione |
| `6` | 6 | Cifra |
| `5` | 5 | Cifra |
| `4` | 4 | Cifra |
| `-` | − | Sottrazione |
| `3` | 3 | Cifra |
| `2` | 2 | Cifra |
| `1` | 1 | Cifra |
| `+` | + | Addizione |
| `ENTER` | ENTER | Invio / separa i valori nello stack |
| `.` | . | Punto decimale |
| `0` | 0 | Cifra |

## Comandi — Layer 1 (MODE × 1): scientifico

| Tasto CAI-150 | Funzione HP-55 | Riga 2 / note |
|---|---|---|
| `CLx` | yˣ | Elevamento a potenza |
| `+-` | 1/x | Reciproco |
| `x<>y` | x<>y | Scambia X e Y |
| `/` | 10ˣ | Potenza di 10 (prefisso g) |
| `9` | eˣ | Esponenziale (prefisso g) |
| `8` | log | Logaritmo decimale (prefisso f) |
| `7` | ln | Logaritmo naturale (prefisso f) |
| `*` | π | Pi greco (prefisso f) |
| `6` | n! | Fattoriale (prefisso f) |
| `5` | x² | Quadrato (prefisso g) |
| `4` | √x | Radice quadrata (prefisso f) |
| `-` | sin⁻¹ | Arcoseno (prefisso g) |
| `3` | tan | Tangente (prefisso f) |
| `2` | cos | Coseno (prefisso f) |
| `1` | sin | Seno (prefisso f) |
| `+` | % | Percentuale |
| `ENTER` | R↓ | Roll down dello stack |
| `.` | tan⁻¹ | Arcotangente (prefisso g) |
| `0` | cos⁻¹ | Arcocoseno (prefisso g) |

## Comandi — Layer 2 (MODE × 2): memoria, display, programma, statistiche

| Tasto CAI-150 | Funzione HP-55 | Riga 2 / note |
|---|---|---|
| `CLx` | GTO | Vai a etichetta / passo programma |
| `+-` | RCL | Richiama registro (seguire con indirizzo) |
| `x<>y` | STO | Memorizza registro (seguire con indirizzo) |
| `/` | SCI | Notazione scientifica (seguire con cifra 0–9) |
| `9` | FIX | Fissa decimali (seguire con cifra 0–9) |
| `8` | Σ+ | Accumula statistiche |
| `7` | ŷ | Stima y (y-hat) |
| `*` | Σ− | Toglie dall'accumulo statistico |
| `6` | s | Deviazione standard campionaria (STDEV) |
| `5` | x̄ | Media (MEAN) |
| `4` | LASTx | Richiama l'ultimo X |
| `-` | H.MS+ | Somma in ore/minuti/secondi |
| `3` | R/S | Run / Stop del programma |
| `2` | SST | Single step avanti |
| `1` | BST | Back step indietro |
| `+` | CLR | Azzera registri/dati (clear) |
| `ENTER` | x=y | Test condizionale x = y |
| `.` | x≤y | Test condizionale x ≤ y |
| `0` | H.MS− | Sottrazione in ore/minuti/secondi |

Note:

- **STO/RCL**: dopo il tasto digitare l'indirizzo del registro:
  una cifra `0`–`9` per i registri 0–9, oppure `.` seguita da una cifra
  (` .0`–`.9`) per i registri 10–19.
- **FIX/SCI**: dopo il tasto digitare una cifra `0`–`9`.

## Comandi — Layer 3 (MODE × 3): conversioni blu (g) e angoli

| Tasto CAI-150 | Funzione HP-55 | Riga 2 / note |
|---|---|---|
| `CLx` | RAD | Imposta radianti |
| `+-` | DEG | Imposta gradi sessagesimali |
| `x<>y` | R→P | Coordinate rettangolari → polari |
| `/` | GRD | Imposta gradi centesimali |
| `9` | gal→l | Galloni → litri |
| `8` | ft→m | Piedi → metri |
| `7` | in→mm | Pollici → millimetri |
| `*` | CL.R | Cancella registri (clear registers) |
| `6` | °F→°C | Fahrenheit → Celsius |
| `5` | lbf→N | Libbre-forza → newton |
| `4` | lbm→kg | Libbre-massa → chilogrammi |
| `3` | Btu→J | BTU → joule |
| `2` | D→R | Conversione angolare D → R |
| `1` | H→H.MS | Ore decimali → ore/minuti/secondi |

## Comandi — Layer 4 (MODE × 4): conversioni oro (f) e extra

| Tasto CAI-150 | Funzione HP-55 | Riga 2 / note |
|---|---|---|
| `CLx` | Cambio modo | Cicla RUN → PRGM → TIMER (vedere sotto) |
| `+-` | L.R. | Regressione lineare |
| `x<>y` | P→R | Coordinate polari → rettangolari |
| `9` | l→gal | Litri → galloni |
| `8` | m→ft | Metri → piedi |
| `7` | mm→in | Millimetri → pollici |
| `6` | °C→°F | Celsius → Fahrenheit |
| `5` | N→lbf | Newton → libbre-forza |
| `4` | kg→lbm | Chilogrammi → libbre-massa |
| `3` | J→Btu | Joule → BTU |
| `2` | R→D | Conversione angolare R → D |
| `1` | H.MS→H | Ore/minuti/secondi → ore decimali |
| `0` | OFF | Spegne la calcolatrice |

I tasti `/`, `*`, `-`, `+`, `ENTER`, `.` non hanno funzione nel layer 4.

## Modalità di funzionamento (RUN / PRGM / TIMER)

All'accensione è attivo il modo **RUN**.

Per cambiare modo:

1. premere **MODE × 4** (layer 4);
2. premere **CLx**.

Ogni pressione di CLx in layer 4 avanza di un modo:

```
RUN  →  PRGM  →  TIMER  →  RUN
```

La riga 2 mostra `PRGM` o `TIMER`; in RUN non appare nulla. Dopo il cambio
modo il layer 4 resta attivo, quindi basta premere CLx più volte per
ciclare. Per uscire dal layer 4 premere MODE.

- **RUN**: calcoli normali.
- **PRGM**: inserimento/esecuzione programma (BST, SST, GTO, R/S sono nel
  layer 2).
- **TIMER**: cronometro/timer della HP-55. Attenzione: girando il
  microcodice a ~11 MHz invece dei ~196 kHz originali, il tempo scorre
  circa 50 volte più veloce rispetto a una HP-55 reale.

## Spegnimento

Premere **MODE × 4**, poi **0** (tasto `0` in layer 4 = OFF).

## Esempi rapidi

| Operazione | Tasti sulla CAI-150 | Risultato |
|---|---|---|
| 2 + 3 | `2 ENTER 3 +` | `5.00` |
| 9² | `9 MODE 5` | `81.00` |
| √9 | `9 MODE 4` | `3.00` |
| tan(30°) | `30 MODE 3` | `.58` |
| arcsin(1) | `1 MODE -` | `90.00` |
| 1,5 × 10³ | `1 . 5 x<>y 3` | `1.5 03` |
| STO/RCL registro .1 | `7 MODE MODE x<>y . 1 CLx MODE MODE +- . 1` | `7.00` |
| 10ˣ di 2 | `2 MODE /` | `100.00` |

## Note e limiti

- Premere i tasti con una breve pausa, soprattutto dopo le funzioni:
  il firmware invia i codici uno alla volta con una pausa tra prefisso
  `f`/`g` e funzione, e ha una coda di 8 tasti.
- Il display ha 15 cifre nel formato classico HP-55 sulla riga 1.
- In caso di errore il display lampeggia e la riga 2 mostra `ERR`.
- FIX e SCI richiedono una cifra successiva; STO e RCL richiedono un
  indirizzo di registro.
