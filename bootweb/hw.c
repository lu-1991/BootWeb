/* SPDX-License-Identifier: GPL-2.0 */
#include "hw.h"
#include <stdarg.h>

void *bw_memcpy(void *dst, const void *src, size_t n)
{
	uint8_t *d = (uint8_t *)dst;
	const uint8_t *s = (const uint8_t *)src;
	while (n--)
		*d++ = *s++;
	return dst;
}

void *bw_memset(void *s, int c, size_t n)
{
	uint8_t *p = (uint8_t *)s;
	while (n--)
		*p++ = (uint8_t)c;
	return s;
}

int bw_memcmp(const void *a, const void *b, size_t n)
{
	const uint8_t *x = (const uint8_t *)a;
	const uint8_t *y = (const uint8_t *)b;
	while (n--) {
		if (*x != *y)
			return (int)*x - (int)*y;
		x++;
		y++;
	}
	return 0;
}

size_t bw_strlen(const char *s)
{
	size_t n = 0;
	while (s[n])
		n++;
	return n;
}

int bw_strcmp(const char *a, const char *b)
{
	while (*a && *a == *b) {
		a++;
		b++;
	}
	return (int)(uint8_t)*a - (int)(uint8_t)*b;
}

int bw_strncmp(const char *a, const char *b, size_t n)
{
	while (n && *a && *a == *b) {
		a++;
		b++;
		n--;
	}
	if (!n)
		return 0;
	return (int)(uint8_t)*a - (int)(uint8_t)*b;
}

void bw_strlcpy(char *dst, const char *src, size_t dstsz)
{
	size_t i = 0;
	if (!dstsz)
		return;
	while (i + 1 < dstsz && src[i]) {
		dst[i] = src[i];
		i++;
	}
	dst[i] = '\0';
}

/* ---------- Timer ---------- */
static uint64_t g_cntfrq = 25000000ULL;

void timer_init(void)
{
	uint64_t f = read_cntfrq();
	if (f > 1000000ULL && f < 1000000000ULL)
		g_cntfrq = f;
}

void udelay(uint32_t us)
{
	uint64_t start = read_cntpct();
	uint64_t ticks = ((uint64_t)us * g_cntfrq) / 1000000ULL;
	if (!ticks)
		ticks = 1;
	while ((read_cntpct() - start) < ticks)
		;
}

void mdelay(uint32_t ms)
{
	while (ms--)
		udelay(1000);
}

uint64_t get_time_ms(void)
{
	return (read_cntpct() * 1000ULL) / g_cntfrq;
}

/* ---------- UART0 (PL011 offsets) ---------- */
#define UART_DR		0x04
#define UART_FR		0x14
#define UART_FR_TXFF	(1U << 5)
#define UART_FR_BUSY	(1U << 3)

void uart_putc(char c)
{
	if (c == '\n')
		uart_putc('\r');
	while (mmio_r32(UART0_BASE + UART_FR) & UART_FR_TXFF)
		;
	mmio_w32(UART0_BASE + UART_DR, (uint8_t)c);
}

void uart_puts(const char *s)
{
	while (*s)
		uart_putc(*s++);
}

void uart_flush(void)
{
	uint32_t i;
	for (i = 0; i < 100000; i++) {
		if (!(mmio_r32(UART0_BASE + UART_FR) & UART_FR_BUSY))
			break;
	}
}

struct out_ctx {
	char *buf;
	size_t cap;
	size_t len;
};

static void out_ch(struct out_ctx *ctx, char c)
{
	if (!ctx->buf) {
		uart_putc(c);
		ctx->len++;
	} else {
		if (ctx->len + 1 < ctx->cap)
			ctx->buf[ctx->len] = c;
		ctx->len++;
	}
}

static void fmt_uint(struct out_ctx *ctx, uint64_t val, unsigned base,
		     int width, char pad, int upper)
{
	char tmp[24];
	int i = 0;
	const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";

	if (val == 0) {
		tmp[i++] = '0';
	} else {
		while (val) {
			tmp[i++] = digits[val % base];
			val /= base;
		}
	}
	while (i < width)
		tmp[i++] = pad;
	while (i > 0)
		out_ch(ctx, tmp[--i]);
}

static void bvformat(struct out_ctx *ctx, const char *fmt, va_list ap)
{
	while (*fmt) {
		char pad = ' ';
		int width = 0;
		int lcnt = 0;

		if (*fmt != '%') {
			out_ch(ctx, *fmt++);
			continue;
		}
		fmt++;
		if (*fmt == '0') {
			pad = '0';
			fmt++;
		}
		while (*fmt >= '0' && *fmt <= '9') {
			width = width * 10 + (*fmt - '0');
			fmt++;
		}
		while (*fmt == 'l') {
			lcnt++;
			fmt++;
		}
		switch (*fmt) {
		case '\0':
			return;
		case '%':
			out_ch(ctx, '%');
			break;
		case 'c':
			out_ch(ctx, (char)va_arg(ap, int));
			break;
		case 's': {
			const char *s = va_arg(ap, const char *);
			size_t slen, k;
			if (!s)
				s = "(null)";
			slen = bw_strlen(s);
			for (k = slen; (int)k < width; k++)
				out_ch(ctx, ' ');
			while (*s)
				out_ch(ctx, *s++);
			break;
		}
		case 'd': {
			int64_t v = (lcnt >= 1) ? va_arg(ap, int64_t)
						: (int64_t)va_arg(ap, int);
			if (v < 0) {
				out_ch(ctx, '-');
				v = -v;
				if (width > 0)
					width--;
			}
			fmt_uint(ctx, (uint64_t)v, 10, width, pad, 0);
			break;
		}
		case 'u': {
			uint64_t v = (lcnt >= 1) ? va_arg(ap, uint64_t)
						 : (uint64_t)va_arg(ap, unsigned int);
			fmt_uint(ctx, v, 10, width, pad, 0);
			break;
		}
		case 'x':
		case 'X': {
			uint64_t v = (lcnt >= 1) ? va_arg(ap, uint64_t)
						 : (uint64_t)va_arg(ap, unsigned int);
			fmt_uint(ctx, v, 16, width, pad, *fmt == 'X');
			break;
		}
		case 'p': {
			uint64_t v = (uint64_t)(uintptr_t)va_arg(ap, void *);
			out_ch(ctx, '0');
			out_ch(ctx, 'x');
			fmt_uint(ctx, v, 16, 8, '0', 0);
			break;
		}
		default:
			out_ch(ctx, '%');
			out_ch(ctx, *fmt);
			break;
		}
		fmt++;
	}
}

void bprintf(const char *fmt, ...)
{
	struct out_ctx ctx = { NULL, 0, 0 };
	va_list ap;
	va_start(ap, fmt);
	bvformat(&ctx, fmt, ap);
	va_end(ap);
}

int bsnprintf(char *buf, size_t sz, const char *fmt, ...)
{
	struct out_ctx ctx = { buf, sz, 0 };
	va_list ap;
	va_start(ap, fmt);
	bvformat(&ctx, fmt, ap);
	va_end(ap);
	if (sz > 0) {
		size_t nul = (ctx.len < sz) ? ctx.len : (sz - 1);
		buf[nul] = '\0';
	}
	return (int)ctx.len;
}

/* ---------- GPIO & LEDs ---------- */
#define GPIO_DIR(b)		(GPIO_BASE + ((b) * 0x40U) + 0x00U)
#define GPIO_IN_VAL(b)		(GPIO_BASE + ((b) * 0x40U) + 0x14U)
#define GPIO_OUT_SET(b)		(GPIO_BASE + ((b) * 0x40U) + 0x18U)
#define GPIO_OUT_CLR(b)		(GPIO_BASE + ((b) * 0x40U) + 0x1cU)

#ifdef SOC_ZX279133
static uint16_t g_sr_shadow = 0xffffU;

static void sr_gpio_flush(void)
{
	uint32_t i;

	gpio_set_output(GPIO_SR_LATCH, 0);
	for (i = 0; i < 16U; i++) {
		gpio_set_output(GPIO_SR_DATA, (g_sr_shadow >> i) & 1U);
		udelay(1);
		gpio_set_output(GPIO_SR_CLK, 0);
		udelay(1);
		gpio_set_output(GPIO_SR_CLK, 1);
		udelay(1);
	}
	gpio_set_output(GPIO_SR_LATCH, 1);
}
#endif

static void gpio_set_dir_in(uint32_t pin)
{
	uint32_t b = pin >> 4;
	uint32_t m = 1U << (pin & 15U);
	mmio_w32(GPIO_DIR(b), mmio_r32(GPIO_DIR(b)) & ~m);
}

#if defined(SOC_SG350H)
static uint8_t g_sg350h_btn_ok;

#if !defined(SOC_SG679Z)
/* Read-modify-write one pin's mux field in the ZX279133 pinmux block
 * (0x10e20000 + bank*4; see zx279133 pinctrl driver). */
static void pinmux_set_field(uint32_t bank_off, uint32_t shift,
			     uint32_t width, uint32_t val)
{
	uint32_t addr = PINMUX1_BASE + bank_off;
	uint32_t v = mmio_r32(addr);
	uint32_t mask = ((1U << width) - 1U) << shift;

	mmio_w32(addr, (v & ~mask) | ((val << shift) & mask));
}
#endif
#endif

void gpio_init(void)
{
	size_t i;

#if defined(SOC_ZX279133)
	mmio_w32(TOPCRM_BASE + 0x38U, mmio_r32(TOPCRM_BASE + 0x38U) | (3U << 15));
#if defined(SOC_SG350H)
	/* SG350H: NEVER write the G7615AV5 pinmux table here.  On this board
	 * p3-9..12 / p4-0..1 are the parallel Denali NAND bus (SPIFC on
	 * G7615AV5), p2-0..1 is MDIO1 (GPY211C), and p1-8 / p2-5 etc. are the
	 * front LEDs.  The G7615AV5 table switches the NAND pads to SPIFC and
	 * MDIO1 to GPIO, which makes every NAND page read time out and kills
	 * LAN1.  OEM U-Boot has already configured the pinmux we need, so only
	 * claim the Reset key and the four LED pads (read-modify-write). */
#if defined(SOC_SG679Z)
	/* SG679Z: keep all OEM pinmux for Denali NAND / MDIO / LEDs intact;
	 * only claim gpio0.0 (p0-14) as the Reset recovery key. */
	{
		uint32_t mux;
		mux = mmio_r32(PINMUX1_BASE + 0x00U);
		mux = (mux & ~0x60000000U) | 0x20000000U;
		mmio_w32(PINMUX1_BASE + 0x00U, mux);
		g_sg350h_btn_ok =
			(((mmio_r32(PINMUX1_BASE + 0x00U) >> 29) & 3U) == 1U);
		if (g_sg350h_btn_ok)
			gpio_set_dir_in(GPIO_SG679Z_BTN_RESET);
		/* WPS (gpio1.7) / WLAN (gpio1.6) also open the 3 s recovery window;
		 * keep OEM pinmux, only force input direction. */
		gpio_set_dir_in(GPIO_SG679Z_BTN_WPS);
		gpio_set_dir_in(GPIO_SG679Z_BTN_WLAN);
		gpio_set_output(GPIO_SG679Z_LED_POWER, 0);	/* on */
		gpio_set_output(GPIO_SG679Z_LED_NET, 1);
		gpio_set_output(GPIO_SG679Z_LED_LOS, 1);
		gpio_set_output(GPIO_SG679Z_LED_PON, 1);
		return;
	}
#else
	{
		uint32_t mux;

		/* Reset key: p0-14 = gpio0.0, field [30:29] -> 1 (GPIO).
		 * Vendor U-Boot leaves this field at 0; claim it and verify. */
		mux = mmio_r32(PINMUX1_BASE + 0x00U);
		mux = (mux & ~0x60000000U) | 0x20000000U;
		mmio_w32(PINMUX1_BASE + 0x00U, mux);
		g_sg350h_btn_ok =
			(((mmio_r32(PINMUX1_BASE + 0x00U) >> 29) & 3U) == 1U);
		if (g_sg350h_btn_ok)
			gpio_set_dir_in(GPIO_SG350H_BTN_RESET);

		/* LED pads -> GPIO function (active-low) */
		pinmux_set_field(0x00U, 25U, 2U, 3U);	/* p0-12 gpio0.13 POWER */
		pinmux_set_field(0x04U, 23U, 2U, 2U);	/* p1-9  gpio1.8  NET */
		pinmux_set_field(0x08U, 7U, 1U, 1U);	/* p2-5  gpio2.2  LOS */
		pinmux_set_field(0x10U, 5U, 1U, 1U);	/* p4-3  gpio3.15 PON */
		gpio_set_output(GPIO_SG350H_LED_POWER, 0);	/* on */
		gpio_set_output(GPIO_SG350H_LED_NET, 1);
		gpio_set_output(GPIO_SG350H_LED_LOS, 1);
		gpio_set_output(GPIO_SG350H_LED_PON, 1);
		return;
	}
#endif
#endif
	if (hw_is_g7611v2()) {
		static const uint32_t pinmux1_g7611v2[6] = {
			0x3e00c8e3U, 0x012db018U, 0x00fdd7efU,
			0x55000000U, 0x000000a5U, 0x000000fbU,
		};
		static const uint32_t btns_v2[3] = {
			GPIO_G7611V2_BTN_RESET, GPIO_G7611V2_BTN_WLAN, GPIO_G7611V2_BTN_WPS
		};
		for (i = 0; i < 6U; i++)
			mmio_w32(PINMUX1_BASE + (i * 4U), pinmux1_g7611v2[i]);
		gpio_set_output(GPIO_CHIP201_RST, 1);
		gpio_set_output(GPIO_G7611V2_LED_PON, 1);
		gpio_set_output(GPIO_G7611V2_LED_PHONE, 1);
		gpio_set_output(GPIO_G7611V2_LED_LOS, 1);
		gpio_set_output(GPIO_G7611V2_LED_WAN, 1);
		gpio_set_output(GPIO_G7611V2_LED_WLAN, 1);
		gpio_set_output(GPIO_G7611V2_LED_POWER, 0);
		for (i = 0; i < sizeof(btns_v2) / sizeof(btns_v2[0]); i++)
			gpio_set_dir_in(btns_v2[i]);
		return;
	}
	{
		static const uint32_t pinmux1_init[6] = {
			0x2000c8e3U, 0x012db018U, 0x00fc17eaU,
			0x5569b6dbU, 0x00000f05U, 0x000000fbU,
		};
		static const uint32_t btns[3] = {
			GPIO_BTN_RESET, GPIO_BTN_WLAN, GPIO_BTN_LED
		};
		for (i = 0; i < 6U; i++)
			mmio_w32(PINMUX1_BASE + (i * 4U), pinmux1_init[i]);
		gpio_set_output(GPIO_PHY_RST, 1);
		gpio_set_output(GPIO_CHIP201_RST, 1);
		gpio_set_output(GPIO_SR_DATA, 0);
		gpio_set_output(GPIO_SR_CLK, 0);
		gpio_set_output(GPIO_SR_LATCH, 1);
		gpio_set_output(GPIO_SR_RESET, 1);
		g_sr_shadow = 0xffffU;
		sr_gpio_flush();
		for (i = 0; i < sizeof(btns) / sizeof(btns[0]); i++)
			gpio_set_dir_in(btns[i]);
		return;
	}
#elif defined(SOC_ZX279132)
	/* Ensure PinMux1 GPIO/RGMII/MDIO pads match G7615/HX5-FM1Pro hardware before touching GPIOs */
	static const uint32_t pinmux1_init[6] = {
		0x1e00c8e7U, 0x096d8258U, 0x0007fbffU,
		0x5569b6dbU, 0x000007a5U, 0x000000fbU,
	};
	static const uint32_t btns[3] = {
		GPIO_BTN_RESET, GPIO_BTN_WLAN, GPIO_BTN_LED
	};
	for (i = 0; i < 6U; i++)
		mmio_w32(PINMUX1_BASE + (i * 4U), pinmux1_init[i]);
	/* Ensure external/internal PHYs are out of reset */
	gpio_set_output(GPIO_PHY_RST, 1);
	for (i = 0; i < sizeof(btns) / sizeof(btns[0]); i++)
		gpio_set_dir_in(btns[i]);
#else
	static const uint32_t btns[3] = {
		GPIO_BTN_RESET, GPIO_BTN_WLAN, GPIO_BTN_LED
	};
	mmio_w32(LSP0CRPM_BASE + 0x40U, mmio_r32(LSP0CRPM_BASE + 0x40U) | 0x1U);
	for (i = 0; i < sizeof(btns) / sizeof(btns[0]); i++)
		gpio_set_dir_in(btns[i]);
#endif
}

int gpio_get(uint32_t pin)
{
	uint32_t b = pin >> 4;
	uint32_t m = 1U << (pin & 15U);
	return (mmio_r32(GPIO_IN_VAL(b)) & m) ? 1 : 0;
}

int recovery_button_pressed(void)
{
#if defined(SOC_SG350H)
#if defined(SOC_SG679Z)
	/* SG679Z: single Reset key on gpio0.0 (active-low). */
	if (g_sg350h_btn_ok && gpio_get(GPIO_SG679Z_BTN_RESET) == 0)
		return (int)GPIO_SG679Z_BTN_RESET;
	return -1;
#else
	/* SG350H has a single Reset key on gpio0.0 (pinctrl pin14, active-low).
	 * Reading is only valid when the pinmux field was claimed and DIR is
	 * input; gpio_init() takes care of both. */
	if (g_sg350h_btn_ok && gpio_get(GPIO_SG350H_BTN_RESET) == 0)
		return (int)GPIO_SG350H_BTN_RESET;
#if defined(SOC_SG679Z)
	/* SG679Z: WLAN (gpio1.6) and WPS (gpio1.7) are active-low too and
	 * open the same recovery window as Reset, like the G7615 boards. */
	if (g_sg350h_btn_ok && gpio_get(GPIO_SG679Z_BTN_WLAN) == 0)
		return (int)GPIO_SG679Z_BTN_WLAN;
	if (g_sg350h_btn_ok && gpio_get(GPIO_SG679Z_BTN_WPS) == 0)
		return (int)GPIO_SG679Z_BTN_WPS;
#endif
	return -1;
#endif
#else
#if defined(SOC_ZX279133)
	if (hw_is_g7611v2()) {
		if (gpio_get(GPIO_G7611V2_BTN_RESET) == 0)
			return (int)GPIO_G7611V2_BTN_RESET;
		if (gpio_get(GPIO_G7611V2_BTN_WLAN) == 0)
			return (int)GPIO_G7611V2_BTN_WLAN;
		if (gpio_get(GPIO_G7611V2_BTN_WPS) == 0)
			return (int)GPIO_G7611V2_BTN_WPS;
		return -1;
	}
#endif
	if (gpio_get(GPIO_BTN_RESET) == 0)
		return (int)GPIO_BTN_RESET;
	if (gpio_get(GPIO_BTN_WLAN) == 0)
		return (int)GPIO_BTN_WLAN;
	if (gpio_get(GPIO_BTN_LED) == 0)
		return (int)GPIO_BTN_LED;
	return -1;
#endif
}

void gpio_set_output(uint32_t pin, int high)
{
	uint32_t b = pin >> 4;
	uint32_t m = 1U << (pin & 15U);
	mmio_w32(GPIO_DIR(b), mmio_r32(GPIO_DIR(b)) | m);
	if (high)
		mmio_w32(GPIO_OUT_SET(b), m);
	else
		mmio_w32(GPIO_OUT_CLR(b), m);
}

void led_set(uint32_t pin, int on)
{
#if defined(SOC_SG350H)
#if defined(SOC_SG679Z)
	/* SG679Z front-panel LEDs: direct GPIOs, active-low. */
	{
		uint32_t mapped;
		if (pin == GPIO_LED_POWER)
			mapped = GPIO_SG679Z_LED_POWER;
		else if (pin == GPIO_LED_FAULT || pin == GPIO_LED_LOS)
			mapped = GPIO_SG679Z_LED_LOS;
		else if (pin == GPIO_LED_PON)
			mapped = GPIO_SG679Z_LED_PON;
		else if (pin == GPIO_LED_WAN)
			mapped = GPIO_SG679Z_LED_NET;
		else
			return;
		gpio_set_output(mapped, on ? 0 : 1);
		return;
	}
#else
	/* SG350H front-panel LEDs: direct GPIOs, active-low.  Map the generic
	 * BootWeb LED roles onto the four real lamps; WiFi/expander roles are
	 * not wired on this board. */
	{
		uint32_t mapped;

		if (pin == GPIO_LED_POWER)
			mapped = GPIO_SG350H_LED_POWER;
		else if (pin == GPIO_LED_FAULT || pin == GPIO_LED_LOS)
			mapped = GPIO_SG350H_LED_LOS;
		else if (pin == GPIO_LED_PON)
			mapped = GPIO_SG350H_LED_PON;
		else if (pin == GPIO_LED_WAN)
			mapped = GPIO_SG350H_LED_NET;
		else
			return;
		gpio_set_output(mapped, on ? 0 : 1);
		return;
	}
#endif
#else
#ifdef SOC_ZX279133
	if (hw_is_g7611v2()) {
		uint32_t mapped = pin;
		if (pin == GPIO_LED_FAULT || pin == GPIO_LED_LOS)
			mapped = GPIO_G7611V2_LED_LOS;
		else if (pin == GPIO_LED_POWER)
			mapped = GPIO_G7611V2_LED_POWER;
		else if (pin == GPIO_LED_PON)
			mapped = GPIO_G7611V2_LED_PON;
		else if (pin == GPIO_LED_WAN)
			mapped = GPIO_G7611V2_LED_WAN;
		else if (pin == GPIO_LED_WLAN)
			mapped = GPIO_G7611V2_LED_WLAN;
		else if (pin & 0x100U)
			return;
		gpio_set_output(mapped, on ? 0 : 1);
		return;
	}
	if (pin & 0x100U) {
		uint32_t bit = pin & 0xfU;
		if (on)
			g_sr_shadow &= (uint16_t)~(1U << bit);
		else
			g_sr_shadow |= (uint16_t)(1U << bit);
		sr_gpio_flush();
		return;
	}
	if (pin == GPIO_LED_FAULT) {
		gpio_set_output(GPIO_LED_FAULT, on ? 0 : 1);
		if (on)
			gpio_set_output(GPIO_LED_POWER, 1);
		led_set(GPIO_LED_LOS, on);
		return;
	}
	if (pin == GPIO_LED_POWER) {
		if (on)
			gpio_set_output(GPIO_LED_FAULT, 1);
		gpio_set_output(GPIO_LED_POWER, on ? 0 : 1);
		return;
	}
#endif
	/* LEDs are active-low */
	gpio_set_output(pin, on ? 0 : 1);
#endif
}

void soc_reset(void)
{
	bprintf("[BootWeb] Rebooting SoC...\n");
	uart_flush();
	mdelay(20);
#if defined(SOC_ZX279132) || defined(SOC_ZX279133)
	mmio_w32(TOPCRM_BASE + 0x204U, 1U);
#else
	mmio_w32(TOPCRM_BASE + 0x04U, 0x103U);
	mmio_w32(TOPCRM_BASE + 0x48U, 0x1U);
#endif
	for (;;)
		mdelay(100);
}

/* ---------- CRC32 ---------- */
uint32_t crc32_ubi_raw(uint32_t init, const void *data, size_t len)
{
	const uint8_t *p = (const uint8_t *)data;
	uint32_t crc = init;
	size_t i;
	int b;

	for (i = 0; i < len; i++) {
		crc ^= p[i];
		for (b = 0; b < 8; b++)
			crc = (crc & 1U) ? ((crc >> 1) ^ 0xedb88320U) : (crc >> 1);
	}
	return crc;
}

uint32_t crc32_ieee(const void *data, size_t len)
{
	return crc32_ubi_raw(0xffffffffU, data, len) ^ 0xffffffffU;
}

static inline uint32_t sha1_rol32(uint32_t v, unsigned n)
{
	return (v << n) | (v >> (32U - n));
}

static void sha1_transform(uint32_t state[5], const uint8_t block[64])
{
	uint32_t w[80];
	uint32_t a, b, c, d, e;
	unsigned i;

	for (i = 0; i < 16U; i++)
		w[i] = be32_r(block + i * 4U);
	for (i = 16U; i < 80U; i++)
		w[i] = sha1_rol32(w[i - 3U] ^ w[i - 8U] ^ w[i - 14U] ^ w[i - 16U], 1U);

	a = state[0];
	b = state[1];
	c = state[2];
	d = state[3];
	e = state[4];

	for (i = 0; i < 80U; i++) {
		uint32_t f, k, tmp;
		if (i < 20U) {
			f = (b & c) | ((~b) & d);
			k = 0x5a827999U;
		} else if (i < 40U) {
			f = b ^ c ^ d;
			k = 0x6ed9eba1U;
		} else if (i < 60U) {
			f = (b & c) | (b & d) | (c & d);
			k = 0x8f1bbcdcU;
		} else {
			f = b ^ c ^ d;
			k = 0xca62c1d6U;
		}
		tmp = sha1_rol32(a, 5U) + f + e + k + w[i];
		e = d;
		d = c;
		c = sha1_rol32(b, 30U);
		b = a;
		a = tmp;
	}

	state[0] += a;
	state[1] += b;
	state[2] += c;
	state[3] += d;
	state[4] += e;
}

void sha1_sum(const void *data, size_t len, uint8_t out[20])
{
	const uint8_t *p = (const uint8_t *)data;
	uint32_t state[5] = {
		0x67452301U, 0xefcdab89U, 0x98badcfeU, 0x10325476U, 0xc3d2e1f0U
	};
	uint8_t blk[64];
	size_t rem = len;
	uint64_t bitlen = (uint64_t)len * 8ULL;
	unsigned i;

	while (rem >= 64U) {
		sha1_transform(state, p);
		p += 64U;
		rem -= 64U;
	}

	bw_memset(blk, 0, sizeof(blk));
	if (rem)
		bw_memcpy(blk, p, rem);
	blk[rem] = 0x80U;
	if (rem >= 56U) {
		sha1_transform(state, blk);
		bw_memset(blk, 0, sizeof(blk));
	}
	for (i = 0; i < 8U; i++)
		blk[56U + i] = (uint8_t)(bitlen >> (56U - i * 8U));
	sha1_transform(state, blk);

	for (i = 0; i < 5U; i++)
		be32_w(out + i * 4U, state[i]);
}

#if !defined(SOC_SG350H)
/* ---------- SPIFC + SPI-NAND ---------- */
#define SPIFC_START		(SPIFC_BASE + 0x04U)
#define SPIFC_ENABLE		(SPIFC_BASE + 0x08U)
#define SPIFC_FIFO_CTRL		(SPIFC_BASE + 0x0cU)
#define SPIFC_CMD_CFG		(SPIFC_BASE + 0x10U)
#define SPIFC_CMD_ATTR		(SPIFC_BASE + 0x14U)
#define SPIFC_XFER_LEN		(SPIFC_BASE + 0x18U)
#define SPIFC_ADDR		(SPIFC_BASE + 0x1cU)
#define SPIFC_OPCODE		(SPIFC_BASE + 0x20U)
#define SPIFC_INT_RAW		(SPIFC_BASE + 0x2cU)
#define SPIFC_INT_CLR		(SPIFC_BASE + 0x30U)
#define SPIFC_FIFO_STAT		(SPIFC_BASE + 0x34U)
#define SPIFC_FIFO_DATA		(SPIFC_BASE + 0x38U)

#define SPIFC_FIFO_CLR		0x1c440U
#define SPIFC_RX_CNT_MASK	(0x1fU << 8)
#define SPIFC_TX_FREE_MASK	(0x1fU << 16)

static int spifc_exec(uint8_t opcode, uint8_t addr_nbytes, uint32_t addr,
		      uint8_t dummy_nbytes, int dir_tx, const uint8_t *tx_buf,
		      uint8_t *rx_buf, uint32_t len)
{
	uint32_t cfg = 0, attr = 0, stat, i;

	if (!(mmio_r32(SPIFC_ENABLE) & 0x2U))
		mmio_w32(SPIFC_ENABLE, mmio_r32(SPIFC_ENABLE) | 0x1U);

	if (addr_nbytes) {
		cfg |= (1U << 4);
		attr |= ((uint32_t)(addr_nbytes - 1U) & 0x3U) << 5;
	}
	if (dummy_nbytes) {
		cfg |= (1U << 2);
		attr |= ((uint32_t)dummy_nbytes & 0x3fU) << 12;
	}
	if (len)
		cfg |= dir_tx ? (1U << 0) : (1U << 1);

	mmio_w32(SPIFC_CMD_ATTR, attr);
	mmio_w32(SPIFC_XFER_LEN, len ? (len - 1U) : 0U);
	mmio_w32(SPIFC_ADDR, addr);
	mmio_w32(SPIFC_OPCODE, opcode);
	mmio_w32(SPIFC_CMD_CFG, cfg);

	mmio_w32(SPIFC_FIFO_CTRL, mmio_r32(SPIFC_FIFO_CTRL) | SPIFC_FIFO_CLR);
	mmio_w32(SPIFC_INT_CLR, 0x3fU);
	mmio_w32(SPIFC_START, mmio_r32(SPIFC_START) | 0x1U);

	if (len) {
		uint32_t words = len >> 2;
		uint32_t rem = len & 3U;
		if (!dir_tx) {
			for (i = 0; i < words; i++) {
				uint32_t t = 500000U;
				while (!(mmio_r32(SPIFC_FIFO_STAT) & SPIFC_RX_CNT_MASK)) {
					if (!--t)
						return -1;
				}
				le32_w(rx_buf + (i << 2), mmio_r32(SPIFC_FIFO_DATA));
			}
			if (rem) {
				uint32_t t = 500000U;
				uint32_t w;
				while (!(mmio_r32(SPIFC_FIFO_STAT) & SPIFC_RX_CNT_MASK)) {
					if (!--t)
						return -1;
				}
				w = mmio_r32(SPIFC_FIFO_DATA);
				bw_memcpy(rx_buf + (words << 2), &w, rem);
			}
		} else {
			for (i = 0; i < words; i++) {
				uint32_t t = 500000U;
				while (!(mmio_r32(SPIFC_FIFO_STAT) & SPIFC_TX_FREE_MASK)) {
					if (!--t)
						return -1;
				}
				mmio_w32(SPIFC_FIFO_DATA, le32_r(tx_buf + (i << 2)));
			}
			if (rem) {
				uint32_t t = 500000U;
				uint32_t w = 0xffffffffU;
				while (!(mmio_r32(SPIFC_FIFO_STAT) & SPIFC_TX_FREE_MASK)) {
					if (!--t)
						return -1;
				}
				bw_memcpy(&w, tx_buf + (words << 2), rem);
				mmio_w32(SPIFC_FIFO_DATA, w);
			}
		}
	}

	for (i = 0; i < 1000000U; i++) {
		stat = mmio_r32(SPIFC_INT_RAW);
		if (stat & 0x1U)
			return 0;
	}
	return -1;
}

static int spinand_get_feature(uint8_t reg, uint8_t *val)
{
	return spifc_exec(0x0f, 1, reg, 0, 0, NULL, val, 1);
}

static int spinand_set_feature(uint8_t reg, uint8_t val)
{
	return spifc_exec(0x1f, 1, reg, 0, 1, &val, NULL, 1);
}

static int spinand_write_enable(void)
{
	return spifc_exec(0x06, 0, 0, 0, 0, NULL, NULL, 0);
}

static int spinand_wait_ready(uint8_t *status_out)
{
	uint8_t st = 0;
	uint32_t i;
	for (i = 0; i < 200000U; i++) {
		if (spinand_get_feature(0xc0, &st) != 0)
			return -1;
		if (!(st & 0x01U)) {
			if (status_out)
				*status_out = st;
			return 0;
		}
		udelay(5);
	}
	return -1;
}

static int spinand_load_page_to_cache(uint32_t page_idx, uint8_t *status_out)
{
	if (spifc_exec(0x13, 3, page_idx, 0, 0, NULL, NULL, 0) != 0)
		return -1;
	return spinand_wait_ready(status_out);
}
#endif

static int g_allow_mtd_restore_write;

void nand_set_restore_unlock(int allow)
{
	g_allow_mtd_restore_write = allow ? 1 : 0;
}

static int is_writable_block(uint32_t block)
{
	/* Bootrom + RSA-signed U-Boot code blocks (< MTD1_ENV_START_BLK) are NEVER writable */
	if (block < MTD1_ENV_START_BLK || block >= NAND_TOTAL_BLOCKS)
		return 0;
#if defined(SOC_SG350H)
	/* GN25L95_datas (PON BOSA calibration) must never be erased or written,
	 * even with restore-unlock enabled. */
#if defined(SOC_SG679Z)
	if (block >= 2032U)	/* SG679Z: 0x0fe00000..0x10000000 = 2 MiB */
#else
	if (block >= 2040U)	/* SG350H: 0x0ff00000..0x10000000 = 1 MiB */
#endif
		return 0;
#endif
	if (block >= MTD1_ENV_START_BLK && block < MTD1_ENV_START_BLK + MTD1_ENV_NR_BLKS)
		return 1;
	if (block >= MTD6_MW_START_BLK && block < MTD6_MW_START_BLK + MTD6_MW_NR_BLKS)
		return 1;
	if (block >= UBI_PART_START_BLK && block < UBI_PART_START_BLK + UBI_PART_NR_BLKS)
		return 1;
	if (g_allow_mtd_restore_write &&
	    block >= (hw_is_f7610m0() ? 332U : UBI_PART_START_BLK))
		return 1;
	return 0;
}

#if defined(SOC_SG350H)
/* ---------- ZX279133 Denali parallel NAND (SG350H) ----------
 * SG350H uses the ZXIC Denali NAND controller at 0x01000000 (register
 * interface) with its command/data interface at 0x01080000.  The flash is a
 * raw 8-bit parallel SLC NAND (Toshiba TC58BVG1S3HTA00: 2 KiB page + 64 B OOB,
 * 128 KiB erase block), NOT SPI-NAND, so the SPIFC driver used on the other
 * ZX279133 boards cannot talk to it.
 *
 * Controller setup mirrors the mainline Linux "denali" driver plus the ZXIC
 * quirks (no DMA, hardware ECC fixup, ECC geometry 512 B step / 4-bit BCH /
 * 8 ECC bytes per step, 2 OOB bytes skipped for the bad-block marker).  OEM
 * U-Boot has already clocked and timed the controller; nand_init() only
 * reports the timing registers and restores known-good OEM values if the
 * controller came out of reset unprogrammed.
 */
#define DN_REG_BASE			0x01000000UL
#define DN_HOST_BASE			0x01080000UL

#define DN_REG_DEVICE_RESET		0x000U
#define DN_REG_TRANSFER_SPARE		0x010U
#define DN_REG_RB_PIN_ENABLED		0x060U
#define DN_REG_CHIP_EN_DONT_CARE	0x0d0U
#define DN_REG_ECC_ENABLE		0x0e0U
#define DN_REG_GLOBAL_INT_EN		0x0f0U
/* Bus timing registers (standard Denali layout, see mainline denali.h). */
#define DN_REG_TWHR2_AND_WE_2_RE	0x100U
#define DN_REG_TCWAW_AND_ADDR_2_DATA	0x110U
#define DN_REG_RE_2_WE			0x120U
#define DN_REG_ACC_CLKS			0x130U
#define DN_REG_PAGES_PER_BLOCK		0x150U
#define DN_REG_DEVICE_WIDTH		0x160U
#define DN_REG_DEVICE_MAIN_SIZE		0x170U
#define DN_REG_DEVICE_SPARE_SIZE	0x180U
#define DN_REG_TWO_ROW_ADDR_CYCLES	0x190U
#define DN_REG_ECC_CORRECTION		0x1b0U
#define DN_REG_RDWR_EN_LO_CNT		0x1f0U
#define DN_REG_RDWR_EN_HI_CNT		0x200U
#define DN_REG_CS_SETUP_CNT		0x220U
#define DN_REG_SPARE_AREA_SKIP		0x230U
#define DN_REG_SPARE_AREA_MARKER	0x240U
#define DN_REG_DEVICES_CONNECTED	0x250U
#define DN_REG_WRITE_PROTECT		0x280U
#define DN_REG_RE_2_RE			0x290U
#define DN_REG_REVISION			0x370U

#define DN_WE_2_RE_MASK			0x3fU	/* TWHR2_AND_WE_2_RE[5:0] */
#define DN_ADDR_2_DATA_MASK		0x3fU	/* [5:0], fits old and new IP */
#define DN_RE_2_WE_MASK			0x3fU
#define DN_ACC_CLKS_MASK		0x0fU
#define DN_RDWR_EN_LO_MASK		0x1fU
#define DN_RDWR_EN_HI_MASK		0x1fU
#define DN_CS_SETUP_MASK		0x1fU
#define DN_RE_2_RE_MASK			0x3fU
#define DN_REG_FEATURES			0x3f0U
#define DN_REG_INTR_STATUS(b)		(0x410U + (uint32_t)(b) * 0x50U)
#define DN_REG_INTR_EN(b)		(0x420U + (uint32_t)(b) * 0x50U)
#define DN_REG_CFG_DATA_BLOCK		0x6b0U
#define DN_REG_CFG_LAST_DATA_BLOCK	0x6c0U
#define DN_REG_CFG_NUM_DATA_BLOCKS	0x6d0U

#define DN_INTR_ECC_UNCOR		(1U << 0)
#define DN_INTR_TIME_OUT		(1U << 3)
#define DN_INTR_PROGRAM_FAIL		(1U << 4)
#define DN_INTR_ERASE_FAIL		(1U << 5)
#define DN_INTR_PROGRAM_COMP		(1U << 7)
#define DN_INTR_ERASE_COMP		(1U << 8)
#define DN_INTR_LOCKED_BLK		(1U << 10)
#define DN_INTR_INT_ACT			(1U << 12)
#define DN_INTR_PAGE_XFER_INC		(1U << 15)
#define DN_INTR_ERASED_PAGE		(1U << 16)

#define DN_MAP01			(1U << 26)
#define DN_MAP10			(2U << 26)
#define DN_MAP11			(3U << 26)
#define DN_MAP11_CMD			(DN_MAP11 | 0U)
#define DN_MAP11_ADDR			(DN_MAP11 | 1U)
#define DN_MAP11_DATA			(DN_MAP11 | 2U)
#define DN_ERASE_CMD			0x01U

#define DN_PAGE_SIZE			2048U
#if defined(SOC_SG679Z)
#define DN_OOB_SIZE			128U	/* ZENTEL 256 MiB: 2048+128 B OOB */
#else
#define DN_OOB_SIZE			64U	/* Toshiba TC58BVG1S3HTA00: 2048+64 B OOB */
#endif
#define DN_PAGES_PER_BLK		64U
#define DN_ECC_STEPS			4U
#define DN_ECC_STEP_SIZE		512U

static uint8_t g_dn_indexed;
static uint8_t g_dn_nbanks;
static uint8_t g_dn_ready;
static uint8_t g_dn_selected;		/* dn_select() geometry already programmed */
static uint8_t g_dn_ecc_state = 0xffU;	/* cached DN_REG_ECC_ENABLE value */
static uint8_t g_dn_spare_state = 0xffU;	/* cached DN_REG_TRANSFER_SPARE value */

/* Throughput accounting (milliseconds per op type).  The Denali path is pure
 * PIO, so a periodic summary next to the rebuild progress shows whether the
 * time goes into NAND array waits (erase/program/load) or into controller and
 * PIO overhead.  Printed every DN_TIMING_WINDOW operations. */
#define DN_TIMING_WINDOW		256U
static uint32_t g_dn_t_rd, g_dn_t_er, g_dn_t_wr, g_dn_t_bad;
static uint32_t g_dn_n_rd, g_dn_n_er, g_dn_n_wr, g_dn_n_bad;
static uint32_t g_dn_n_ops;

static void dn_timing_account(uint32_t *t_ms, uint32_t *n, uint64_t t0)
{
	*t_ms += (uint32_t)(get_time_ms() - t0);
	(*n)++;
	if (++g_dn_n_ops >= DN_TIMING_WINDOW) {
		bprintf("[NAND] Denali timing: rd %u/%u ms, erase %u/%u ms, wr %u/%u ms, bad %u/%u ms\n",
			g_dn_t_rd, g_dn_n_rd, g_dn_t_er, g_dn_n_er,
			g_dn_t_wr, g_dn_n_wr, g_dn_t_bad, g_dn_n_bad);
		g_dn_t_rd = 0U;
		g_dn_t_er = 0U;
		g_dn_t_wr = 0U;
		g_dn_t_bad = 0U;
		g_dn_n_rd = 0U;
		g_dn_n_er = 0U;
		g_dn_n_wr = 0U;
		g_dn_n_bad = 0U;
		g_dn_n_ops = 0U;
	}
}

static uint32_t dn_reg_r(uint32_t off)
{
	return mmio_r32(DN_REG_BASE + off);
}

static void dn_reg_w(uint32_t off, uint32_t val)
{
	mmio_w32(DN_REG_BASE + off, val);
}

static uint32_t dn_host_r(uint32_t addr)
{
	if (g_dn_indexed) {
		mmio_w32(DN_HOST_BASE + 0x00U, addr);
		return mmio_r32(DN_HOST_BASE + 0x10U);
	}
	return mmio_r32(DN_HOST_BASE + addr);
}

static void dn_host_w(uint32_t addr, uint32_t val)
{
	if (g_dn_indexed) {
		mmio_w32(DN_HOST_BASE + 0x00U, addr);
		mmio_w32(DN_HOST_BASE + 0x10U, val);
	} else {
		mmio_w32(DN_HOST_BASE + addr, val);
	}
}

static void dn_clear_irq(void)
{
	dn_reg_w(DN_REG_INTR_STATUS(0U), 0xffffffffU);
}

static uint32_t dn_wait_irq_lim(uint32_t mask, uint32_t max_iter)
{
	uint32_t i, st;

	for (i = 0; i < max_iter; i++) {
		st = dn_reg_r(DN_REG_INTR_STATUS(0U));
		if (st & mask)
			return st;
		if ((i & 0x3fU) == 0x3fU)
			udelay(1);
	}
	return 0;
}

static uint32_t dn_wait_irq(uint32_t mask)
{
	return dn_wait_irq_lim(mask, 2000000U);
}

static void dn_select(void)
{
	if (g_dn_selected)
		return;
	dn_reg_w(DN_REG_PAGES_PER_BLOCK, DN_PAGES_PER_BLK);
	dn_reg_w(DN_REG_DEVICE_WIDTH, 0U);
	dn_reg_w(DN_REG_DEVICE_MAIN_SIZE, DN_PAGE_SIZE);
	dn_reg_w(DN_REG_DEVICE_SPARE_SIZE, DN_OOB_SIZE);
	dn_reg_w(DN_REG_TWO_ROW_ADDR_CYCLES, 0U);	/* 3 row address cycles */
	dn_reg_w(DN_REG_ECC_CORRECTION, (1U << 16) | 4U);	/* erase thr=1, 4-bit */
	dn_reg_w(DN_REG_CFG_DATA_BLOCK, DN_ECC_STEP_SIZE);
	dn_reg_w(DN_REG_CFG_LAST_DATA_BLOCK, DN_ECC_STEP_SIZE);
	dn_reg_w(DN_REG_CFG_NUM_DATA_BLOCKS, DN_ECC_STEPS);
	g_dn_selected = 1U;
}

static void dn_set_ecc(uint32_t on)
{
	uint8_t v = on ? 1U : 0U;

	if (g_dn_ecc_state != v) {
		dn_reg_w(DN_REG_ECC_ENABLE, v);
		g_dn_ecc_state = v;
	}
}

static void dn_set_spare(uint32_t on)
{
	uint8_t v = on ? 1U : 0U;

	if (g_dn_spare_state != v) {
		dn_reg_w(DN_REG_TRANSFER_SPARE, v);
		g_dn_spare_state = v;
	}
}

/*
 * Denali bus timing check.
 *
 * The OEM U-Boot that chain-loads BootWeb programs the Denali timing
 * registers before jumping here, and those values are the ones proven to
 * work on real SG350H hardware (rev 0x0500, measured):
 *
 *   ACC_CLKS=4  RDWR_EN_LO=7  RDWR_EN_HI=3  RE_2_WE=20  RE_2_RE=20
 *   WE_2_RE=50  ADDR_2_DATA=40  CS_SETUP=6
 *
 * Tightening them to the TC58BVG1S3HTA00 datasheet minimum assuming the
 * 100 MHz nand_xclk fixed-clock (ACC=4 LO=2 HI=1 RE_2_WE=3 RE_2_RE=6
 * WE_2_RE=6 ADDR_2_DATA=7 CS=0) made READ ID succeed but the first page
 * read stall the controller, so the real clk_x is evidently faster than
 * the DTS value or the ZX IP needs extra margin.  Do not derive timing
 * from the datasheet here.
 *
 * Policy: only report the live registers.  If the controller was reset
 * and every field reads back 0 (never programmed), restore the known-good
 * OEM values above.  Non-timing bits of shared registers are preserved.
 */
static void dn_timing_init(void)
{
	uint32_t cur_acc, cur_lo, cur_hi, cur_re2we, cur_re2re, cur_we2re;
	uint32_t cur_a2d, cur_cs, v;

	cur_we2re = dn_reg_r(DN_REG_TWHR2_AND_WE_2_RE) & DN_WE_2_RE_MASK;
	cur_a2d = dn_reg_r(DN_REG_TCWAW_AND_ADDR_2_DATA) & DN_ADDR_2_DATA_MASK;
	cur_re2we = dn_reg_r(DN_REG_RE_2_WE) & DN_RE_2_WE_MASK;
	cur_acc = dn_reg_r(DN_REG_ACC_CLKS) & DN_ACC_CLKS_MASK;
	cur_lo = dn_reg_r(DN_REG_RDWR_EN_LO_CNT) & DN_RDWR_EN_LO_MASK;
	cur_hi = dn_reg_r(DN_REG_RDWR_EN_HI_CNT) & DN_RDWR_EN_HI_MASK;
	cur_cs = dn_reg_r(DN_REG_CS_SETUP_CNT) & DN_CS_SETUP_MASK;
	cur_re2re = dn_reg_r(DN_REG_RE_2_RE) & DN_RE_2_RE_MASK;

	bprintf("[NAND] Denali timing: acc=%u lo=%u hi=%u re2we=%u re2re=%u we2re=%u addr2data=%u cs=%u\n",
		cur_acc, cur_lo, cur_hi, cur_re2we, cur_re2re, cur_we2re,
		cur_a2d, cur_cs);

	if (cur_acc != 0U && cur_lo != 0U && cur_hi != 0U &&
	    cur_re2we != 0U && cur_re2re != 0U && cur_we2re != 0U &&
	    cur_a2d != 0U)
		return;		/* OEM timing present, keep it */

	bprintf("[NAND] Denali timing: registers unprogrammed, restoring OEM values\n");

	v = dn_reg_r(DN_REG_TWHR2_AND_WE_2_RE);
	v = (v & ~DN_WE_2_RE_MASK) | 50U;
	dn_reg_w(DN_REG_TWHR2_AND_WE_2_RE, v);

	v = dn_reg_r(DN_REG_TCWAW_AND_ADDR_2_DATA);
	v = (v & ~DN_ADDR_2_DATA_MASK) | 40U;
	dn_reg_w(DN_REG_TCWAW_AND_ADDR_2_DATA, v);

	v = dn_reg_r(DN_REG_RE_2_WE);
	v = (v & ~DN_RE_2_WE_MASK) | 20U;
	dn_reg_w(DN_REG_RE_2_WE, v);

	v = dn_reg_r(DN_REG_ACC_CLKS);
	v = (v & ~DN_ACC_CLKS_MASK) | 4U;
	dn_reg_w(DN_REG_ACC_CLKS, v);

	v = dn_reg_r(DN_REG_RDWR_EN_LO_CNT);
	v = (v & ~DN_RDWR_EN_LO_MASK) | 7U;
	dn_reg_w(DN_REG_RDWR_EN_LO_CNT, v);

	v = dn_reg_r(DN_REG_RDWR_EN_HI_CNT);
	v = (v & ~DN_RDWR_EN_HI_MASK) | 3U;
	dn_reg_w(DN_REG_RDWR_EN_HI_CNT, v);

	v = dn_reg_r(DN_REG_CS_SETUP_CNT);
	v = (v & ~DN_CS_SETUP_MASK) | 6U;
	dn_reg_w(DN_REG_CS_SETUP_CNT, v);

	v = dn_reg_r(DN_REG_RE_2_RE);
	v = (v & ~DN_RE_2_RE_MASK) | 20U;
	dn_reg_w(DN_REG_RE_2_RE, v);

	bprintf("[NAND] Denali timing restored: acc=%u lo=%u hi=%u re2we=%u re2re=%u we2re=%u addr2data=%u cs=%u\n",
		dn_reg_r(DN_REG_ACC_CLKS) & DN_ACC_CLKS_MASK,
		dn_reg_r(DN_REG_RDWR_EN_LO_CNT) & DN_RDWR_EN_LO_MASK,
		dn_reg_r(DN_REG_RDWR_EN_HI_CNT) & DN_RDWR_EN_HI_MASK,
		dn_reg_r(DN_REG_RE_2_WE) & DN_RE_2_WE_MASK,
		dn_reg_r(DN_REG_RE_2_RE) & DN_RE_2_RE_MASK,
		dn_reg_r(DN_REG_TWHR2_AND_WE_2_RE) & DN_WE_2_RE_MASK,
		dn_reg_r(DN_REG_TCWAW_AND_ADDR_2_DATA) & DN_ADDR_2_DATA_MASK,
		dn_reg_r(DN_REG_CS_SETUP_CNT) & DN_CS_SETUP_MASK);
}

static void dn_cmd(uint8_t cmd)
{
	dn_host_w(DN_MAP11_CMD, cmd);
}

static void dn_addr(const uint8_t *a, uint32_t n)
{
	uint32_t i;

	for (i = 0; i < n; i++)
		dn_host_w(DN_MAP11_ADDR, a[i]);
}

static void dn_page_addr(uint32_t col, uint32_t page_idx)
{
	uint8_t a[5];

	a[0] = (uint8_t)(col & 0xffU);
	a[1] = (uint8_t)((col >> 8) & 0xffU);
	a[2] = (uint8_t)(page_idx & 0xffU);
	a[3] = (uint8_t)((page_idx >> 8) & 0xffU);
	a[4] = (uint8_t)((page_idx >> 16) & 0xffU);
	dn_addr(a, 5U);
}

int nand_init(uint8_t id_out[4])
{
	uint32_t features, rev, i;

	features = dn_reg_r(DN_REG_FEATURES);
	rev = dn_reg_r(DN_REG_REVISION);
	rev = ((rev & 0xffU) << 8) | ((rev >> 8) & 0xffU);

	g_dn_nbanks = (uint8_t)(1U << (features & 0x3U));
	if (rev < 0x0501U)
		g_dn_nbanks <<= 1;
	if (g_dn_nbanks == 0U)
		g_dn_nbanks = 1U;
	g_dn_indexed = (features & (1U << 11)) ? 1U : 0U;

	g_dn_selected = 0U;
	g_dn_ecc_state = 0xffU;
	g_dn_spare_state = 0xffU;

	dn_reg_w(DN_REG_SPARE_AREA_SKIP, 2U);
	dn_set_spare(0U);
	dn_reg_w(DN_REG_RB_PIN_ENABLED, (1U << g_dn_nbanks) - 1U);
	dn_reg_w(DN_REG_CHIP_EN_DONT_CARE, 1U);
	dn_set_ecc(1U);
	dn_reg_w(DN_REG_SPARE_AREA_MARKER, 0xffffU);
	dn_reg_w(DN_REG_WRITE_PROTECT, 1U);
	dn_clear_irq();
	for (i = 0; i < g_dn_nbanks; i++)
		dn_reg_w(DN_REG_INTR_EN(i), 0U);
	dn_reg_w(DN_REG_GLOBAL_INT_EN, 0U);

	if (dn_reg_r(DN_REG_DEVICES_CONNECTED) == 0U)
		dn_reg_w(DN_REG_DEVICES_CONNECTED, 1U);

	dn_select();
	dn_timing_init();

	bw_memset(id_out, 0, 4U);
	dn_clear_irq();
	dn_cmd(0x90U);
	dn_host_w(DN_MAP11_ADDR, 0x00U);
	for (i = 0; i < 4U; i++)
		id_out[i] = (uint8_t)dn_host_r(DN_MAP11_DATA);

	bprintf("[NAND] Denali parallel NAND: ID=%02x %02x %02x %02x rev=0x%04x feat=0x%08x banks=%u %s\n",
		id_out[0], id_out[1], id_out[2], id_out[3],
		(unsigned)rev, (unsigned)features, (unsigned)g_dn_nbanks,
		g_dn_indexed ? "indexed" : "direct");

	if (id_out[0] == 0xffU && id_out[1] == 0xffU) {
		bprintf("[NAND] Denali: READ ID failed, NAND not usable\n");
		g_dn_ready = 0U;
		return -1;
	}
	g_dn_ready = 1U;

	/* Read-only boot self-test: one page read of the boot block (safe, never
	 * written) so the serial log immediately shows the per-page cost. */
	{
		static uint8_t tpg[NAND_PAGE_SIZE];
		uint64_t t0 = get_time_ms();
		int rc = nand_read_page(0U, 0U, tpg);

		bprintf("[NAND] Denali selftest: read blk0 pg0 rc=%d in %u ms\n",
			rc, (unsigned)(get_time_ms() - t0));
		g_dn_t_rd = 0U;
		g_dn_t_er = 0U;
		g_dn_t_wr = 0U;
		g_dn_t_bad = 0U;
		g_dn_n_rd = 0U;
		g_dn_n_er = 0U;
		g_dn_n_wr = 0U;
		g_dn_n_bad = 0U;
		g_dn_n_ops = 0U;
	}
	return 0;
}

static int dn_block_is_bad(uint32_t block)
{
	uint8_t bbm = 0xffU;
	uint32_t page_idx, st;

	if (!g_dn_ready || block >= NAND_TOTAL_BLOCKS)
		return 1;
	page_idx = block * DN_PAGES_PER_BLK;

	dn_select();
	dn_set_ecc(1U);
	dn_set_spare(0U);
	dn_clear_irq();
	dn_cmd(0x00U);
	dn_page_addr(DN_PAGE_SIZE, page_idx);
	dn_cmd(0x30U);
	st = dn_wait_irq(DN_INTR_INT_ACT | DN_INTR_TIME_OUT);
	if (!(st & DN_INTR_INT_ACT))
		return 1;
	bbm = (uint8_t)dn_host_r(DN_MAP11_DATA);
	return bbm != 0xffU;
}

int nand_block_is_bad(uint32_t block)
{
	uint64_t t0 = get_time_ms();
	int rc = dn_block_is_bad(block);

	dn_timing_account(&g_dn_t_bad, &g_dn_n_bad, t0);
	return rc;
}

static int dn_read_page(uint32_t block, uint32_t page, uint8_t *buf)
{
	uint32_t page_idx, st, i, w, addr;

	if (!g_dn_ready || block >= NAND_TOTAL_BLOCKS || page >= DN_PAGES_PER_BLK)
		return -1;
	page_idx = block * DN_PAGES_PER_BLK + page;

	dn_select();
	dn_set_ecc(1U);
	dn_set_spare(0U);
	dn_clear_irq();

	dn_cmd(0x00U);
	dn_page_addr(0U, page_idx);
	dn_cmd(0x30U);
	st = dn_wait_irq(DN_INTR_INT_ACT | DN_INTR_TIME_OUT);
	if (!(st & DN_INTR_INT_ACT)) {
		bprintf("[NAND] Denali read timeout blk=%u pg=%u st=0x%08x\n",
			block, page, (unsigned)st);
		return -1;
	}

	dn_clear_irq();
	addr = DN_MAP01 | page_idx;
	for (i = 0; i < DN_PAGE_SIZE / 4U; i++) {
		w = dn_host_r(addr);
		bw_memcpy(buf + i * 4U, &w, 4U);
	}
	st = dn_wait_irq(DN_INTR_PAGE_XFER_INC | DN_INTR_TIME_OUT);
	if (!(st & DN_INTR_PAGE_XFER_INC)) {
		bprintf("[NAND] Denali PIO read timeout blk=%u pg=%u st=0x%08x\n",
			block, page, (unsigned)st);
		return -1;
	}
	if (st & DN_INTR_ERASED_PAGE) {
		bw_memset(buf, 0xff, DN_PAGE_SIZE);
		return 0;
	}
	if (st & DN_INTR_ECC_UNCOR) {
		/* OEM Linux-written pages (jffs2 / plugin data in wlan..phoneapp1)
		 * do not verify with the U-Boot ECC layout (U-Boot-written env and
		 * kernel1 pages do).  Fall back to a raw (ECC-disabled) reread of
		 * the main area so backups and scans still see the payload instead
		 * of 0xff. */
		dn_set_ecc(0U);
		dn_set_spare(0U);
		dn_clear_irq();
		dn_cmd(0x00U);
		dn_page_addr(0U, page_idx);
		dn_cmd(0x30U);
		st = dn_wait_irq(DN_INTR_INT_ACT | DN_INTR_TIME_OUT);
		if (!(st & DN_INTR_INT_ACT))
			return -1;
		dn_clear_irq();
		addr = DN_MAP01 | page_idx;
		for (i = 0; i < DN_PAGE_SIZE / 4U; i++) {
			w = dn_host_r(addr);
			bw_memcpy(buf + i * 4U, &w, 4U);
		}
		st = dn_wait_irq(DN_INTR_PAGE_XFER_INC | DN_INTR_TIME_OUT);
		if (!(st & DN_INTR_PAGE_XFER_INC))
			return -1;
		if (st & DN_INTR_ERASED_PAGE)
			bw_memset(buf, 0xff, DN_PAGE_SIZE);
		return 0;
	}
	return 0;
}

int nand_read_page(uint32_t block, uint32_t page, uint8_t *buf)
{
	uint64_t t0 = get_time_ms();
	int rc = dn_read_page(block, page, buf);

	dn_timing_account(&g_dn_t_rd, &g_dn_n_rd, t0);
	return rc;
}

static int dn_erase_block(uint32_t block)
{
	uint32_t st, page_idx;

	if (!g_dn_ready || block >= NAND_TOTAL_BLOCKS)
		return -1;
	if (!is_writable_block(block)) {
		bprintf("[NAND] REFUSE erase on protected blk=%u!\n", block);
		return -1;
	}

	dn_select();
	dn_set_ecc(1U);
	dn_clear_irq();
	page_idx = block * DN_PAGES_PER_BLK;
	dn_host_w(DN_MAP10 | page_idx, DN_ERASE_CMD);
	st = dn_wait_irq(DN_INTR_ERASE_COMP | DN_INTR_ERASE_FAIL |
			 DN_INTR_LOCKED_BLK | DN_INTR_TIME_OUT);
	if (!(st & DN_INTR_ERASE_COMP) ||
	    (st & (DN_INTR_ERASE_FAIL | DN_INTR_LOCKED_BLK | DN_INTR_TIME_OUT))) {
		bprintf("[NAND] Denali erase failed blk=%u st=0x%08x\n",
			block, (unsigned)st);
		return -1;
	}
	return 0;
}

int nand_erase_block(uint32_t block)
{
	uint64_t t0 = get_time_ms();
	int rc = dn_erase_block(block);

	dn_timing_account(&g_dn_t_er, &g_dn_n_er, t0);
	return rc;
}

static int dn_write_page(uint32_t block, uint32_t page, const uint8_t *buf)
{
	uint32_t page_idx, st, i, w, addr;

	if (!g_dn_ready || block >= NAND_TOTAL_BLOCKS || page >= DN_PAGES_PER_BLK)
		return -1;
	if (!is_writable_block(block)) {
		bprintf("[NAND] REFUSE write on protected blk=%u pg=%u!\n", block, page);
		return -1;
	}
	page_idx = block * DN_PAGES_PER_BLK + page;

	dn_select();
	dn_set_ecc(1U);
	dn_set_spare(0U);
	dn_clear_irq();

	dn_cmd(0x80U);
	dn_page_addr(0U, page_idx);

	dn_clear_irq();
	addr = DN_MAP01 | page_idx;
	for (i = 0; i < DN_PAGE_SIZE / 4U; i++) {
		bw_memcpy(&w, buf + i * 4U, 4U);
		dn_host_w(addr, w);
	}
	st = dn_wait_irq(DN_INTR_PROGRAM_COMP | DN_INTR_PROGRAM_FAIL | DN_INTR_TIME_OUT);
	if (!(st & DN_INTR_PROGRAM_COMP) ||
	    (st & (DN_INTR_PROGRAM_FAIL | DN_INTR_TIME_OUT))) {
		bprintf("[NAND] Denali program failed blk=%u pg=%u st=0x%08x\n",
			block, page, (unsigned)st);
		return -1;
	}

	dn_clear_irq();
	dn_cmd(0x10U);
	/*
	 * Program-confirm wait.  The array program was already acknowledged by
	 * PROGRAM_COMP above, so INT_ACT should follow within tPROG (<1 ms).
	 * If this IP never raises INT_ACT for the 0x10 command, the old
	 * unbounded 2M-iteration wait cost hundreds of milliseconds per page
	 * write (and per block during a UBI rebuild).  Probe once with a short
	 * bound, report it, and afterwards just sample the status.
	 */
	{
		static uint8_t no_int_act;
		uint32_t cst;

		if (no_int_act) {
			cst = dn_wait_irq_lim(DN_INTR_INT_ACT | DN_INTR_TIME_OUT, 256U);
		} else {
			uint64_t w0 = get_time_ms();

			cst = dn_wait_irq_lim(DN_INTR_INT_ACT | DN_INTR_TIME_OUT, 100000U);
			if (!(cst & DN_INTR_INT_ACT)) {
				no_int_act = 1U;
				bprintf("[NAND] Denali program-confirm: no INT_ACT after %u ms (st=0x%08x), not waiting for it again\n",
					(unsigned)(get_time_ms() - w0), (unsigned)cst);
			}
		}
	}
	return 0;
}

int nand_write_page(uint32_t block, uint32_t page, const uint8_t *buf)
{
	uint64_t t0 = get_time_ms();
	int rc = dn_write_page(block, page, buf);

	dn_timing_account(&g_dn_t_wr, &g_dn_n_wr, t0);
	return rc;
}
#else
static uint8_t g_nand_mfr;
static uint8_t g_nand_2plane;

static int is_two_plane_spinand(const uint8_t id[4])
{
	switch (id[0]) {
	case 0x2cU: /* Micron / ESMT M79A */
		return id[1] == 0x24U || id[1] == 0x25U ||
		       id[1] == 0x36U || id[1] == 0x9fU;
	case 0xc2U: /* Macronix */
		return id[1] == 0x20U || id[1] == 0x22U ||
		       id[1] == 0x24U || id[1] == 0xa0U ||
		       id[1] == 0xa4U;
	case 0x01U: /* SkyHigh */
		return id[1] == 0x25U || id[1] == 0x35U;
	case 0xe5U: /* Dosilicon */
		return id[1] == 0x72U || id[1] == 0x22U;
	case 0xbaU: /* Zetta */
		return id[1] == 0x72U;
	case 0xefU: /* Winbond W25N04KV */
		return id[1] == 0xaaU && id[2] == 0x23U;
	default:
		return 0;
	}
}

static inline uint32_t spinand_col(uint32_t block, uint32_t col)
{
	return g_nand_2plane ? (col | ((block & 1U) << 12)) : col;
}

int nand_init(uint8_t id_out[4])
{
	uint8_t cfg = 0;
	uint8_t need = 0x10U;

#if defined(SOC_ZX279132) || defined(SOC_ZX279133)
#ifdef SOC_ZX279133
	mmio_w32(TOPCRM_BASE + 0x38U, mmio_r32(TOPCRM_BASE + 0x38U) | (3U << 15));
#endif
	/* Enable SPIFC clocks and ensure CS0 is selected (bit 29 = 0) */
	mmio_w32(LSP0CRPM_BASE + 0x2cU, mmio_r32(LSP0CRPM_BASE + 0x2cU) | 0x13U);
	mmio_w32(LSP0CRPM_BASE + 0x3cU, mmio_r32(LSP0CRPM_BASE + 0x3cU) & ~0x20000000U);
#else
	/* Enable SPIFC wclk & pclk */
	mmio_w32(LSP0CRPM_BASE + 0x3cU, mmio_r32(LSP0CRPM_BASE + 0x3cU) | 0xc0U);
#endif
	udelay(10);

	bw_memset(id_out, 0, 4);
	if (spifc_exec(0x9f, 1, 0x00, 0, 0, NULL, id_out, 3) != 0)
		return -1;
	if (id_out[0] == 0x00U || id_out[0] == 0xffU) {
		if (spifc_exec(0x9f, 0, 0, 1, 0, NULL, id_out, 3) != 0)
			return -1;
	}
	g_nand_mfr = id_out[0];
	g_nand_2plane = (uint8_t)is_two_plane_spinand(id_out);
	if (g_nand_2plane)
		bprintf("[NAND] 2-plane SPI-NAND mode enabled (id=%02x %02x)\n",
			id_out[0], id_out[1]);

	/* Unlock all blocks & ensure internal ECC (and Winbond BUF=1) is enabled */
	if (id_out[0] == 0x01U && spinand_set_feature(0xa0, 0x02) != 0)
		return -1;
	if (spinand_set_feature(0xa0, 0x00) != 0)
		return -1;
	if (spinand_get_feature(0xb0, &cfg) != 0)
		return -1;
	if (id_out[0] == 0xefU)
		need = 0x18U;
	if ((cfg & need) != need)
		spinand_set_feature(0xb0, cfg | need);

	return 0;
}

int nand_block_is_bad(uint32_t block)
{
	uint8_t oob[4];
	uint32_t p;

	if (block >= NAND_TOTAL_BLOCKS)
		return 1;

	/* Check first 2 pages of the block for factory bad block marker */
	for (p = 0; p < 2; p++) {
		uint32_t page_idx = block * NAND_PAGES_PER_BLK + p;
		if (spinand_load_page_to_cache(page_idx, NULL) != 0)
			return 1;
		if (spifc_exec(0x03, 2, spinand_col(block, NAND_PAGE_SIZE), 1, 0, NULL, oob, 2) != 0)
			return 1;
		if (oob[0] != 0xffU)
			return 1;
	}
	return 0;
}

int nand_read_page(uint32_t block, uint32_t page, uint8_t *buf)
{
	uint8_t st = 0;
	uint32_t page_idx;

	if (block >= NAND_TOTAL_BLOCKS || page >= NAND_PAGES_PER_BLK)
		return -1;

	page_idx = block * NAND_PAGES_PER_BLK + page;
	if (spinand_load_page_to_cache(page_idx, &st) != 0)
		return -1;
	/* Micron 8-bit ECC (0x2c): bits[6:4] == 2 is uncorrectable; SkyHigh (0x01): bits[5:4] == 3 is uncorrectable */
	if (g_nand_mfr == 0x2cU) {
		if ((st & 0x70U) == 0x20U)
			bprintf("[NAND] warn: uncorrectable ECC blk=%u pg=%u st=0x%02x\n",
				block, page, st);
	} else if (g_nand_mfr == 0x01U) {
		if ((st & 0x30U) == 0x30U)
			bprintf("[NAND] warn: uncorrectable ECC blk=%u pg=%u st=0x%02x\n",
				block, page, st);
	} else if ((st & 0x30U) == 0x20U) {
		bprintf("[NAND] warn: uncorrectable ECC blk=%u pg=%u st=0x%02x\n",
			block, page, st);
	}

	return spifc_exec(0x03, 2, spinand_col(block, 0U), 1, 0, NULL, buf, NAND_PAGE_SIZE);
}

int nand_erase_block(uint32_t block)
{
	uint8_t st = 0;
	uint32_t row_addr;

	if (!is_writable_block(block)) {
		bprintf("[NAND] REFUSE erase on protected blk=%u!\n", block);
		return -1;
	}

	row_addr = block * NAND_PAGES_PER_BLK;
	if (spinand_write_enable() != 0)
		return -1;
	if (spifc_exec(0xd8, 3, row_addr, 0, 0, NULL, NULL, 0) != 0)
		return -1;
	if (spinand_wait_ready(&st) != 0)
		return -1;
	if (st & 0x04U) {
		bprintf("[NAND] E_FAIL blk=%u st=0x%02x\n", block, st);
		return -1;
	}
	return 0;
}

int nand_write_page(uint32_t block, uint32_t page, const uint8_t *buf)
{
	uint8_t st = 0;
	uint32_t row_addr;

	if (!is_writable_block(block) || page >= NAND_PAGES_PER_BLK) {
		bprintf("[NAND] REFUSE write on protected blk=%u pg=%u!\n", block, page);
		return -1;
	}

	row_addr = block * NAND_PAGES_PER_BLK + page;
	if (spinand_write_enable() != 0)
		return -1;
	if (spifc_exec(0x02, 2, spinand_col(block, 0U), 0, 1, buf, NULL, NAND_PAGE_SIZE) != 0)
		return -1;
	if (spifc_exec(0x10, 3, row_addr, 0, 0, NULL, NULL, 0) != 0)
		return -1;
	if (spinand_wait_ready(&st) != 0)
		return -1;
	if (st & 0x08U) {
		bprintf("[NAND] P_FAIL blk=%u pg=%u st=0x%02x\n", block, page, st);
		return -1;
	}
	return 0;
}
#endif

#if defined(SOC_ZX279133) || defined(SOC_ZX279132)
static int buf_contains_str(const void *hay, size_t hay_len, const char *needle)
{
	const uint8_t *h = (const uint8_t *)hay;
	size_t nlen = bw_strlen(needle);
	size_t i;

	if (nlen == 0U || hay_len < nlen)
		return 0;
	for (i = 0; i <= hay_len - nlen; i++) {
		if (bw_memcmp(h + i, needle, nlen) == 0)
			return 1;
	}
	return 0;
}
#endif

#if defined(SOC_ZX279133)
static const struct mtd_info_entry g_mtd_table_g7615av5[11] = {
	{ "u-boot",         0x0000000U, 0x0300000U },
	{ "others",         0x0300000U, 0x0200000U },
	{ "parameter_tags", 0x0500000U, 0x0200000U },
	{ "wlan",           0x0700000U, 0x0200000U },
	{ "usercfg",        0x0900000U, 0x0800000U },
	{ "middle",         0x1100000U, 0x0600000U },
	{ "kernel1",        0x1700000U, 0x3000000U },
	{ "kernel2",        0x4700000U, 0x3000000U },
	{ "osgi1",          0x7700000U, 0x2c00000U },
	{ "osgi2",          0xa300000U, 0x2c00000U },
	{ "plugin_data",    0xcf00000U, 0x3100000U },
};

/* SG350H (ZX279133 Star) mtd table — order follows U-Boot mtdparts, which is
 * NOT physical address order. Indices 7..12 (mtd8..mtd13) are inside the UBI
 * rebuild range; mtd14 GN25L95_datas is deliberately kept outside UBI. */
static const struct mtd_info_entry g_mtd_table_sg350h[14] = {
	{ "boot",           0x0000000U, 0x0200000U }, /* mtd1 */
	{ "parameter_tags", 0x04800000U, 0x0400000U }, /* mtd2 */
	{ "kernel0",        0x0200000U, 0x2000000U }, /* mtd3 */
	{ "middleware",     0x05400000U, 0x0400000U }, /* mtd4 */
	{ "usercfg",        0x04c00000U, 0x0800000U }, /* mtd5 */
	{ "kernel1",        0x02200000U, 0x2000000U }, /* mtd6 */
	{ "others",         0x04200000U, 0x0600000U }, /* mtd7 — OEM tag @+0 kept; BootWeb image @+0x100000; state @ tail */
	{ "wlan",           0x05800000U, 0x0400000U }, /* mtd8 — UBI start */
	{ "phoneapp0",      0x05c00000U, 0x0200000U }, /* mtd9 */
	{ "osgi0",          0x06000000U, 0x1e00000U }, /* mtd10 */
	{ "plugin_data",    0x09c00000U, 0x6300000U }, /* mtd11 */
	{ "osgi1",          0x07e00000U, 0x1e00000U }, /* mtd12 */
	{ "phoneapp1",      0x05e00000U, 0x0200000U }, /* mtd13 */
	{ "GN25L95_datas",  0x0ff00000U, 0x0100000U }, /* mtd14 — kept (PON phy data) */
};

/* SG679Z (ZX279133 Star) mtd table — order follows U-Boot mtdparts,
 * indices 7..10 (mtd8..mtd11) are inside the 140 MiB UBI rebuild range;
 * parameter tags (mtd2), wlan, apps, plugin and GN25L95_datas are kept. */
static const struct mtd_info_entry g_mtd_table_sg679z[14] = {
	{ "boot",           0x0000000U, 0x0200000U }, /* mtd1 */
	{ "parameter tags", 0x0a700000U, 0x0300000U }, /* mtd2 */
	{ "kernel0",        0x0020000U, 0x0600000U }, /* mtd3 */
	{ "kernel1",        0x0080000U, 0x0600000U }, /* mtd4 */
	{ "usercfg",        0x00e0000U, 0x0900000U }, /* mtd5 */
	{ "others",         0x0170000U, 0x0100000U }, /* mtd6 (BootWeb) */
	{ "wlan",           0x0180000U, 0x0300000U }, /* mtd7 */
	{ "rootfs0",        0x01b0000U, 0x3600000U }, /* mtd8 = UBI start */
	{ "rootfs1",        0x0510000U, 0x3600000U }, /* mtd9 */
	{ "framework0",     0x0870000U, 0x1000000U }, /* mtd10 */
	{ "framework1",     0x0970000U, 0x1000000U }, /* mtd11 = UBI end */
	{ "apps",           0x0aa0000U, 0x3e00000U }, /* mtd12 */
	{ "plugin",         0x0e80000U, 0x1600000U }, /* mtd13 */
	{ "GN25L95_datas",  0x0fe0000U, 0x0200000U }, /* mtd14 — kept */
};

int hw_is_sg679z(void)
{
#if defined(SOC_SG679Z)
	return 1;
#else
	struct zxbw_state st;
	static uint8_t pg[NAND_PAGE_SIZE];
	uint32_t blk;
	if (zxbw_load_state(&st) == 0 &&
	    (st.reserved0 & ZXBW_BOARD_MASK) == ZXBW_BOARD_SG679Z)
		return 1;
	for (blk = 64U; blk < 72U; blk++) {
		if (nand_block_is_bad(blk))
			continue;
		if (nand_read_page(blk, 0, pg) == 0 &&
		    le32_r(pg + 0) == 0x99999999U &&
		    le32_r(pg + 4) == 0x44444444U &&
		    le32_r(pg + 8) == 0x55555555U &&
		    le32_r(pg + 12) == 0xaaaaaaaaU)
			return buf_contains_str(pg + 0x90U, 0x40U, "133G_STC");
	}
	return 0;
#endif
}

int hw_is_sg350h(void)
{
#if defined(SOC_SG679Z)
	/* SG679Z shares the Star/Denali platform drivers with SG350H. */
	return 1;
#else
	static int s_is_sg350h = -1;
	static uint8_t pg[NAND_PAGE_SIZE];
	struct zxbw_state st;
	uint32_t blk;

	if (s_is_sg350h >= 0)
		return s_is_sg350h;

	/* 1. Persisted board flag (set by installer) */
	if (zxbw_load_state(&st) == 0) {
		uint8_t bf = st.reserved0 & ZXBW_BOARD_MASK;
		if (bf == ZXBW_BOARD_SG350H) {
			s_is_sg350h = 1;
			return 1;
		}
		if (bf == ZXBW_BOARD_G7615AV5 || bf == ZXBW_BOARD_G7611V2) {
			s_is_sg350h = 0;
			return 0;
		}
	}

	/* 2. Detect OEM kernel1 header "ZXIC 133G_STAR" @ blk272+0x90 */
	for (blk = KERNEL1_START_BLK; blk < KERNEL1_START_BLK + 8U; blk++) {
		if (nand_block_is_bad(blk))
			continue;
		if (nand_read_page(blk, 0, pg) == 0 &&
		    le32_r(pg + 0) == 0x99999999U &&
		    le32_r(pg + 4) == 0x44444444U &&
		    le32_r(pg + 8) == 0x55555555U &&
		    le32_r(pg + 12) == 0xaaaaaaaaU) {
			if (buf_contains_str(pg + 0x90U, 0x40U, "133G_STAR")) {
				s_is_sg350h = 1;
				return 1;
			}
			s_is_sg350h = 0;
			return 0;
		}
		break;
	}

	s_is_sg350h = 0;
	return 0;
#endif
}

int hw_is_f7610m0(void)
{
	return 0;
}

int hw_is_hx5_fm1pro(void)
{
	return 0;
}

int hw_is_g7611v2(void)
{
	static int s_is_g7611v2 = -1;
	static uint8_t pg[NAND_PAGE_SIZE];
	struct zxbw_state st;
	uint32_t blk, p;

	if (s_is_g7611v2 >= 0)
		return s_is_g7611v2;

	/* SG350H shares the ZX279133 SoC but is not a G7611V2 — never mis-detect */
	if (hw_is_sg350h()) {
		s_is_g7611v2 = 0;
		return 0;
	}

	/* 1. Persisted board flag in zxbw_state */
	if (zxbw_load_state(&st) == 0) {
		uint8_t bf = st.reserved0 & ZXBW_BOARD_MASK;
		if (bf == ZXBW_BOARD_G7611V2) {
			s_is_g7611v2 = 1;
			return s_is_g7611v2;
		}
		if (bf == ZXBW_BOARD_G7615AV5) {
			s_is_g7611v2 = 0;
			return s_is_g7611v2;
		}
	}

	/* 2. Detect OEM kernel1 product string in OEM firmware header at 0x01700000+0x180 */
	for (blk = KERNEL1_START_BLK; blk < KERNEL1_START_BLK + 8U; blk++) {
		if (nand_block_is_bad(blk))
			continue;
		if (nand_read_page(blk, 0, pg) == 0 &&
		    le32_r(pg + 0) == 0x99999999U &&
		    le32_r(pg + 4) == 0x44444444U &&
		    le32_r(pg + 8) == 0x55555555U &&
		    le32_r(pg + 12) == 0xaaaaaaaaU) {
			if (buf_contains_str(pg + 0x180U, 0x40U, "G7615AV5")) {
				s_is_g7611v2 = 0;
				return s_is_g7611v2;
			}
			if (buf_contains_str(pg + 0x180U, 0x40U, "G7615V2") ||
			    buf_contains_str(pg + 0x180U, 0x40U, "G7611V2")) {
				s_is_g7611v2 = 1;
				return s_is_g7611v2;
			}
		}
		break;
	}

	/* 3. Fallback: scan U-Boot env for vid=81 (G7611V2) vs vid=104 (G7615AV5) */
	for (blk = MTD1_ENV_START_BLK; blk < MTD1_ENV_START_BLK + MTD1_ENV_NR_BLKS; blk++) {
		if (nand_block_is_bad(blk))
			continue;
		for (p = 0; p < 4U; p++) {
			if (nand_read_page(blk, p, pg) != 0)
				break;
			if (buf_contains_str(pg, NAND_PAGE_SIZE, "vid=81")) {
				s_is_g7611v2 = 1;
				return s_is_g7611v2;
			}
			if (buf_contains_str(pg, NAND_PAGE_SIZE, "vid=104")) {
				s_is_g7611v2 = 0;
				return s_is_g7611v2;
			}
		}
		break;
	}

	s_is_g7611v2 = 0;
	return s_is_g7611v2;
}

const char *hw_get_model_name(void)
{
	if (hw_is_sg679z())
		return "Star SG679Z (256MB)";
	if (hw_is_sg350h())
		return "Star SG350H (256MB)";
	return hw_is_g7611v2() ? "ZXHN G7611V2 (256MB)" : "ZXHN G7615AV5 (256MB)";
}

const struct mtd_info_entry *get_mtd_table(uint32_t *count)
{
	if (hw_is_sg679z()) {
		if (count)
			*count = 14U;
		return g_mtd_table_sg679z;
	}
	if (hw_is_sg350h()) {
		if (count)
			*count = 14U;
		return g_mtd_table_sg350h;
	}
	if (count)
		*count = 11U;
	return g_mtd_table_g7615av5;
}
#elif defined(SOC_ZX279132)
static const struct mtd_info_entry g_mtd_table_g7615[11] = {
	{ "u-boot",         0x0000000U, 0x0300000U },
	{ "others",         0x0300000U, 0x0200000U },
	{ "parameter_tags", 0x0500000U, 0x0200000U },
	{ "wlan",           0x0700000U, 0x0200000U },
	{ "usercfg",        0x0900000U, 0x0800000U },
	{ "middle",         0x1100000U, 0x0600000U },
	{ "kernel1",        0x1700000U, 0x2800000U },
	{ "kernel2",        0x3f00000U, 0x2800000U },
	{ "osgi1",          0x6700000U, 0x3200000U },
	{ "osgi2",          0x9900000U, 0x3200000U },
	{ "plugin_data",    0xcb00000U, 0x3500000U },
};

int hw_is_f7610m0(void)
{
	return 0;
}

int hw_is_g7611v2(void)
{
	return 0;
}

int hw_is_hx5_fm1pro(void)
{
	static int s_is_hx5 = -1;
	static uint8_t pg[NAND_PAGE_SIZE];
	struct zxbw_state st;
	uint32_t blk, p;

	if (s_is_hx5 >= 0)
		return s_is_hx5;

	/* 1. Detect OEM kernel1 product string in OEM firmware header at 0x01700000+0x180 */
	for (blk = KERNEL1_START_BLK; blk < KERNEL1_START_BLK + 8U; blk++) {
		if (nand_block_is_bad(blk))
			continue;
		if (nand_read_page(blk, 0, pg) == 0 &&
		    le32_r(pg + 0) == 0x99999999U &&
		    le32_r(pg + 4) == 0x44444444U &&
		    le32_r(pg + 8) == 0x55555555U &&
		    le32_r(pg + 12) == 0xaaaaaaaaU) {
			if (buf_contains_str(pg + 0x180U, 0x40U, "HX5")) {
				s_is_hx5 = 1;
				return s_is_hx5;
			}
			if (buf_contains_str(pg + 0x180U, 0x40U, "G761")) {
				s_is_hx5 = 0;
				return s_is_hx5;
			}
		}
		break;
	}

	/* 2. Check persisted board flag in zxbw_state */
	if (zxbw_load_state(&st) == 0) {
		uint8_t bf = st.reserved0 & ZXBW_BOARD_MASK;
		if (bf == ZXBW_BOARD_HX5_FM1PRO) {
			s_is_hx5 = 1;
			return s_is_hx5;
		}
		if (bf == ZXBW_BOARD_G7615) {
			s_is_hx5 = 0;
			return s_is_hx5;
		}
	}

	/* 3. Fallback: scan U-Boot env for vid=155 */
	for (blk = MTD1_ENV_START_BLK; blk < MTD1_ENV_START_BLK + MTD1_ENV_NR_BLKS; blk++) {
		if (nand_block_is_bad(blk))
			continue;
		for (p = 0; p < 4U; p++) {
			if (nand_read_page(blk, p, pg) != 0)
				break;
			if (buf_contains_str(pg, NAND_PAGE_SIZE, "vid=155")) {
				s_is_hx5 = 1;
				return s_is_hx5;
			}
		}
		break;
	}

	s_is_hx5 = 0;
	return s_is_hx5;
}

const char *hw_get_model_name(void)
{
	return hw_is_hx5_fm1pro() ? "HX5-FM1Pro (256MB)" : "ZXHN G7615 (256MB)";
}

const struct mtd_info_entry *get_mtd_table(uint32_t *count)
{
	if (count)
		*count = 11U;
	return g_mtd_table_g7615;
}
#else
static const struct mtd_info_entry g_mtd_table_f7610u[13] = {
	{ "bootrom",        0x0000000U, 0x0020000U },
	{ "u-boot",         0x0020000U, 0x00e0000U },
	{ "others",         0x0100000U, 0x0080000U },
	{ "parameter-tags", 0x0180000U, 0x0100000U },
	{ "wlan",           0x0280000U, 0x0100000U },
	{ "usercfg",        0x0380000U, 0x0200000U },
	{ "middleware",     0x0580000U, 0x0100000U },
	{ "kernel1",        0x0680000U, 0x3000000U },
	{ "kernel2",        0x3680000U, 0x3000000U },
	{ "framework1",     0x6680000U, 0x1000000U },
	{ "framework2",     0x7680000U, 0x1000000U },
	{ "preplugin_data", 0x8680000U, 0x1800000U },
	{ "plugin_data",    0x9e80000U, 0x6180000U },
};

static const struct mtd_info_entry g_mtd_table_f7610m0[12] = {
	{ "bootrom",        0x0000000U, 0x0020000U },
	{ "u-boot",         0x0020000U, 0x00e0000U },
	{ "others",         0x0100000U, 0x0080000U },
	{ "parameter_tags", 0x0180000U, 0x0100000U },
	{ "wlan",           0x0280000U, 0x0100000U },
	{ "usercfg",        0x0380000U, 0x0200000U },
	{ "middle",         0x0580000U, 0x0100000U },
	{ "kernel1",        0x0680000U, 0x2300000U },
	{ "kernel2",        0x2980000U, 0x2300000U },
	{ "osgi1",          0x4c80000U, 0x3900000U },
	{ "osgi2",          0x8580000U, 0x3900000U },
	{ "plugin_data",    0xbe80000U, 0x4180000U },
};

int hw_is_f7610m0(void)
{
	static int s_is_m0 = -1;
	static uint8_t pg[NAND_PAGE_SIZE];
	struct zxbw_state st;
	uint32_t blk;

	if (s_is_m0 >= 0)
		return s_is_m0;

	/* Detect OEM kernel1 partition size in OEM firmware header at 0x00680000 */
	for (blk = 52U; blk < 60U; blk++) {
		if (nand_block_is_bad(blk))
			continue;
		if (nand_read_page(blk, 0, pg) == 0 &&
		    le32_r(pg + 0) == 0x99999999U &&
		    le32_r(pg + 4) == 0x44444444U &&
		    le32_r(pg + 8) == 0x55555555U &&
		    le32_r(pg + 12) == 0xaaaaaaaaU &&
		    le32_r(pg + 0x160U) == 0x00680000U) {
			uint32_t k1_sz = le32_r(pg + 0x164U);
			if (k1_sz == 0x02300000U) {
				s_is_m0 = 1;
				return s_is_m0;
			}
			if (k1_sz == 0x03000000U) {
				s_is_m0 = 0;
				return s_is_m0;
			}
		}
		break;
	}

	if (zxbw_load_state(&st) == 0 &&
	    (st.reserved0 & ZXBW_BOARD_MASK) == ZXBW_BOARD_F7610M0) {
		s_is_m0 = 1;
	} else {
		s_is_m0 = 0;
	}
	return s_is_m0;
}

int hw_is_hx5_fm1pro(void)
{
	return 0;
}

int hw_is_sg679z(void)
{
	return 0;
}

int hw_is_g7611v2(void)
{
	return 0;
}

const char *hw_get_model_name(void)
{
	return hw_is_f7610m0() ? "F7610 / F7610M0 (256MB)" : "F7610U / F4610U (256MB)";
}

const struct mtd_info_entry *get_mtd_table(uint32_t *count)
{
	if (hw_is_f7610m0()) {
		if (count)
			*count = 12U;
		return g_mtd_table_f7610m0;
	}
	if (count)
		*count = 13U;
	return g_mtd_table_f7610u;
}
#endif

int nand_read_mtd_range(uint32_t mtd_idx, uint32_t offset, uint8_t *out, uint32_t len)
{
	static uint8_t page_buf[NAND_PAGE_SIZE];
	uint32_t cnt = 0;
	const struct mtd_info_entry *tbl = get_mtd_table(&cnt);
	uint32_t start_blk, end_blk, cur_blk;
	uint32_t logical_off = 0, copied = 0;

	if (mtd_idx >= cnt)
		return -1;
	if (offset + len > tbl[mtd_idx].size)
		return -1;

	start_blk = tbl[mtd_idx].offset / NAND_BLOCK_SIZE;
	end_blk = (tbl[mtd_idx].offset + tbl[mtd_idx].size) / NAND_BLOCK_SIZE;

	for (cur_blk = start_blk; cur_blk < end_blk && copied < len; cur_blk++) {
		uint32_t pg;
		if (nand_block_is_bad(cur_blk))
			continue;
		if (logical_off + NAND_BLOCK_SIZE <= offset) {
			logical_off += NAND_BLOCK_SIZE;
			continue;
		}
		for (pg = 0; pg < NAND_PAGES_PER_BLK && copied < len; pg++) {
			uint32_t pg_off = logical_off + pg * NAND_PAGE_SIZE;
			uint32_t in_pg_start = 0, take;
			if (pg_off + NAND_PAGE_SIZE <= offset)
				continue;
			if (nand_read_page(cur_blk, pg, page_buf) != 0)
				return -1;
			if (offset > pg_off)
				in_pg_start = offset - pg_off;
			take = NAND_PAGE_SIZE - in_pg_start;
			if (take > len - copied)
				take = len - copied;
			bw_memcpy(out + copied, page_buf + in_pg_start, take);
			copied += take;
		}
		logical_off += NAND_BLOCK_SIZE;
	}

	return (copied == len) ? 0 : -1;
}
