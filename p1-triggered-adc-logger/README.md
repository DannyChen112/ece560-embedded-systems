# Triggered ADC Data Logger (ECE 560 Project 1)

A data logger on the FRDM-KL25Z, controlled from a serial terminal. It records ADC samples at a chosen period, either immediately or after the input rises through a trigger level, and sends them back over UART.

The whole program runs in `main()` with polling: no interrupts and no DMA. The RGB LED shows the state.

| State | LED | What happens |
|---|---|---|
| CLI | blue | Read a command line from UART2 and act on it |
| Await trigger | yellow | Convert continuously until the input rises through 0.500 V |
| Record | green | Take samples paced by a hardware timer |
| Send | magenta | Print the recorded samples over UART2 |

## Commands

| Command | Meaning |
|---|---|
| `C` *n* | Select the ADC channel |
| `P` *n* | Sampling period in µs |
| `N` *n* | Number of samples |
| `A` | Wait for the trigger, then record |
| `F` | Record immediately (forced) |
| `S` | Send the recorded samples |

## Design points

- **Timer-paced sampling.** PIT channel 0 counts the sampling period (`LDVAL = period_µs × 24 − 1`, from the 24 MHz bus clock). Each cycle waits for the PIT flag, then starts one ADC conversion. If the next timer period has already expired when a conversion finishes, an overrun counter is incremented, so a period that is too short is detected rather than silently stretched.
- **Trigger with hysteresis.** The trigger is armed only after the input has been clearly below the threshold. Inside the hysteresis band the previous state is kept, so noise around the threshold cannot fire it repeatedly (`Trigger_Step` in `Logger.c`).
- **First sample aligned to the trigger.** After a trigger, the timer phase is already aligned to the sample that crossed the threshold, so the recorded sequence starts with the sample that crossed the threshold.
- **No floating point.** Sample values are converted to volts with rounded integer arithmetic: `mV = (value × 3300 + 32768) / 65536`.

## Files

| File | Role |
|---|---|
| `main.c` | State machine and main loop |
| `CLI.c` | Line input and command parsing |
| `Logger.c` | PIT setup, trigger, recording, output formatting |
| `ADC.c` | ADC0 configuration and conversion |
| `UART.c` | UART2 driver (115200 baud) |

Build with Keil MDK for the KL25Z. The course-provided LED and delay helpers are needed to build and are not included.
