# ECE 560 — Embedded System Architectures (NC State, Fall 2026)

Selected projects from ECE 560, written in C for an ARM Cortex-M0+ (NXP FRDM-KL25Z) with the Keil MDK toolchain and the RTX5 RTOS. Timing and fault behavior were measured with a Digilent Analog Discovery 3 (logic analyzer and scope).

| Project | What it shows | Where |
|---|---|---|
| **Triggered ADC Data Logger** (P1) | Bare-metal C: UART command-line interface, timer-paced ADC sampling, threshold trigger with hysteresis | [`p1-triggered-adc-logger`](p1-triggered-adc-logger) |
| **RTOS Synchronization and Timing** (P2) | Measuring mutex blocking and thread run time; two ways to synchronize an ISR with a drawing thread: state machine vs. RTX5 event flags | [`p2-rtos-synchronization`](p2-rtos-synchronization) |
| **Fault-Tolerant Real-Time System** (Final) | Protection against corrupted PID gains (majority vote), disabled interrupts (COP watchdog) and a flooded ADC request queue (request validation), each evaluated on hardware | [`final-fault-tolerant-system`](final-fault-tolerant-system) |

## What is and is not in this repository

- P1 contains the complete source I wrote. Board support files provided by the course (`delay`, `LEDs`, GPIO definitions, CMSIS device files) are **not** included.
- P2 and the Final Project were built on a base project provided by the instructor (LCD, touchscreen, DMA, I2C, accelerometer and the PID control loop). That base code is **not** included. For these two projects the repository holds only my changes, as a unified diff against the base (`changes-vs-base.patch`), plus measurement figures.
- Course handouts, slides, solutions and exam material are not included.

P2 and the Final Project were team projects with Shronik Arora. The code shown here is my own work.

This is coursework published as a portfolio. If you are taking this course, please follow your instructor's collaboration policy.
