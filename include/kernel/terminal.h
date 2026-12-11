#ifndef KERNEL_TERMINAL_H
#define KERNEL_TERMINAL_H

/*
 * Prepare the VGA text terminal and clear the screen.
 */
void terminal_initialize(void);

/* Write one character at the current cursor position. */
void terminal_putchar(char character);

/*
 * Write a null-terminated string at the current cursor position.
 */
void terminal_write(const char *text);

/* Writes text in the accent color, then restores the previous color. */
void terminal_write_boot_title(void);

#endif
