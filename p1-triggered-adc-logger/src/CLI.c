#include <stdio.h>
#include <ctype.h>
#include "CLI.h"

uint8_t cfg_channel = 12;
uint16_t cfg_period_us = 100;
uint16_t cfg_count = 20;

// Parse a string made only of decimal digits; returns 1 on success
static int Parse_Number(const char *s, int *value) {
	int v = 0;

	if (*s == '\0')
		return 0;
	while (*s) {
		if (*s < '0' || *s > '9')
			return 0;
		v = v * 10 + (*s - '0');
		if (v > 100000)
			return 0;
		s++;
	}
	*value = v;
	return 1;
}

cli_action_t CLI_Process(const char *line) {
	int v;
	char cmd = (char)toupper((unsigned char)line[0]);
	const char *arg = line + 1;

	switch (cmd) {
	case 'C':
		if (Parse_Number(arg, &v) && (v == 12 || v == 26 || v == 27)) {
			cfg_channel = (uint8_t)v;
			printf("Channel %d selected.\r\n", v);
		}
		break;
	case 'P':
		if (Parse_Number(arg, &v) && v >= 5 && v <= 1000) {
			cfg_period_us = (uint16_t)v;
			printf("Sampling period = %d us.\r\n", v);
		}
		break;
	case 'N':
		if (Parse_Number(arg, &v) && v >= 1 && v <= MAX_SAMPLES) {
			cfg_count = (uint16_t)v;
			printf("Sample count = %d.\r\n", v);
		}
		break;
	case 'A':
		if (*arg == '\0') {
			printf("Awaiting trigger.\r\n");
			return CMD_AWAIT;
		}
		break;
	case 'F':
		if (*arg == '\0') {
			printf("Recording started.\r\n");
			return CMD_FORCE;
		}
		break;
	case 'S':
		if (*arg == '\0') {
			printf("Sending %d samples.\r\n", samples_recorded);
			return CMD_SEND;
		}
		break;
	default:
		break; // anything else is ignored
	}
	return CMD_NONE;
}

void CLI_ReadLine(char *buf, int max) {
	int n = 0;
	int ch;

	while (1) {
		ch = fgetc(stdin);
		if (ch == '\r' || ch == '\n') {
			printf("\r\n");
			buf[n] = '\0';
			return;
		}
		if ((ch == '\b' || ch == 0x7F) && n > 0) {
			n--;
			printf("\b \b");
		} else if (ch >= ' ' && ch < 0x7F && n < max - 1) {
			buf[n++] = (char)ch;
			fputc(ch, stdout);
		}
	}
}