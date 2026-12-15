#include <MKL25Z4.H>
#include <stdio.h>
#include "Logger.h"
#include "ADC.h"
#include "CLI.h"

#define BUS_TICKS_PER_US (24)  // PIT runs from the 24 MHz bus clock

volatile uint32_t rec_overruns = 0;

// Set up PIT channel 0 to count down from period_us (not started yet)
static void PIT_Config(uint16_t period_us) {
	SIM->SCGC6 |= SIM_SCGC6_PIT_MASK;                 // clock for PIT
	PIT->MCR = 0;                                      // enable the PIT module
	PIT->CHANNEL[0].TCTRL = 0;                         // stop channel 0
	PIT->CHANNEL[0].LDVAL = (uint32_t)period_us * BUS_TICKS_PER_US - 1;
}

// (Re)start the countdown from LDVAL and clear any old flag (no interrupt enabled)
static void PIT_Restart(void) {
	PIT->CHANNEL[0].TCTRL = 0;
	PIT->CHANNEL[0].TFLG = PIT_TFLG_TIF_MASK;
	PIT->CHANNEL[0].TCTRL = PIT_TCTRL_TEN_MASK;
}

static void PIT_Stop(void) {
	PIT->CHANNEL[0].TCTRL = 0;
}

int Trigger_Step(int *armed, uint16_t value) {
	if (value < TRIGGER_ARM) {
		*armed = 1;     // input is clearly below the threshold: ready for a rising edge
		return 0;
	}
	if (value < TRIGGER_THRESHOLD)
		return 0;       // in the hysteresis band: keep the current armed state
	return *armed;      // at or above the threshold: trigger only if we were below before
}

uint16_t Await_Trigger(uint8_t channel, uint16_t period_us) {
	int armed = 0;
	uint16_t value;

	PIT_Config(period_us);
	while (1) {
		ADC_Start(channel);
		PIT_Restart();              // PIT phase = start of this conversion
		while (!ADC_Done())
			;
		value = ADC_Result();
		if (Trigger_Step(&armed, value))
			return value;
	}
}

void Record_Samples(uint8_t channel, uint16_t period_us, uint16_t count,
		int have_first, uint16_t first) {
	uint16_t n = 0;
	int wait_timer = have_first; // the very first conversion does not wait for the timer

	if (have_first) {
		samples[n++] = first;    // PIT is already running, aligned to this sample
	} else {
		PIT_Config(period_us);
		PIT_Restart();
	}

	while (n < count) {
		if (wait_timer) {                                    // R2: wait for T_Sample
			while (!(PIT->CHANNEL[0].TFLG & PIT_TFLG_TIF_MASK))
				;
			PIT->CHANNEL[0].TFLG = PIT_TFLG_TIF_MASK;        // clear flag (write 1)
		}
		wait_timer = 1;
		ADC_Start(channel);                                  // start conversion
		while (!ADC_Done())                                  // R1: wait for conversion
			;
		samples[n++] = ADC_Result();
		// If the timer already expired again, this sample took too long
		if (n < count && (PIT->CHANNEL[0].TFLG & PIT_TFLG_TIF_MASK))
			rec_overruns++;
	}
	PIT_Stop();
	samples_recorded = count;
}
void Format_Sample(char *buf, unsigned index, uint16_t value) {
	// millivolts = value * 3300 / 65536, rounded to nearest (integer math, no floating point)
	uint32_t mv = ((uint32_t)value * 3300u + 32768u) / 65536u;
	sprintf(buf, "%u: %u.%03u V", index, (unsigned)(mv / 1000u), (unsigned)(mv % 1000u));
}

void Send_Data(void) {
	char line[24];
	uint16_t i;

	printf("Sending data (%u samples).\r\n", samples_recorded);
	for (i = 0; i < samples_recorded; i++) {
		Format_Sample(line, i + 1u, samples[i]);
		printf("%s\r\n", line);
	}
}