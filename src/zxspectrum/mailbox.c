#ifdef BUILD_ZXSPECTRUM

/**
 * @file mailbox.c
 * @brief The card's mailbox, and its own commands - ZX Spectrum.
 */

#include <arch/z80.h>
#include "zxspectrum.h"

#define PORT_PAGE_B   0x293B  /* the page in window slot 2, at 2000h */
#define PORT_CONTROL  0x2A3B
#define PAGE_MAILBOX  0x48
#define CTL_PAGED     0x01
#define STS_PAGED     0x01

enum {
  MB_CMD_SEQ = 0x423,               /* echoes REG_CARD_SEQ when a card command is done */
  MB_REGS = 0x500,                  /* a write to +n sets register n */
};

/* The registers of a card command */
enum {
  REG_CARD_ARG = 0x14,
  REG_CARD_CMD = 0x1C,
  REG_CARD_SEQ = 0x1D,
};

static volatile uint8_t *const mailbox = (volatile uint8_t *) 0x2000;

/* The mailbox in at 2000h; whether the window was in already */
static uint8_t mailbox_in(void)
{
  static uint8_t was_in;

  was_in = z80_inp(PORT_CONTROL) & STS_PAGED;
  z80_outp(PORT_PAGE_B, PAGE_MAILBOX);
  z80_outp(PORT_CONTROL, CTL_PAGED);
  return was_in;
}

static void mailbox_out(uint8_t was_in)
{
  if (!was_in)
    z80_outp(PORT_CONTROL, 0);
}

uint8_t mailbox_peek(uint16_t offset)
{
  static uint8_t was_in, value;

  was_in = mailbox_in();
  value = mailbox[offset];
  mailbox_out(was_in);
  return value;
}

/* The card takes a command when its sequence number changes, and echoes it when done */
void card_command(uint8_t cmd, uint8_t arg0, uint8_t arg1)
{
  static uint8_t was_in, want;
  static uint16_t spin;

  was_in = mailbox_in();
  want = mailbox[MB_CMD_SEQ] + 1;
  mailbox[MB_REGS + REG_CARD_ARG] = arg0;
  mailbox[MB_REGS + REG_CARD_ARG + 1] = arg1;
  mailbox[MB_REGS + REG_CARD_CMD] = cmd;
  mailbox[MB_REGS + REG_CARD_SEQ] = want;
  for (spin = 1; spin && mailbox[MB_CMD_SEQ] != want; spin++)
    ;
  mailbox_out(was_in);
}

#endif /* BUILD_ZXSPECTRUM */
