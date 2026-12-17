#ifndef NESTURBATOR_TESTS_FC_GMK_FIXTURE_H
#define NESTURBATOR_TESTS_FC_GMK_FIXTURE_H

#include <stdint.h>
#include <string.h>

#define FC_GMK_FIXTURE_IMAGE_SIZE (16u + 32u * 8192u + 128u * 1024u)
#define FC_GMK_FIXTURE_FRAME_COLOR 0x21u

static void fc_gmk_fixture_make(uint8_t image[FC_GMK_FIXTURE_IMAGE_SIZE])
{
    /* clang-format off */
    static const uint8_t program[] = {
        0x78,                             /* SEI */
        0xa5, 0x00, 0xf0, 0x03,          /* First boot only: preserve warm phase. */
        0x4c, 0xf0, 0xe0,                /* JMP idle */
        0xe6, 0x00,                      /* INC $00 */
        0xa9, 0x40, 0x8d, 0x17, 0x40,    /* Inhibit APU frame IRQ. */
        0xa9, 0x09, 0x8d, 0x00, 0x80,    /* Select $8000 PRG bank register. */
        0xa9, 0x05, 0x8d, 0x00, 0xa0,    /* Switch to PRG bank 5. */
        0xa9, 0x3f, 0x8d, 0x06, 0x20,    /* PPU palette address $3F00. */
        0xa9, 0x00, 0x8d, 0x06, 0x20,
        0xad, 0x00, 0x80, 0x8d, 0x07, 0x20, /* Set backdrop from mapped PRG. */
        0xa9, 0x00, 0x8d, 0x06, 0x20, 0x8d, 0x06, 0x20,
        0x8d, 0x00, 0xc0,                /* Select PSG tone A low register. */
        0xa9, 0x17, 0x8d, 0x00, 0xe0,
        0xa9, 0x07, 0x8d, 0x00, 0xc0,    /* Select mixer, enable tone A only. */
        0xa9, 0x3e, 0x8d, 0x00, 0xe0,
        0xa9, 0x08, 0x8d, 0x00, 0xc0,    /* Select A volume. */
        0xa9, 0x0c, 0x8d, 0x00, 0xe0,
        0xa9, 0x0d, 0x8d, 0x00, 0x80,    /* Enable mapper IRQ at zero. */
        0xa9, 0x81, 0x8d, 0x00, 0xa0,
        0x4c, 0xf0, 0xe0                 /* Keep the pending IRQ masked. */
    };
    /* clang-format on */
    uint8_t *const prg = image + 16u;
    uint8_t *const fixed = prg + 31u * 8192u;

    memset(image, 0, FC_GMK_FIXTURE_IMAGE_SIZE);
    image[0] = 'N';
    image[1] = 'E';
    image[2] = 'S';
    image[3] = 0x1au;
    image[4] = 16u;
    image[5] = 16u;
    image[6] = 0x50u;
    image[7] = 0x40u;
    prg[0] = 0x16u;
    prg[5u * 8192u] = FC_GMK_FIXTURE_FRAME_COLOR;
    memcpy(fixed, program, sizeof program);
    fixed[0x00f0] = 0x4cu;
    fixed[0x00f1] = 0xf0u;
    fixed[0x00f2] = 0xe0u;
    fixed[0x1ffa] = 0xf0u;
    fixed[0x1ffb] = 0xe0u;
    fixed[0x1ffc] = 0x00u;
    fixed[0x1ffd] = 0xe0u;
    fixed[0x1ffe] = 0xf0u;
    fixed[0x1fff] = 0xe0u;
}

#endif
