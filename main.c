#include <gb/gb.h>
#include <gb/hardware.h>
#include <gb/isr.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <stdint.h>

#define NBTN 8

static const uint8_t btn_bits[NBTN] = {
    J_A, J_B, J_START, J_SELECT, J_UP, J_DOWN, J_LEFT, J_RIGHT
};
static const char *const btn_labels[NBTN] = {
    "A ", "B ", "ST", "SE", "Up", "Dn", "Lt", "Rt"
};

static volatile uint8_t  local_buttons = 0;
static volatile uint8_t  remote_buttons = 0;
static volatile uint8_t  prev_remote = 0;
static volatile uint16_t remote_counts[NBTN];
static volatile uint16_t tx_counter = 0;
static volatile uint8_t  is_master = 0;

static uint8_t  prev_local = 0;
static uint16_t local_counts[NBTN];

void sio_isr(void) __critical __interrupt {
    uint8_t recv  = SB_REG;
    uint8_t edges = recv & ~prev_remote;
    uint8_t i;
    prev_remote    = recv;
    remote_buttons = recv;
    for (i = 0; i < NBTN; i++) {
        if (edges & btn_bits[i]) remote_counts[i]++;
    }
    tx_counter++;
    if (!is_master) {
        SB_REG = local_buttons;
        SC_REG = SIOF_XFER_START;
    }
}

ISR_VECTOR(VECTOR_SERIAL, sio_isr)

static void draw_side(uint8_t i, uint8_t held, uint16_t count, uint8_t x) {
    gotoxy(x, i + 2);
    if (held) printf("[%s]%5u", btn_labels[i], count);
    else      printf(" %s %5u", btn_labels[i], count);
}

static void draw_all(void) {
    uint8_t i;
    gotoxy(0, 0); printf("  ME       REMOTE");
    gotoxy(0, 1); printf("-------- --------");
    for (i = 0; i < NBTN; i++) {
        draw_side(i, 0, 0, 0);
        draw_side(i, 0, 0, 10);
    }
}

static void draw_status(void) {
    gotoxy(0, 17);
    printf("[%c] tx:%5u    ", is_master ? 'M' : 'S', tx_counter);
}

void main(void) {
    uint16_t last_tx = 0xffff;
    uint8_t  last_local = 0xff;
    uint8_t  last_remote = 0xff;
    uint8_t  last_master = 0xff;
    uint8_t  toggle_armed = 1;
    uint8_t  new_local;
    uint8_t  edges;
    uint8_t  lchg, rchg;
    uint16_t cnt;
    uint8_t  i;

    disable_interrupts();
    SB_REG = 0;
    SC_REG = SIOF_XFER_START;
    set_interrupts(VBL_IFLAG | SIO_IFLAG);
    enable_interrupts();

    draw_all();
    draw_status();

    while (1) {
        wait_vbl_done();

        new_local = joypad();
        edges = new_local & ~prev_local;
        prev_local = new_local;

        for (i = 0; i < NBTN; i++) {
            if (edges & btn_bits[i]) local_counts[i]++;
        }

        if ((new_local & (J_SELECT | J_START | J_A)) == (J_SELECT | J_START | J_A)) {
            if (toggle_armed) { is_master = 1; toggle_armed = 0; }
        } else if ((new_local & (J_SELECT | J_START | J_B)) == (J_SELECT | J_START | J_B)) {
            if (toggle_armed) { is_master = 0; toggle_armed = 0; }
        } else if (!(new_local & (J_SELECT | J_START))) {
            toggle_armed = 1;
        }

        local_buttons = new_local;

        if (is_master) {
            SB_REG = new_local;
            SC_REG = SIOF_XFER_START | SIOF_CLOCK_INT;
        }

        lchg = new_local ^ last_local;
        rchg = remote_buttons ^ last_remote;
        if (lchg | rchg) {
            for (i = 0; i < NBTN; i++) {
                if (lchg & btn_bits[i]) {
                    draw_side(i, new_local & btn_bits[i], local_counts[i], 0);
                }
                if (rchg & btn_bits[i]) {
                    __critical { cnt = remote_counts[i]; }
                    draw_side(i, remote_buttons & btn_bits[i], cnt, 10);
                }
            }
            last_local  = new_local;
            last_remote = remote_buttons;
        }

        if (tx_counter != last_tx || is_master != last_master) {
            draw_status();
            last_tx     = tx_counter;
            last_master = is_master;
        }
    }
}
