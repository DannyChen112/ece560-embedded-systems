# Fault-Tolerant Real-Time System (ECE 560 Final Project)

The system is an LED current controller with a touchscreen, running RTX5 threads on a FRDM-KL25Z. The course provides a fault injector that corrupts the system in different ways. My job was to add protection for three faults and evaluate each one on hardware with an Analog Discovery 3.

I chose protection that costs little flash and CPU, because the part has little of both.

| Fault | Protection | Result |
|---|---|---|
| Corrupted PID gain | Majority vote over three copies | Repaired within one control period, no reset |
| All interrupts disabled | COP watchdog | System resets and recovers by itself |
| ADC request queue flooded with invalid requests | Validate each request before the ADC is touched | Control loop kept running |

## 1. Corrupted PID gains: majority vote

Each of the P, I and D gains is stored three times: the original in the PID structure and two `volatile` backups. Right before the gains are used, a vote compares the three copies. If two agree they win, and all three copies are rewritten with that value. If no two agree, the default is restored. With only two copies a mismatch would not show which one is right.

Measured: a debug pin toggled 37.5 µs and 43.75 µs after the fault in two runs (6.25 µs sampling), which is within one control period of about 100 µs. The mean `Control_HBLED` time rose from 9.24 µs to 11.42 µs (about 2.2 % of CPU time), and the code grew by 296 bytes.

![Gain repair](figures/f1-pid-gain-repair.png)

Limitation: two identical corrupted copies would outvote the good one, and all copies live in RAM.

## 2. Disabled interrupts: COP watchdog

When interrupts are off, nothing that depends on them can recover the system, so I used the COP watchdog, which needs neither interrupts nor the scheduler. It runs from its 1 kHz clock with a 256 ms timeout, set in `main()` just before the RTOS starts.

The first version reset in a loop at startup. By my estimate, initialization takes about 2 s, longer than the default 1024 ms timeout. So `Delay()` also services the watchdog, but only while a startup flag is set, and `main()` clears it before `osKernelStart()`.

Measured: the control output began to drift about 0.21 s after the fault, which fits a 256 ms timeout counted from the last service. Control interrupts resumed 2.31 s and LED pulses 2.69 s after the fault. Size: +28 bytes over the PID-only version.

![Watchdog reset](figures/f2-watchdog-reset.png)

Limitations: other stuck threads may go undetected, and the reset cause is not read or displayed.

## 3. Flooded ADC request queue: request validation

The control loop and the touchscreen share the ADC through a 4-entry request queue. The fault fills the queue with invalid requests (changing channel, no response queue). The ADC ISR now converts a request only if its response queue is the one known valid queue, and drops anything else before the ADC is touched. Accepting only that one pointer also rejects invalid pointers.

Measured: the first invalid request was dropped 36 µs after the fault. Over the next 7.1 ms the controller ran 71 times with no missed update, against 67 runs and 4 gaps without protection (one capture each). Size: +24 bytes.

| Unprotected | Protected |
|---|---|
| ![Unprotected](figures/f3-queue-flood-unprotected.png) | ![Protected](figures/f3-queue-flood-protected.png) |

Limitation: the injector keeps running and filling the queue, and the watchdog does not notice because the touchscreen thread still services it.

## What is in this folder

`changes-vs-base.patch` is my change to the course-provided base project, as a unified diff: `control.c/.h` (voting and the scope synchronization from P2), `ADC.c` (request validation), `delay.c`, `delay.h` and `main.c` (watchdog), plus small changes in `config.h`, `debug.h` and `threads.c`. The base project and the fault injector are not included. In the injector only the test list changed: I enabled `TR_PID_FX_Gains`, `TR_Disable_All_IRQs` and `TR_Fill_Queue`.
