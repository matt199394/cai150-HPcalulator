# HP-55 on CAI-150 — Usage instructions

Firmware that emulates the original **HP-55** calculator on the CAI-150
(STC IAP15W413AS, 16x2 LCD, 20 keys).

## Power-on

At power-on the display shows for about 1.5 seconds:

```
 HP55 calculator
```

Then the HP-55 ROM starts and `0.00` appears on row 1. Wait for `0.00`
before typing.

LCD row 2 shows:

- `SHIFT1` … `SHIFT4`: active function layer;
- `PRGM` / `TIMER`: current operating mode;
- `ERR`: error condition;
- for about 1 second after a function, the abbreviated name of the executed
  function (e.g. `SIN`, `STO`, `SQRT`, `R->P`).

## Key layout

```
[MODE ] [x<>y] [ +- ] [CLx ]
[  7  ] [  8 ] [  9 ] [ / ]
[  4  ] [  5 ] [  6 ] [ * ]
[  1  ] [  2 ] [  3 ] [ - ]
[  0  ] [  . ] [ENTER] [ + ]
```

> Note: in layer 0 the `x<>y` key sends `EEX`. The actual `x<>y` function is
> in layer 1 (see the table).

Printable keypad overlay with all 5 layers:
[`CAI-150_HP55_keypad.png`](CAI-150_HP55_keypad.png) /
[`CAI-150_HP55_keypad.pdf`](CAI-150_HP55_keypad.pdf).

## How layers work (MODE key)

The CAI-150 has 20 keys, while the HP-55 has many more functions. The
**MODE** key (top-left) cycles through 5 layers:

| MODE presses | Layer | Contents |
|---|---|---|
| 0 | 0 | base: digits, operations, CLX, CHS, EEX, ENTER |
| 1 | 1 | scientific: trig, logarithms, powers, roots, π, n! ... |
| 2 | 2 | memory, display (FIX/SCI), program, statistics |
| 3 | 3 | blue `g` conversions and angle modes |
| 4 | 4 | gold `f` conversions, P→R, L.R., mode switch, OFF |

Practical rules:

1. Press **MODE** as many times as needed: row 2 shows `SHIFT1` … `SHIFT4`
   for the selected layer.
2. Press the key of the desired function.
3. The layer is **one-shot**: after the key it automatically returns to 0.
   Press MODE 5 times (or press MODE until the layer returns to 0) to cancel
   the selection.
4. Functions with gold `f` or blue `g` prefix are sent automatically by the
   firmware on the user's behalf.
5. Keys not listed in a layer perform no function and reset the layer to 0.

The sequences shown in the tables are: **MODE × N**, then the key.

## Commands — Layer 0 (base)

No MODE: press the key directly.

| CAI-150 key | HP-55 function | Row 2 / notes |
|---|---|---|
| `CLx` | CLX | Clears register X |
| `+-` | CHS | Changes sign of X |
| `x<>y` | EEX | Exponent entry (EEX) |
| `/` | ÷ | Division |
| `9` | 9 | Digit |
| `8` | 8 | Digit |
| `7` | 7 | Digit |
| `*` | × | Multiplication |
| `6` | 6 | Digit |
| `5` | 5 | Digit |
| `4` | 4 | Digit |
| `-` | − | Subtraction |
| `3` | 3 | Digit |
| `2` | 2 | Digit |
| `1` | 1 | Digit |
| `+` | + | Addition |
| `ENTER` | ENTER | Entry / separates stack values |
| `.` | . | Decimal point |
| `0` | 0 | Digit |

## Commands — Layer 1 (MODE × 1): scientific

| CAI-150 key | HP-55 function | Row 2 / notes |
|---|---|---|
| `CLx` | yˣ | Power |
| `+-` | 1/x | Reciprocal |
| `x<>y` | x<>y | Swap X and Y |
| `/` | 10ˣ | Power of 10 (g prefix) |
| `9` | eˣ | Exponential (g prefix) |
| `8` | log | Common logarithm (f prefix) |
| `7` | ln | Natural logarithm (f prefix) |
| `*` | π | Pi (f prefix) |
| `6` | n! | Factorial (f prefix) |
| `5` | x² | Square (g prefix) |
| `4` | √x | Square root (f prefix) |
| `-` | sin⁻¹ | Arcsine (g prefix) |
| `3` | tan | Tangent (f prefix) |
| `2` | cos | Cosine (f prefix) |
| `1` | sin | Sine (f prefix) |
| `+` | % | Percent |
| `ENTER` | R↓ | Stack roll down |
| `.` | tan⁻¹ | Arctangent (g prefix) |
| `0` | cos⁻¹ | Arccosine (g prefix) |

## Commands — Layer 2 (MODE × 2): memory, display, program, statistics

| CAI-150 key | HP-55 function | Row 2 / notes |
|---|---|---|
| `CLx` | GTO | Go to label / program step |
| `+-` | RCL | Recall register (follow with address) |
| `x<>y` | STO | Store register (follow with address) |
| `/` | SCI | Scientific notation (follow with digit 0–9) |
| `9` | FIX | Fix decimals (follow with digit 0–9) |
| `8` | Σ+ | Accumulate statistics |
| `7` | ŷ | Estimate y (y-hat) |
| `*` | Σ− | Remove from statistical accumulation |
| `6` | s | Sample standard deviation (STDEV) |
| `5` | x̄ | Mean (MEAN) |
| `4` | LASTx | Recall last X |
| `-` | H.MS+ | Add in hours/minutes/seconds |
| `3` | R/S | Program run / stop |
| `2` | SST | Single step forward |
| `1` | BST | Back step |
| `+` | CLR | Clear registers/data (clear) |
| `ENTER` | x=y | Conditional test x = y |
| `.` | x≤y | Conditional test x ≤ y |
| `0` | H.MS− | Subtract in hours/minutes/seconds |

Notes:

- **STO/RCL**: after the key, enter the register address: a digit `0`–`9`
  for registers 0–9, or `.` followed by a digit (` .0`–`.9`) for registers
  10–19.
- **FIX/SCI**: after the key, enter a digit `0`–`9`.

## Commands — Layer 3 (MODE × 3): blue (g) conversions and angles

| CAI-150 key | HP-55 function | Row 2 / notes |
|---|---|---|
| `CLx` | RAD | Set radians |
| `+-` | DEG | Set degrees |
| `x<>y` | R→P | Rectangular → polar coordinates |
| `/` | GRD | Set gradians |
| `9` | gal→l | Gallons → liters |
| `8` | ft→m | Feet → meters |
| `7` | in→mm | Inches → millimeters |
| `*` | CL.R | Clear registers (clear registers) |
| `6` | °F→°C | Fahrenheit → Celsius |
| `5` | lbf→N | Pound-force → newtons |
| `4` | lbm→kg | Pound-mass → kilograms |
| `3` | Btu→J | BTU → joules |
| `2` | D→R | Angle conversion D → R |
| `1` | H→H.MS | Decimal hours → hours/minutes/seconds |

## Commands — Layer 4 (MODE × 4): gold (f) conversions and extras

| CAI-150 key | HP-55 function | Row 2 / notes |
|---|---|---|
| `CLx` | Mode switch | Cycles RUN → PRGM → TIMER (see below) |
| `+-` | L.R. | Linear regression |
| `x<>y` | P→R | Polar → rectangular coordinates |
| `9` | l→gal | Liters → gallons |
| `8` | m→ft | Meters → feet |
| `7` | mm→in | Millimeters → inches |
| `6` | °C→°F | Celsius → Fahrenheit |
| `5` | N→lbf | Newtons → pound-force |
| `4` | kg→lbm | Kilograms → pound-mass |
| `3` | J→Btu | Joules → BTU |
| `2` | R→D | Angle conversion R → D |
| `1` | H.MS→H | Hours/minutes/seconds → decimal hours |
| `0` | OFF | Turns the calculator off |

Keys `/`, `*`, `-`, `+`, `ENTER`, `.` have no function in layer 4.

## Operating modes (RUN / PRGM / TIMER)

**RUN** mode is active at power-on.

To change mode:

1. press **MODE × 4** (layer 4);
2. press **CLx**.

Each press of CLx in layer 4 advances one mode:

```
RUN  →  PRGM  →  TIMER  →  RUN
```

Row 2 shows `PRGM` or `TIMER`; nothing appears in RUN. After the mode
switch, layer 4 stays active, so pressing CLx repeatedly cycles through the
modes. To leave layer 4, press MODE.

- **RUN**: normal calculations.
- **PRGM**: program entry/execution (BST, SST, GTO, R/S are in layer 2).
- **TIMER**: HP-55 stopwatch/timer. Warning: because the microcode runs at
  ~11 MHz instead of the original ~196 kHz, time runs about 50 times faster
  than on a real HP-55.

## Power off

Press **MODE × 4**, then **0** (key `0` in layer 4 = OFF).

## Quick examples

| Operation | Keys on the CAI-150 | Result |
|---|---|---|
| 2 + 3 | `2 ENTER 3 +` | `5.00` |
| 9² | `9 MODE 5` | `81.00` |
| √9 | `9 MODE 4` | `3.00` |
| tan(30°) | `30 MODE 3` | `.58` |
| arcsin(1) | `1 MODE -` | `90.00` |
| 1.5 × 10³ | `1 . 5 x<>y 3` | `1.5 03` |
| STO/RCL register .1 | `7 MODE MODE x<>y . 1 CLx MODE MODE +- . 1` | `7.00` |
| 10ˣ of 2 | `2 MODE /` | `100.00` |

## Notes and limitations

- Press keys with a short pause, especially after functions: the firmware
  sends codes one at a time with a pause between `f`/`g` prefix and
  function, and has an 8-key queue.
- The display has 15 digits in classic HP-55 format on row 1.
- On error the display blinks and row 2 shows `ERR`.
- FIX and SCI require a following digit; STO and RCL require a register
  address.
