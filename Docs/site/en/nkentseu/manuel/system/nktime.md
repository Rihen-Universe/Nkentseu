---
titre: NKTime: measure time, say a duration, read the date
resume: Measure how much time passes, say a duration without mixing units, drive a game loop, read the date and the time, and go from one time zone to another.
ordre: 70
versions: dev
cles: time chrono stopwatch duration date hour time zone clock delta fps sleep calendar timestamp
---
<!-- AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen -->

## What it is for

NKTime answers four simple questions.

- **How long did this work take?** [[NkChrono]] measures, and [[NkElapsedTime]] gives the result in four units.
- **Which duration do you mean?** [[NkDuration]] keeps a duration in whole nanoseconds. Use it to ask for a wait or to calculate without rounding errors.
- **How do you drive a game?** [[NkClock]] gives the time of each frame, the pause and the slow motion.
- **What is the date, what is the time?** [[NkDate]], [[NkTime]], [[NkTimeSpan]], [[NkTimeZone]] and [[NkSystemClock]] take care of the calendar.

There are two kinds of clocks, and you must not mix them.

- The **measuring** clock (`NkChrono`, `NkClock`) never goes backwards. Use it to measure a duration.
- The **calendar** clock (`NkSystemClock`, `NkDate::GetCurrent`) gives the date and time of the machine. A time change or a synchronization can make it go backwards. Use it to date an event, never to measure a duration.

## When to use it

- You want to know how long a function takes: [[NkChrono]].
- You want to wait for a moment: `NkChrono::Sleep(...)`.
- You write a game loop: [[NkClock]].
- You want to name a file with the date: [[NkSystemClock]] and `StampCompact`.
- You want to calculate with days and hours: [[NkTimeSpan]].

To link it, one line in your `.jenga`:

```jenga
nkentseudependson(["NKTime"])
```

In a C++ file, include what you need:

```cpp fragment
#include "NKTime/NkChrono.h"        // NkChrono
#include "NKTime/NkElapsedTime.h"   // NkElapsedTime
#include "NKTime/NkDuration.h"      // NkDuration
#include "NKTime/NkClock.h"         // NkClock
#include "NKTime/NkDate.h"          // NkDate
#include "NKTime/NkTimeOfDay.h"         // NkTime (the time of day)
#include "NKTime/NkTimeSpan.h"      // NkTimeSpan
#include "NKTime/NkTimeZone.h"      // NkTimeZone
#include "NKTime/NkSystemClock.h"   // NkSystemClock

using namespace nkentseu;   // all the names of NKTime live in nkentseu
```

> [!attention] NkTime is the time of day, and NkClock::NkTime is something else
> The name `NkTime` means two types. In `NkTimeOfDay.h`, [[NkTime]] is a time of day (hour, minute, second). In `NkClock.h`, `NkClock::NkTime` is the state of one game frame. Always write `NkClock::NkTime` in full for the second one.

## Measure with NkChrono

An [[NkChrono]] starts when you build it. `Elapsed()` gives the time that has passed and does not touch the stopwatch. The result is an [[NkElapsedTime]].

{{extrait:System/NKTime/chronometre#mesurer}}

`Reset()` gives the elapsed time, then sets the stopwatch back to zero. Use it to measure intervals that follow each other.

{{extrait:System/NKTime/chronometre#remise_a_zero}}

An [[NkElapsedTime]] keeps the duration in nanoseconds, microseconds, milliseconds and seconds, in the fields `nanoseconds`, `microseconds`, `milliseconds` and `seconds`. You read the field you like, or you call `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`. To create one: `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`.

{{extrait:System/NKTime/chronometre#unites}}

It works like a number: `+`, `-`, `*` and `/` by a floating point number, and the six comparisons.

{{extrait:System/NKTime/chronometre#calcul}}

`NkChrono::Now()` gives an absolute instant that never goes backwards. Its value alone means nothing: you compare it with another one. `GetFrequency()` gives the frequency of the clock in Hz.

{{extrait:System/NKTime/chronometre#instant}}

### Waiting

`NkChrono::Sleep` puts the current thread to sleep. You can give milliseconds (whole or with a decimal point), or an [[NkDuration]]. `SleepMilliseconds`, `SleepMicroseconds` and `SleepNanoseconds` say the unit in their name. `YieldThread()` gives control back to the system without waiting.

> [!attention] A short sleep lasts longer on Windows
> Without a setting, a sleep lasts at least about 15.5 milliseconds on Windows, even if you ask for 1. For a finer sleep, put it between `NkChrono::BeginPreciseTiming()` and `NkChrono::EndPreciseTiming()`. `IsPreciseTimingActive()` tells whether your process asked for this fine timer. It uses a little more energy: do not leave it on without a reason. On the other systems, these functions exist and do nothing.

> [!attention] A whole number alone is ambiguous
> `NkChrono::Sleep(30)` does not compile: `30` fits the whole number version and the decimal version. Write `Sleep(static_cast<int64>(30))`, `Sleep(30.0)` or `SleepMilliseconds(30)`.

{{extrait:System/NKTime/chronometre#dormir}}

{{exemple:System/NKTime/chronometre}}

## Say a duration with NkDuration

An [[NkDuration]] counts in whole nanoseconds, so its calculations are exact. Each unit has its factory: `FromNanoseconds`, `FromMicroseconds`, `FromMilliseconds`, `FromSeconds`, `FromMinutes`, `FromHours`, `FromDays`. `Zero()`, `Max()` and `Min()` give the special values.

> [!attention] Write whole numbers with LL
> Each factory exists in a whole number version (`int64`) and in a decimal version. A plain `FromMinutes(90)` fits both and does not compile. Write `FromMinutes(90LL)`, or `FromMinutes(90.0)`. The same rule applies to `NkClock::Sleep` and `NkChrono::Sleep`.

{{extrait:System/NKTime/durees#creer}}

To read a duration back: `ToNanoseconds()`, `ToMicroseconds()`, `ToMilliseconds()`, `ToSeconds()`, `ToMinutes()`, `ToHours()`, `ToDays()` give a whole number (the decimal part is cut). With an `F` at the end (`ToHoursF()`...), you get a decimal number.

{{extrait:System/NKTime/durees#lire}}

`ToString()` picks the most readable unit and keeps two decimals (three for seconds): `1.51h` for an hour and a half, and a little more. `ToStringPrecise()` always writes the nanoseconds.

{{extrait:System/NKTime/durees#texte}}

You calculate with `+`, `-`, `*` and `/` by a number, `+=`, `-=`, `*=`, `/=`, and the minus sign. Dividing a duration by a duration gives a decimal number: how many times one fits in the other.

{{extrait:System/NKTime/durees#calcul}}

A duration can be negative. `IsNegative()`, `IsZero()` and `IsPositive()` describe it, `Abs()` gives its absolute value.

{{extrait:System/NKTime/durees#signe}}

{{extrait:System/NKTime/durees#comparer}}

{{exemple:System/NKTime/durees}}

## Drive a game with NkClock

A game loop needs to know how long the last frame took. [[NkClock]] does it for you. You call `Tick()` once per frame. It returns a reference to the state of the frame, of type `NkClock::NkTime`.

| Field | What it holds |
|---|---|
| `delta` | the duration of the previous frame, in seconds |
| `total` | the time since the creation or `Reset()`, in seconds |
| `frameCount` | the number of frames since the creation or `Reset()` |
| `fps` | the frames per second, estimated over several frames |
| `fixedDelta` | the fixed step, for physics |
| `timeScale` | the speed of time (1 is normal) |

`Scaled()` gives `delta * timeScale`, and `FixedScaled()` gives `fixedDelta * timeScale`. The reference returned by `Tick()` is valid only until the next `Tick()` or `Reset()`: copy what you need.

{{extrait:System/NKTime/horloge_de_jeu#tick}}

`SetTimeScale` sets the speed of time: 0.5 slows down by half, 2.0 doubles. `SetFixedDelta` sets the fixed step.

{{extrait:System/NKTime/horloge_de_jeu#vitesse}}

`Pause()` stops time: `delta` and `fps` are zero, and the frames are still counted. `Resume()` starts again, `IsPaused()` tells the state.

{{extrait:System/NKTime/horloge_de_jeu#pause}}

`Reset()` sets everything back to zero.

{{extrait:System/NKTime/horloge_de_jeu#recommencer}}

{{exemple:System/NKTime/horloge_de_jeu}}

## Dates, times and spans

Three types work together.

- [[NkDate]] is a day of the Gregorian calendar: year, month, day. The year goes from 1601 to 30827.
- [[NkTime]] is a time of day: hour, minute, second, millisecond, and a part of the millisecond in nanoseconds.
- [[NkTimeSpan]] is a signed span of time: days, hours, minutes, seconds.

`NkDate::GetCurrent()` and `NkTime::GetCurrent()` read the local date and time of the machine. The constructor of `NkDate` with no argument does the same.

### NkDate

{{extrait:System/NKTime/dates_et_heures#date}}

> [!attention] Give a date that exists
> `NkDate(2025, 2, 30)` makes no sense. The code checks the date with an assertion, but assertions are off in Release: you get no message, only a wrong date. Check with `DaysInMonth` before you build.

Two static functions need no date: `NkDate::DaysInMonth(year, month)` and `NkDate::IsLeapYear(year)`.

{{extrait:System/NKTime/dates_et_heures#calendrier}}

`GetMonthName()` gives the name of the month **in French**, with its accent ("Février"). `ToString()` writes the date as `YYYY-MM-DD`. `SetYear`, `SetMonth` and `SetDay` change one part. The six comparisons exist.

{{extrait:System/NKTime/dates_et_heures#comparer_dates}}

### NkTime, the time of day

{{extrait:System/NKTime/dates_et_heures#heure}}

A value that is too big is carried to the unit above. An addition that passes midnight starts again from zero. `ToString()` writes `HH:MM:SS.mmm.nnnnnn`.

{{extrait:System/NKTime/dates_et_heures#normaliser}}

> [!attention] Subtracting below zero gives a negative time
> An addition that goes past midnight comes back to zero. A subtraction that goes below midnight does not come back to the day before: the result is negative (it is written `-1:00:00.000.000000`). If you want the time of the day before, add 24 hours before you subtract.

### NkTimeSpan, the span

The constructor takes the days, the hours, the minutes, the seconds, then optionally the milliseconds and the nanoseconds. `GetDays()`, `GetHours()`... give **each part** of the span, not the total: 49 hours make 2 days and 1 hour. `ToSeconds()` gives the total in seconds.

{{extrait:System/NKTime/dates_et_heures#ecart}}

The factories `FromDays`, `FromHours`, `FromMinutes`, `FromSeconds`, `FromMilliseconds` and `FromNanoseconds` take an `int64` whole number: write it with `LL`. `ToString()` writes the span as `5j 00:00:00` (the letter `j` is the French word for day), with a `-` in front if it is negative.

{{extrait:System/NKTime/dates_et_heures#fabriques}}

You calculate with `+`, `-`, `*` and `/` by a decimal number, and you compare. `Add`, `Subtract`, `Multiply` and `Divide` do the same and change the span.

{{extrait:System/NKTime/dates_et_heures#calcul_ecart}}

{{exemple:System/NKTime/dates_et_heures}}

## Time zones and the calendar clock

An [[NkTimeZone]] knows how to go from UTC time to the time of a place. `GetLocal()` gives the time zone of the machine, `GetUtc()` gives UTC, `FromName(NkString(...))` creates a fixed offset time zone.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#fuseaux}}

`ToLocal` goes from UTC to the time of the time zone, `ToUtc` does the way back. You must also give a date, because the offset of a time zone can change during the year (summer time). `GetUtcOffset(date)` gives the offset for a date, `IsDaylightSavingTime(date)` tells whether the date is in summer time. `GetKind()` returns `NK_Kind_Local`, `NK_Kind_UTC` or `NK_Kind_Fixed_Offset`.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#convertir}}

{{extrait:System/NKTime/fuseaux_et_horloge_murale#ete}}

> [!attention] Known problem: the names of the IANA database are not recognized
> The description of `FromName` speaks of an "IANA name", but only `UTC`, `GMT`, `Z` and the offsets written `UTC+5:30` or `UTC-8` are understood. A name like `Europe/Paris` gives no error: you receive the time zone of the machine, with an offset of zero. Write the offset in full.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#nom_inconnu}}

### NkSystemClock

[[NkSystemClock]] reads the calendar clock. `UnixSeconds()` and `UnixMilliseconds()` count from January 1st, 1970, UTC. `UtcNow()` and `LocalNow()` return an [[NkSystemDateTime]], whose fields `year`, `month`, `day`, `hour`, `minute`, `second` and `millisecond` are already separate. Always look at `valid`: if it is `false`, the reading failed.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#murale}}

`StampCompact(buffer, size, utc)` writes a text `YYYYMMDD_HHMMSS` into your array of characters. It returns `false` if the array is too small, and in that case the array receives an empty text. Handy to name a file.

{{extrait:System/NKTime/fuseaux_et_horloge_murale#horodatage}}

{{exemple:System/NKTime/fuseaux_et_horloge_murale}}

## Going further

- The tutorial [Your first program with NKTime](@/apprendre/nktime-premiers-pas) builds programs step by step.
- All the complete examples are in [The NKTime examples](@/guides/exemples-nktime).
- The [NKTime reference](@/reference/system/nktime) lists every type and every function, with its signature.
