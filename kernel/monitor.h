#ifndef MONITOR_H
#define MONITOR_H

#include "../cpu/isr.h"

void reg_monitor_toggle();
void reg_monitor_update(registers_t *regs);

#endif
