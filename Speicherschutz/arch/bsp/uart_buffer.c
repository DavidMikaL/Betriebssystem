#include <arch/bsp/uart_buffer.h>
#include <config.h>

create_ringbuffer_external(rx_buff, UART_INPUT_BUFFER_SIZE);
