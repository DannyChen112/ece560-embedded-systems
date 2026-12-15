#include "UART.h"
#include <stdio.h>

FILE __stdout;  // Use with printf
FILE __stdin;   // Use with fgetc

// Retarget the fputc method to use UART2 (wait until the transmit buffer is empty)
int fputc(int ch, FILE *f) {
	while (!(UART2->S1 & UART_S1_TDRE_MASK))
		;
	UART2->D = ch;
	return ch;
}

// Retarget the fgetc method to use UART2 (wait until a byte has been received)
int fgetc(FILE *f) {
	while (!(UART2->S1 & UART_S1_RDRF_MASK))
		;
	return UART2->D;
}

void Init_UART2(uint32_t baud_rate) {
	uint16_t sbr;
	uint8_t temp;

	// Enable clock gating for UART2 and Port D
	SIM->SCGC4 |= SIM_SCGC4_UART2_MASK;
	SIM->SCGC5 |= SIM_SCGC5_PORTD_MASK;

	// Make sure transmitter and receiver are disabled before init
	UART2->C2 &= ~UART_C2_TE_MASK & ~UART_C2_RE_MASK;

	// Set pins D2, D3 to UART2 Rx and Tx
	PORTD->PCR[2] = PORT_PCR_ISF_MASK | PORT_PCR_MUX(3); // Rx
	PORTD->PCR[3] = PORT_PCR_ISF_MASK | PORT_PCR_MUX(3); // Tx

	// Baud rate = bus clock / (16 * SBR); round to nearest integer
	sbr = (uint16_t)(((BUS_CLOCK) / (baud_rate * UART_OVERSAMPLE_RATE)) + 0.5);
	UART2->BDH = (UART2->BDH & ~UART_BDH_SBR_MASK) | UART_BDH_SBR(sbr >> 8);
	UART2->BDL = UART_BDL_SBR(sbr & 0xFF);

	// No RX edge / LIN break interrupts, one stop bit
	UART2->BDH &= ~(UART_BDH_RXEDGIE_MASK | UART_BDH_SBNS_MASK | UART_BDH_LBKDIE_MASK);

	// No loopback, 8 data bits, no parity
	UART2->C1 = UART_C1_LOOPS(0) | UART_C1_M(0) | UART_C1_PE(0);
	// Don't invert transmit data, no error interrupts
	UART2->C3 = UART_C3_TXINV(0) | UART_C3_ORIE(0) | UART_C3_NEIE(0)
			| UART_C3_FEIE(0) | UART_C3_PEIE(0);

	// Do not invert received data
	UART2->S2 = UART_S2_RXINV(0);

	// Enable UART receiver and transmitter
	UART2->C2 |= UART_C2_RE(1) | UART_C2_TE(1);

	// Clear the UART RDRF flag
	temp = UART2->S1;
	temp = UART2->D;
	(void)temp;
}
