/*
 * Minimal polled driver for the CMSDK APB UART at 0x40004000.
 *
 * No semihosting and no libc: everything is done by reading/writing the
 * memory-mapped registers of the UART model that is part of the MPS2
 * AN385 FPGA image.
 */

#include <stdarg.h>
#include <stdint.h>

#include "mps2.h"
#include "uart.h"

void uart_init(void)
{
    /* SYSCLK is 25 MHz; the CMSDK UART needs a divisor >= 16. */
    REG32(UART_BAUDDIV_REG) = UART_BAUDDIV;
    REG32(UART_CTRL) = UART_CTRL_TXEN | UART_CTRL_RXEN;
}

void uart_putc(char c)
{
    while (REG32(UART_STATE) & UART_STATE_TXFULL) {
        /* wait until the transmit FIFO has room */
    }
    REG32(UART_DATA) = (uint32_t)(uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s != '\0') {
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

static void uart_put_unsigned(uint32_t value, uint32_t base)
{
    char buf[32];
    unsigned n = 0;

    do {
        uint32_t digit = value % base;
        buf[n++] = (char)(digit < 10 ? '0' + digit : 'a' + digit - 10);
        value /= base;
    } while (value != 0);

    while (n != 0) {
        uart_putc(buf[--n]);
    }
}

static void uart_put_hex_width(uint32_t value, unsigned width)
{
    for (int shift = (int)((width - 1) * 4); shift >= 0; shift -= 4) {
        uint32_t digit = (value >> (unsigned)shift) & 0xFu;
        uart_putc((char)(digit < 10 ? '0' + digit : 'a' + digit - 10));
    }
}

void uart_puthex32(uint32_t value)
{
    int started = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        uint32_t digit = (value >> (unsigned)shift) & 0xFu;
        if (digit != 0 || started || shift == 0) {
            started = 1;
            uart_putc((char)(digit < 10 ? '0' + digit : 'a' + digit - 10));
        }
    }
}

void kprintf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    while (*fmt != '\0') {
        if (*fmt != '%') {
            uart_putc(*fmt++);
            continue;
        }

        fmt++; /* skip '%' */
        int have_width = 0;
        unsigned width = 0;

        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10u + (unsigned)(*fmt - '0');
            have_width = 1;
            fmt++;
        }

        switch (*fmt) {
        case 's':
            uart_puts(va_arg(ap, const char *));
            break;
        case 'c':
            uart_putc((char)va_arg(ap, int));
            break;
        case 'u':
            uart_put_unsigned(va_arg(ap, uint32_t), 10u);
            break;
        case 'x': {
            uint32_t value = va_arg(ap, uint32_t);
            if (have_width) {
                uart_put_hex_width(value, width);
            } else {
                uart_puthex32(value);
            }
            break;
        }
        case '%':
            uart_putc('%');
            break;
        default:
            /* Unknown conversion: print it literally, useful for typos. */
            uart_putc('%');
            uart_putc(*fmt);
            break;
        }
        fmt++;
    }
    va_end(ap);
}
