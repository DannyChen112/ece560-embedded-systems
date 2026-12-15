/*----------------------------------------------------------------------------
 * ECE 560 Project 1: Data Logger with Command Line Interface
 *
 * Everything runs in the main thread (no interrupts, no DMA):
 *   CLI    (blue)    read a command line from UART2 and act on it
 *   A      (yellow)  convert with ADC0 until the input rises through 0.500 V
 *   R      (green)   record samples: PIT paces the samples, ADC0 converts
 *   SD     (magenta) send the recorded samples over UART2
 *----------------------------------------------------------------------------*/
#include <MKL25Z4.H>
#include <stdio.h>
#include "LEDs.h"
#include "UART.h"
#include "ADC.h"
#include "CLI.h"
#include "Logger.h"

typedef enum {
	STATE_CLI,       // blue
	STATE_AWAIT,     // yellow (red + green)
	STATE_RECORD,    // green
	STATE_SEND       // magenta (red + blue)
} system_state_t;

static system_state_t state;

uint16_t samples[MAX_SAMPLES]; // recorded data (global, as required)
uint16_t samples_recorded = 0;

// Change state and show it on the RGB LED
static void Set_State(system_state_t s) {
	state = s;
	switch (s) {
	case STATE_CLI:    Control_RGB_LEDs(0, 0, 1); break;
	case STATE_AWAIT:  Control_RGB_LEDs(1, 1, 0); break;
	case STATE_RECORD: Control_RGB_LEDs(0, 1, 0); break;
	case STATE_SEND:   Control_RGB_LEDs(1, 0, 1); break;
	}
}

int main(void) {
	char line[32];
	cli_action_t action;

	Init_RGB_LEDs();
	Init_UART2(115200);
	Init_ADC();
	Set_State(STATE_CLI);

	while (1) {
		// CLI state: prompt, read a line, act on it
		printf(">");
		CLI_ReadLine(line, sizeof(line));
		action = CLI_Process(line);

		if (action == CMD_FORCE) {
			Set_State(STATE_RECORD);
			Record_Samples(cfg_channel, cfg_period_us, cfg_count, 0, 0);
		} else if (action == CMD_AWAIT) {
			uint16_t first;
			Set_State(STATE_AWAIT);
			first = Await_Trigger(cfg_channel, cfg_period_us);
			Set_State(STATE_RECORD);
			Record_Samples(cfg_channel, cfg_period_us, cfg_count, 1, first);
		} else if (action == CMD_SEND) {
			Set_State(STATE_SEND);
			Send_Data();
		}
		Set_State(STATE_CLI);
	}
}
