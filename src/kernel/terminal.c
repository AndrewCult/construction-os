#include "kernel/terminal.h"
#include "arch/i386/io.h"

/* Standard VGA text-mode geometry. */
#define VGA_WIDTH 80u
#define VGA_HEIGHT 25u

/* Physical address at which the VGA text buffer is mapped. */
#define VGA_MEMORY ((volatile unsigned short *)0xB8000)

/*
 * VGA text-mode colors. Each value occupies four bits inside
 * the attribute byte of a screen cell.
 */
enum vga_color {
  VGA_COLOR_BLACK = 0,
  VGA_COLOR_BANNER_BG = 1,
  VGA_COLOR_ORANGE = 2,
  VGA_COLOR_CYAN = 3,
  VGA_COLOR_RED = 4,
  VGA_COLOR_MAGENTA = 5,
  VGA_COLOR_BROWN = 6,
  VGA_COLOR_LIGHT_GREY = 7,
  VGA_COLOR_DARK_GREY = 8,
  VGA_COLOR_LIGHT_BLUE = 9,
  VGA_COLOR_LIGHT_GREEN = 10,
  VGA_COLOR_LIGHT_CYAN = 11,
  VGA_COLOR_LIGHT_RED = 12,
  VGA_COLOR_LIGHT_MAGENTA = 13,
  VGA_COLOR_LIGHT_BROWN = 14,
  VGA_COLOR_WHITE = 15
};

/* Current terminal state. */
static unsigned int terminal_row;
static unsigned int terminal_column;
static unsigned char terminal_color;

/*
 * Combine foreground and background colors into the VGA attribute byte.
 */
static unsigned char vga_make_color(enum vga_color foreground,
                                    enum vga_color background) {
  return (unsigned char)((unsigned char)foreground |
                         ((unsigned char)background << 4));
}

/*
 * Combine an ASCII character and a color attribute into one VGA cell.
 */
static unsigned short vga_make_entry(unsigned char character,
                                     unsigned char color) {
  return (unsigned short)character | ((unsigned short)color << 8);
}

/*
 * Return the linear VGA buffer index for a row and column.
 */
static unsigned int vga_index(unsigned int row, unsigned int column) {
  return row * VGA_WIDTH + column;
}

/*
 * Advance to the next row.
 *
 * Scrolling is not implemented yet. Reaching the bottom temporarily
 * wraps the cursor back to the first row.
 */
static void terminal_advance_line(void) {
  terminal_column = 0u;
  ++terminal_row;

  if (terminal_row == VGA_HEIGHT) {
    terminal_row = 0u;
  }
}

/*
 * Write one character and update the software cursor.
 */
void terminal_putchar(char character) {
  if (character == '\n') {
    terminal_advance_line();
    return;
  }

  if (character == '\b') {
    /* Backspace stops at the left edge of the current VGA row. */
    if (terminal_column > 0u) {
      --terminal_column;
      VGA_MEMORY[vga_index(terminal_row, terminal_column)] =
          vga_make_entry((unsigned char)' ', terminal_color);
    }
    return;
  }

  VGA_MEMORY[vga_index(terminal_row, terminal_column)] =
      vga_make_entry((unsigned char)character, terminal_color);

  ++terminal_column;

  if (terminal_column == VGA_WIDTH) {
    terminal_advance_line();
  }
}

static void vga_set_palette(unsigned char index, unsigned char red,
                            unsigned char green, unsigned char blue) {
  outb(0x3C8u, index);
  outb(0x3C9u, red);
  outb(0x3C9u, green);
  outb(0x3C9u, blue);
}

void terminal_initialize(void) {
  vga_set_palette(VGA_COLOR_BANNER_BG, 5u, 13u, 15u);
  vga_set_palette(VGA_COLOR_ORANGE, 63u, 28u, 5u);
  terminal_row = 0u;
  terminal_column = 0u;
  terminal_color = vga_make_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);

  const unsigned short blank =
      vga_make_entry((unsigned char)' ', terminal_color);

  for (unsigned int row = 0u; row < VGA_HEIGHT; ++row) {
    for (unsigned int column = 0u; column < VGA_WIDTH; ++column) {
      VGA_MEMORY[vga_index(row, column)] = blank;
    }
  }
}

void terminal_write(const char *text) {
  for (unsigned int index = 0u; text[index] != '\0'; ++index) {
    terminal_putchar(text[index]);
  }
}

void terminal_write_boot_title(void) {
  const char name[] = "CULT";
  const char suffix[] = "_OS";
  const unsigned int padding = 3u;
  const unsigned int width =
      (sizeof(name) - 1u) + (sizeof(suffix) - 1u) + 2u * padding;
  const unsigned int left = (VGA_WIDTH - width) / 2u;

  const unsigned char previous_color = terminal_color;
  const unsigned char orange =
      vga_make_color(VGA_COLOR_ORANGE, VGA_COLOR_BANNER_BG);
  const unsigned char white =
      vga_make_color(VGA_COLOR_WHITE, VGA_COLOR_BANNER_BG);

  terminal_putchar('\n');

  for (unsigned int row = 0u; row < 3u; ++row) {
    terminal_column = left;
    terminal_color = white;

    for (unsigned int column = 0u; column < width; ++column) {
      terminal_putchar(' ');
    }

    if (row == 1u) {
      terminal_column = left + padding;
      terminal_color = orange;
      terminal_write(name);
      terminal_color = white;
      terminal_write(suffix);
    }

    terminal_putchar('\n');
  }

  terminal_color = previous_color;
  terminal_putchar('\n');
}
