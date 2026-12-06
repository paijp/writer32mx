/* PIC32MM0032GPL028 test: FRC + system PLL (x3 default = 24 MHz), UART2
 * TX on RB0 (RP14 / PGED1), RX on RB1 (RP15 / PGEC1), 115200, which meets
 * the writer's PGD (its RX) and PGC (its TX).  Prints "mm tick N" every
 * 0.5 s and echoes what it receives as "mm echo: x". */
#include <xc.h>
#pragma config FNOSC = PLL, PLLSRC = FRC, IESO = OFF, POSCMOD = OFF, OSCIOFNC = OFF
#pragma config SOSCEN = OFF, FCKSM = CSDCMD
#pragma config FWDTEN = OFF
#pragma config JTAGEN = OFF, ICS = PGx1
#pragma config CP = OFF

static void putc2(char c) { while (U2STAbits.UTXBF) ; U2TXREG = c; }
static void puts2(const char *s) { while (*s) putc2(*s++); }
static void putu(unsigned v) { char b[11]; int i = 10; b[i] = 0; do { b[--i] = '0' + v % 10; v /= 10; } while (v); puts2(b + i); }

int main(void)
{
	unsigned n = 0, t;
	ANSELB = 0;
	TRISBbits.TRISB0 = 0;	/* TX out */
	TRISBbits.TRISB1 = 1;	/* RX in */
	RPOR3bits.RP14R = 1;	/* U2TX -> RP14 (RB0) */
	RPINR9bits.U2RXR = 15;	/* U2RX <- RP15 (RB1) */
	U2BRG = 51;		/* 24 MHz / 4 / 52 = 115385 */
	U2MODE = 0x8008;	/* ON, BRGH */
	U2STA = 0x1400;		/* URXEN, UTXEN */
	puts2("\r\nhello from pic32mm0032gpl028\r\n");
	for (;;) {
		puts2("mm tick "); putu(n++); puts2("\r\n");
		t = _CP0_GET_COUNT();
		while (_CP0_GET_COUNT() - t < 6000000) {	/* 0.5 s (core timer = 12 MHz) */
			if (U2STAbits.OERR) U2STAbits.OERR = 0;
			if (U2STAbits.URXDA) { char c = U2RXREG; puts2("mm echo: "); putc2(c); puts2("\r\n"); }
		}
	}
}
