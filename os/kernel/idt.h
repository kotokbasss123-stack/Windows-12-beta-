#pragma once

#include <stdint.h>

typedef void (*irq_handler_t)(void);

void idt_init(void);
void irq_install(uint8_t vector, irq_handler_t handler);
