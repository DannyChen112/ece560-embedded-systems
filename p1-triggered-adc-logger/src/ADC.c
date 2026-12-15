#include <MKL25Z4.H>
#include "ADC.h"

// Self-calibrate ADC0 (needed for accurate 16-bit results). Returns 0 on success.
static int Calibrate_ADC(void) {
	uint16_t sum;

	// Slow clock (bus/16/... ), long sample, 16-bit mode; hardware average of 32, then start calibration
	ADC0->CFG1 = ADC_CFG1_ADLPC(0) | ADC_CFG1_ADIV(3) | ADC_CFG1_ADICLK(0) |
		ADC_CFG1_ADLSMP(1) | ADC_CFG1_MODE(3);
	ADC0->SC2 = 0; // software trigger, default voltage reference
	ADC0->SC3 = ADC_SC3_AVGE_MASK | ADC_SC3_AVGS(3) | ADC_SC3_CAL_MASK;

	while (!(ADC0->SC1[0] & ADC_SC1_COCO_MASK))
		;
	if (ADC0->SC3 & ADC_SC3_CALF_MASK)
		return -1; // calibration failed

	// Plus-side gain = 0x8000 | (sum of plus-side calibration results / 2)
	sum = 0;
	sum += ADC0->CLP0; sum += ADC0->CLP1; sum += ADC0->CLP2;
	sum += ADC0->CLP3; sum += ADC0->CLP4; sum += ADC0->CLPS;
	ADC0->PG = 0x8000 | (sum >> 1);

	// Minus-side gain, same way
	sum = 0;
	sum += ADC0->CLM0; sum += ADC0->CLM1; sum += ADC0->CLM2;
	sum += ADC0->CLM3; sum += ADC0->CLM4; sum += ADC0->CLMS;
	ADC0->MG = 0x8000 | (sum >> 1);

	return 0;
}

int Init_ADC(void) {
	int result;

	SIM->SCGC6 |= SIM_SCGC6_ADC0_MASK;  // clock for ADC0
	SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK; // clock for Port B (PTB2 = ADC0_SE12)
	PORTB->PCR[2] &= ~PORT_PCR_MUX_MASK; // MUX 0 = analog
	PMC->REGSC |= PMC_REGSC_BGBE_MASK;   // enable bandgap buffer so channel 27 reads about 1.0 V

	result = Calibrate_ADC();

	// Run mode: 16-bit single-ended, bus clock / 2 = 12 MHz, short sample time, no averaging
	ADC0->CFG1 = ADC_CFG1_ADLPC(0) | ADC_CFG1_ADIV(1) | ADC_CFG1_ADICLK(0) |
		ADC_CFG1_ADLSMP(0) | ADC_CFG1_MODE(3);
	ADC0->CFG2 = 0;
	ADC0->SC2 = 0; // software trigger, VREFH/VREFL reference
	ADC0->SC3 = 0; // single conversion, no averaging
	return result;
}

void ADC_Start(uint8_t channel) {
	// Writing SC1A starts a conversion; DIFF = 0, no interrupt
	ADC0->SC1[0] = ADC_SC1_ADCH(channel);
}

int ADC_Done(void) {
	return (ADC0->SC1[0] & ADC_SC1_COCO_MASK) != 0;
}

uint16_t ADC_Result(void) {
	return (uint16_t)ADC0->R[0]; // reading R clears COCO
}

uint16_t ADC_Read(uint8_t channel) {
	ADC_Start(channel);
	while (!ADC_Done())
		;
	return ADC_Result();
}
