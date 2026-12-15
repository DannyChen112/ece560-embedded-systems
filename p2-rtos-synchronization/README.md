# RTOS Synchronization and Timing Analysis (ECE 560 Project 2)

The system is an LED current controller with a touchscreen LCD, running RTX5 threads on a FRDM-KL25Z. This project has two parts.

## 1. Timing analysis of the base system

I measured two things with an Analog Discovery 3 and debug pins:

- How long each LCD thread blocks on the shared `LCD_mutex`.
- How long each thread runs, from the rise to the fall of its debug signal.

The captures below show `Thread_Draw_Waveforms` (DIO6) and `Thread_Draw_UI_Controls` (DIO7) taking the mutex, with the LCD blocking signal on DIO8.

![Waveform thread blocking on the LCD mutex](figures/mutex-blocking-draw-waveforms.png)
![UI thread blocking on the LCD mutex](figures/mutex-blocking-draw-ui.png)

## 2. Synchronizing the scope display

The ADC interrupt fills two sample buffers when the setpoint crosses a threshold, and `Thread_Draw_Waveforms` plots them. The two must never touch the buffers at the same time. I implemented both solutions behind one switch, `SCOPE_SYNC_WITH_RTOS` in `config.h`:

| | State machine (`0`) | RTOS event flags (`1`, submitted) |
|---|---|---|
| Shared state | `g_scope_state`: Armed, Triggered, Full, Drawing | Two flags, `SCOPE_FLAG_FREE` and `SCOPE_FLAG_FULL` |
| ISR to thread | ISR sets Full | ISR sets `FULL` |
| Thread to ISR | Thread sets Armed | Thread sets `FREE` |
| ISR rule | Writes buffers only in Triggered | Polls `FREE` with timeout 0 (an ISR must not block); a private step variable records that the ISR now owns the buffers |

In the event-flag version the ISR and the thread communicate only through the flags. A successful `osEventFlagsWait` clears the flag, so the ISR keeps its own progress in a variable that no other code touches. Error return values are also non-zero, so the code tests the error bit before treating a result as a flag.

## What is in this folder

`changes-vs-base.patch` is my change to the course-provided base project, as a unified diff (`config.h`, `control.c/.h`, `threads.c`). The base project is not included, so the patch is for reading, not for building on its own.
