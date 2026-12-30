/* SPDX-License-Identifier: GPL-2.0 */
#ifndef BOOTWEB_HW_H
#define BOOTWEB_HW_H

#include <stdint.h>
#include <stddef.h>

/* Memory map */
#define FIT_LOAD_ADDR		0x8c000000UL
#define FIT_MAX_SIZE		0x01f00000UL /* 31 MiB */
#define FORCE_WEB_MAGIC_ADDR	0x8df00000UL
#define FORCE_WEB_MAGIC		0x5742585aU  /* "ZXBW" LE */

#define UPLOAD_BUF_ADDR		0x90000000UL
#define UPLOAD_MAX_SIZE		(96UL * 1024 * 1024)
#define RESTORE_MAX_SIZE	(100UL * 1024 * 1024)
#define SYNTH_UBI_ADDR		0x96000000UL
#define SYNTH_UBI_MAX_SIZE	(108UL * 1024 * 1024)

/* SoC MMIO bases */
#define SYSCTRL_BASE		0x10e00000UL
#define LSP0CRPM_BASE		0x10d00000UL
#define UART0_BASE		0x10d0d000UL
#define SPIFC_BASE		0x10d0f000UL
#define GPIO_BASE		0x10d10000UL
#define TOPCRM_BASE		0x10e10000UL
#define PINMUX1_BASE		0x10e20000UL
#define LSP1CRPM_BASE		0x14f00000UL
#define MDIO_BASE		0x14f01000UL
#define EFUSE_BASE		0x14f0d000UL
#define PON_BASE		0x17000000UL
#define PP_BASE			0x18000000UL
#define PPU_CFG_BASE		0x18080000UL
#define PPU_INS_BASE		0x18090000UL
#define NPPT_BASE		0x19000000UL
#define IDM_BASE		0x19280000UL
#define SW_BASE			0x1a000000UL

#if defined(SOC_ZX279133)
/* G7615AV5 (ZX279133) GPIOs & 16-bit shift-register LED expander */
#define SR_GPIO_PIN(n)		(0x100U | (uint32_t)(n))
#define GPIO_SR_DATA		23U
#define GPIO_SR_CLK		26U
#define GPIO_SR_LATCH		27U
#define GPIO_SR_RESET		28U

#define GPIO_BTN_RESET		25U	/* gpio1.9 */
#define GPIO_BTN_LED		47U	/* gpio2.15 (WPS button) */
#define GPIO_BTN_WLAN		48U	/* gpio3.0 */
#define GPIO_LED_POWER		49U	/* gpio3.1 (Power Green, active-low) */
#define GPIO_LED_FAULT		50U	/* gpio3.2 (Power Red, active-low) */
#define GPIO_LED_WLAN		SR_GPIO_PIN(2)
#define GPIO_LED_PON		SR_GPIO_PIN(8)
#define GPIO_LED_LOS		SR_GPIO_PIN(9)
#define GPIO_LED_WAN		SR_GPIO_PIN(10)
#define GPIO_PHY_RST		16U	/* gpio1.0 */
#define GPIO_CHIP201_RST	35U	/* gpio2.3 */

/* G7611V2 (ZX279133) direct GPIOs (buttons/LEDs active-low) */
#define GPIO_G7611V2_BTN_WPS	0U	/* gpio0.0 */
#define GPIO_G7611V2_BTN_RESET	25U	/* gpio1.9 */
#define GPIO_G7611V2_BTN_WLAN	30U	/* gpio1.14 */
#define GPIO_G7611V2_LED_PON	14U	/* gpio0.14 */
#define GPIO_G7611V2_LED_POWER	22U	/* gpio1.6 */
#define GPIO_G7611V2_LED_PHONE	26U	/* gpio1.10 */
#define GPIO_G7611V2_LED_LOS	27U	/* gpio1.11 (FAULT / LOS red LED) */
#define GPIO_G7611V2_LED_WAN	28U	/* gpio1.12 */
#define GPIO_G7611V2_LED_WLAN	29U	/* gpio1.13 */

#if defined(SOC_SG350H)
/* SG350H direct GPIOs (ZX279133 pinctrl, different pads from G7615AV5):
 *   Reset  gpio0.0  = p0-14 (pinmux 0x10e20000[30:29] = 1)
 *   POWER  gpio0.13 = p0-12 (pinmux 0x10e20000[26:25] = 3)
 *   NET    gpio1.8  = p1-9  (pinmux 0x10e20004[24:23] = 2)
 *   LOS    gpio2.2  = p2-5  (pinmux 0x10e20008[7]    = 1)
 *   PON    gpio3.15 = p4-3  (pinmux 0x10e20010[5]    = 1)
 * All LEDs active-low. */
#define GPIO_SG350H_BTN_RESET	0U
#define GPIO_SG350H_LED_POWER	13U
#define GPIO_SG350H_LED_NET	24U
#define GPIO_SG350H_LED_LOS	34U
#define GPIO_SG350H_LED_PON	63U

#if defined(SOC_SG679Z)
/* SG679Z direct GPIOs (from stock_fdt.dtb): restore=0, power=13,
 * wan/net=16, pon=24, los=34, wlan=49, lan0..3=50..53 (active-low). */
#define GPIO_SG679Z_BTN_RESET	0U
#define GPIO_SG679Z_BTN_WPS	23U	/* gpio1.7 = WPS key, active-low */
#define GPIO_SG679Z_BTN_WLAN	22U	/* gpio1.6 = WLAN key, active-low */
#define GPIO_SG679Z_LED_POWER	13U
#define GPIO_SG679Z_LED_NET	16U
#define GPIO_SG679Z_LED_LOS	34U
#define GPIO_SG679Z_LED_PON	24U
#endif
#endif

#define SSP0_BASE		0x14f05000UL
#define PPS_BASE		0x18000000UL
#define SERDES_BASE		0x16100000UL
#define XPCS_BASE		0x1a000000UL
#elif defined(SOC_ZX279132)
/* G7615 GPIOs (buttons/LEDs active-low, phy-rst active-high) */
#define GPIO_BTN_RESET		26	/* gpio1.10 */
#define GPIO_BTN_WLAN		1	/* gpio0.1 */
#define GPIO_BTN_LED		20	/* gpio1.4 (WPS button) */
#define GPIO_LED_POWER		50	/* gpio3.2 */
#define GPIO_LED_PON		29	/* gpio1.13 */
#define GPIO_LED_FAULT		30	/* gpio1.14 (LOS red LED) */
#define GPIO_LED_WAN		23	/* gpio1.7 (NET LED) */
#define GPIO_LED_WLAN		47	/* gpio2.15 */
#define GPIO_PHY_RST		36	/* gpio2.4 */
#else
/* F7610U GPIOs (all active-low) */
#define GPIO_BTN_RESET		44
#define GPIO_BTN_WLAN		40
#define GPIO_BTN_LED		42
#define GPIO_LED_POWER		52
#define GPIO_LED_PON		75
#define GPIO_LED_FAULT		21
#define GPIO_LED_WAN		51
#define GPIO_LED_WLAN		49
#endif

/* SPI-NAND geometry (256 MiB, 2K page, 64 pages/block = 128 KiB) */
#define NAND_PAGE_SIZE		2048U
#define NAND_OOB_SIZE		64U
#define NAND_PAGES_PER_BLK	64U
#define NAND_BLOCK_SIZE		(NAND_PAGE_SIZE * NAND_PAGES_PER_BLK)
#define NAND_TOTAL_BLOCKS	2048U

/* U-Boot environment region geometry.
 * SG350H: single-copy 512 KiB env at 0x180000 (blk12..15). CRC covers the
 *         whole 0x7fffc bytes (4-byte CRC header at start); unused bytes are
 *         zero-filled, NOT 0xFF. U-Boot reads it with nand_read_skip_bad, so
 *         good blocks must be compacted on both read and write.
 * Others: 128 KiB env block + bad-block spares. CRC covers 0x1fffc bytes;
 *         unused bytes are 0xFF, and only the single logical block is written. */
#if defined(SOC_SG350H)
#define ENV_REGION_SIZE		(4U * NAND_BLOCK_SIZE)	/* 0x80000 = 512 KiB */
#define ENV_REGION_BLOCKS	4U
#define ENV_FILL_BYTE		0x00U
#else
#define ENV_REGION_SIZE		NAND_BLOCK_SIZE		/* 0x20000 = 128 KiB */
#define ENV_REGION_BLOCKS	1U
#define ENV_FILL_BYTE		0xFFU
#endif
#define ENV_CRC_LEN		(ENV_REGION_SIZE - 4U)
#define ENV_PAGES		(ENV_REGION_SIZE / NAND_PAGE_SIZE)

/* Partition boundaries (128 KiB block indices) */
#if defined(SOC_SG350H)
#if defined(SOC_SG679Z)
/* SG679Z (ZX279133 SoC, Star platform) — U-Boot env mtdparts layout.
 * mtd numbering follows U-Boot mtdparts order (NOT physical address order):
 *   mtd1 boot 0x0(2M) | mtd2 parameter tags 0xa700000(3M, kept) |
 *   mtd3 kernel0 0x200000(6M) | mtd4 kernel1 0x800000(6M) |
 *   mtd5 usercfg 0xe00000(9M) | mtd6 others 0x1700000(1M; OEM params @ +0
 *   and +0x80000 kept; BootWeb image @ +0x20000 = 0x1720000, state @ tail) |
 *   mtd7 wlan 0x1800000(3M, kept) | mtd8 rootfs0 0x1b00000(54M) |
 *   mtd9 rootfs1 0x5100000(54M) | mtd10 framework0 0x8700000(16M) |
 *   mtd11 framework1 0x9700000(16M) | mtd12 apps 0xaa00000(62M, kept) |
 *   mtd13 plugin 0xe800000(22M, kept) |
 *   mtd14 GN25L95_datas 0xfe00000(2M, kept)
 * UBI = mtd8 rootfs0 .. mtd11 framework1 = blocks 216..1335 (140 MiB).
 * parameter tags at blk1336..1359 splits the back flash and is NEVER touched.
 */
#define BOOTWEB_IH_NAME		"SG679Z BootWeb"
#define BOOTWEB_IH_NAME_LEN	15U

#define MTD1_UBOOT_START_BLK	0U
#define MTD1_UBOOT_NR_BLKS	16U	/* 0x00000000..0x00200000 = boot 2 MiB */
#define MTD1_ENV_START_BLK	12U	/* 0x00180000 = boot 末块 (U-Boot env) */
#define MTD1_ENV_NR_BLKS	4U	/* block 12..15, 512 KiB single copy */

#define MTD3_PTAG_START_BLK	1336U	/* 0x0a700000 parameter tags */
#define MTD3_PTAG_NR_BLKS	24U	/* 3 MiB, read-only */

/* BootWeb image + state live in "others" (mtd6, blk184, 1 MiB) */
#define MTD6_MW_START_BLK	184U	/* 0x01700000 others */
#define MTD6_MW_NR_BLKS		8U	/* 0x00100000 = 1 MiB */

#define KERNEL1_START_BLK	64U	/* 0x00800000 kernel1 (OEM FIT header check) */
#define FIRST_RESTORABLE_MTD_IDX 7U	/* g_mtd_table_sg679z[7] = mtd8 rootfs0 */
#define LAST_RESTORABLE_MTD_IDX	10U	/* g_mtd_table_sg679z[10] = mtd11 framework1 */

#define MTD8_K2_START_BLK	216U	/* 0x01b00000 rootfs0 = UBI start */
#define MTD8_K2_NR_BLKS		280U	/* front scan window (35 MiB) */

#define UBI_PART_START_BLK	216U	/* 0x01b00000 */
#define UBI_PART_NR_BLKS	1120U	/* 0x08c00000 = 140 MiB (blocks 216..1335) */
#else
#if defined(SOC_SG350H)
/* SG350H (ZX279133 SoC, Star platform) — U-Boot env mtdparts layout.
 * mtd numbering follows U-Boot mtdparts order (NOT physical address order):
 *   mtd1 boot 0x0(2M) | mtd2 parameter_tags 0x4800000(4M) | mtd3 kernel0 0x200000(32M)
 *   mtd4 middleware 0x5400000(4M) | mtd5 usercfg 0x4c00000(8M) | mtd6 kernel1 0x2200000(32M)
 *   mtd7 others 0x4200000(6M; +0 OEM tag/ZYXIDModelInfo kept, BootWeb image @ +0x100000, state @ tail)
 *   mtd8 wlan 0x5800000(4M) | mtd9 phoneapp0 | mtd10 osgi0 | mtd11 plugin_data
 *   mtd12 osgi1 | mtd13 phoneapp1 | mtd14 GN25L95_datas 0xff00000(1M, kept)
 * UBI = mtd8 wlan .. mtd13 plugin_data = blocks 704..2039 (167 MiB).
 */
#define BOOTWEB_IH_NAME		"SG350H BootWeb"
#define BOOTWEB_IH_NAME_LEN	14U

#define MTD1_UBOOT_START_BLK	0U
#define MTD1_UBOOT_NR_BLKS	16U	/* 0x00000000..0x00200000 = boot 2 MiB */
#define MTD1_ENV_START_BLK	12U	/* 0x00180000 = boot 末块 (U-Boot env) */
#define MTD1_ENV_NR_BLKS	4U	/* block 12 + spares 13..15 */

#define MTD3_PTAG_START_BLK	576U	/* 0x04800000 parameter_tags */
#define MTD3_PTAG_NR_BLKS	32U	/* 4 MiB */

/* BootWeb image + state live in "others" (mtd7, blk528, 6 MiB, empty on OEM) */
#define MTD6_MW_START_BLK	528U	/* 0x04200000 others */
#define MTD6_MW_NR_BLKS		48U	/* 0x00600000 = 6 MiB */

#define KERNEL1_START_BLK	272U	/* 0x02200000 kernel1 (OEM FIT header check) */
#define FIRST_RESTORABLE_MTD_IDX 7U	/* g_mtd_table_sg350h[7] = mtd8 wlan = UBI start */
#define LAST_RESTORABLE_MTD_IDX	12U	/* g_mtd_table_sg350h[12] = mtd13 plugin_data (GN25L95 kept) */

#define MTD8_K2_START_BLK	704U	/* 0x05800000 wlan = UBI start */
#define MTD8_K2_NR_BLKS		32U	/* 0x00400000 = 4 MiB (wlan front part) */

#define UBI_PART_START_BLK	704U	/* 0x05800000 */
#define UBI_PART_NR_BLKS	1336U	/* 0x0a700000 = 167 MiB (blocks 704..2039) */
#endif
#endif
#elif defined(SOC_ZX279133)
#define BOOTWEB_IH_NAME		"ZX133 BootWeb"
#define BOOTWEB_IH_NAME_LEN	13U

#define MTD1_UBOOT_START_BLK	0U
#define MTD1_UBOOT_NR_BLKS	24U	/* 0x00000000..0x00300000 */
#define MTD1_ENV_START_BLK	20U	/* 0x00280000 = u-boot + 0x280000 */
#define MTD1_ENV_NR_BLKS	4U	/* block 20 + bad-block spares 21..23 */

#define MTD3_PTAG_START_BLK	40U	/* 0x00500000 */
#define MTD3_PTAG_NR_BLKS	16U	/* 0x00200000 */

#define MTD6_MW_START_BLK	136U	/* 0x01100000 */
#define MTD6_MW_NR_BLKS		48U	/* 0x00600000 = 6 MiB */

#define KERNEL1_START_BLK	184U	/* 0x01700000 */
#define FIRST_RESTORABLE_MTD_IDX 7U	/* kernel2..plugin_data in g_mtd_table_g7615av5 */
#define LAST_RESTORABLE_MTD_IDX	10U

#define MTD8_K2_START_BLK	568U	/* 0x04700000 */
#define MTD8_K2_NR_BLKS		384U	/* 0x03000000 = 48 MiB */

#define UBI_PART_START_BLK	568U	/* 0x04700000 */
#define UBI_PART_NR_BLKS	1480U	/* 0x0b900000 = 185 MiB (blocks 568..2047) */
#elif defined(SOC_ZX279132)
#define BOOTWEB_IH_NAME		"G7615 BootWeb"
#define BOOTWEB_IH_NAME_LEN	13U

#define MTD1_UBOOT_START_BLK	0U
#define MTD1_UBOOT_NR_BLKS	24U	/* 0x00000000..0x00300000 */
#define MTD1_ENV_START_BLK	20U	/* 0x00280000 = mtd1 + 0x280000 */
#define MTD1_ENV_NR_BLKS	4U	/* block 20 + bad-block spares 21..23 */

#define MTD3_PTAG_START_BLK	40U	/* 0x00500000 */
#define MTD3_PTAG_NR_BLKS	16U	/* 0x00200000 */

#define MTD6_MW_START_BLK	136U	/* 0x01100000 */
#define MTD6_MW_NR_BLKS		48U	/* 0x00600000 = 6 MiB */

#define KERNEL1_START_BLK	184U	/* 0x01700000 */
#define FIRST_RESTORABLE_MTD_IDX 7U	/* kernel2..plugin_data in g_mtd_table_g7615 */
#define LAST_RESTORABLE_MTD_IDX	10U

#define MTD8_K2_START_BLK	504U	/* 0x03f00000 */
#define MTD8_K2_NR_BLKS		320U	/* 0x02800000 = 40 MiB */

#define UBI_PART_START_BLK	504U	/* 0x03f00000 */
#define UBI_PART_NR_BLKS	1544U	/* 0x0c100000 = 193 MiB (blocks 504..2047) */
#else
#define BOOTWEB_IH_NAME		"F7610U BootWeb"
#define BOOTWEB_IH_NAME_LEN	14U

#define MTD1_UBOOT_START_BLK	1U
#define MTD1_UBOOT_NR_BLKS	7U
#define MTD1_ENV_START_BLK	6U	/* 0x0c0000 = mtd1 + 0xa0000 */
#define MTD1_ENV_NR_BLKS	2U	/* block 6 + bad-block spare block 7 */

#define MTD3_PTAG_START_BLK	12U
#define MTD3_PTAG_NR_BLKS	8U

#define MTD6_MW_START_BLK	44U	/* 0x580000 */
#define MTD6_MW_NR_BLKS		8U	/* 0x100000 = 1 MiB */

#define KERNEL1_START_BLK	52U	/* 0x00680000 */
#define FIRST_RESTORABLE_MTD_IDX 8U	/* kernel2..end in g_mtd_table_f7610u/f7610m0 */
#define LAST_RESTORABLE_MTD_IDX	12U

#define MTD8_K2_START_BLK	436U	/* 0x3680000 */
#define MTD8_K2_NR_BLKS		384U	/* 0x3000000 = 48 MiB */

#define UBI_PART_START_BLK	436U	/* 0x03680000 */
#define UBI_PART_NR_BLKS	1612U	/* 0x0c980000 = 201.5 MiB (blocks 436..2047) */
#endif
#define UBI_DEFAULT_SEQ		0x5a584257U

#define BOOTWEB_VERSION		"v2.0"
#define BOOTWEB_MAX_UIMAGE_SIZE	0x40000U /* 256 KiB (matches U-Boot nand read 0x40000) */

/* Boot state in mtd6 */
#define ZXBW_STATE_MAGIC	0x5742585aU /* "ZXBW" LE */
#define ZXBW_STATE_VERSION	1U
#define ZXBW_MODE_OWRT		0U
#define ZXBW_MODE_OEM_ONCE	1U
#define ZXBW_MODE_BOOTWEB	2U
#define ZXBW_FLAG_UBI_REBUILT	0x01U
#define ZXBW_BOARD_MASK		0xF0U
#define ZXBW_BOARD_F7610U	0x10U
#define ZXBW_BOARD_F7610M0	0x20U
#define ZXBW_BOARD_G7615	0x30U
#define ZXBW_BOARD_HX5_FM1PRO	0x40U
#define ZXBW_BOARD_G7615AV5	0x50U
#define ZXBW_BOARD_G7611V2	0x60U
#define ZXBW_BOARD_SG350H	0x70U
#define ZXBW_BOARD_SG679Z	0x80U

struct zxbw_state {
	uint32_t magic;
	uint32_t version;
	uint32_t mode;
	uint8_t  mac[6];
	uint8_t  mac_valid;
	uint8_t  reserved0;
	char     sn[32];
	uint32_t crc32; /* standard IEEE 802.3 CRC32 over bytes [0..51] */
};

struct mtd_info_entry {
	const char *name;
	uint32_t offset;
	uint32_t size;
};

/* Assembly helpers (start.S) */
void dcache_clean_range(const void *addr, size_t len);
void dcache_inval_range(void *addr, size_t len);
void dcache_clean_inval_range(void *addr, size_t len);
void icache_inval_all(void);
uint64_t read_cntfrq(void);
uint64_t read_cntpct(void);

/* MMIO helpers */
static inline uint32_t mmio_r32(uintptr_t addr)
{
	return *(volatile uint32_t *)addr;
}

static inline void mmio_w32(uintptr_t addr, uint32_t val)
{
	*(volatile uint32_t *)addr = val;
}

static inline uint16_t be16_r(const void *p)
{
	const uint8_t *b = (const uint8_t *)p;
	return ((uint16_t)b[0] << 8) | b[1];
}

static inline uint32_t be32_r(const void *p)
{
	const uint8_t *b = (const uint8_t *)p;
	return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) |
	       ((uint32_t)b[2] << 8) | b[3];
}

static inline void be32_w(void *p, uint32_t v)
{
	uint8_t *b = (uint8_t *)p;
	b[0] = (uint8_t)(v >> 24);
	b[1] = (uint8_t)(v >> 16);
	b[2] = (uint8_t)(v >> 8);
	b[3] = (uint8_t)v;
}

static inline uint16_t le16_r(const void *p)
{
	const uint8_t *b = (const uint8_t *)p;
	return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

static inline uint32_t le32_r(const void *p)
{
	const uint8_t *b = (const uint8_t *)p;
	return (uint32_t)b[0] | ((uint32_t)b[1] << 8) |
	       ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}

static inline void le32_w(void *p, uint32_t v)
{
	uint8_t *b = (uint8_t *)p;
	b[0] = (uint8_t)v;
	b[1] = (uint8_t)(v >> 8);
	b[2] = (uint8_t)(v >> 16);
	b[3] = (uint8_t)(v >> 24);
}

/* libc-free utility functions (hw.c) */
void *bw_memcpy(void *dst, const void *src, size_t n);
void *bw_memset(void *s, int c, size_t n);
int bw_memcmp(const void *a, const void *b, size_t n);
size_t bw_strlen(const char *s);
int bw_strcmp(const char *a, const char *b);
int bw_strncmp(const char *a, const char *b, size_t n);
void bw_strlcpy(char *dst, const char *src, size_t dstsz);

/* Timer / UART / GPIO / Reset (hw.c) */
void timer_init(void);
void udelay(uint32_t us);
void mdelay(uint32_t ms);
uint64_t get_time_ms(void);

void uart_putc(char c);
void uart_puts(const char *s);
void uart_flush(void);
void bprintf(const char *fmt, ...);
int bsnprintf(char *buf, size_t sz, const char *fmt, ...);

void gpio_init(void);
int gpio_get(uint32_t pin);
int recovery_button_pressed(void);
void gpio_set_output(uint32_t pin, int high);
void led_set(uint32_t pin, int on);
void soc_reset(void);

/* CRC32 & SHA1 (hw.c) */
uint32_t crc32_ieee(const void *data, size_t len);
uint32_t crc32_ubi_raw(uint32_t init, const void *data, size_t len);
void sha1_sum(const void *data, size_t len, uint8_t out[20]);

/* SPI-NAND (hw.c) */
int nand_init(uint8_t id_out[4]);
int nand_block_is_bad(uint32_t block);
int nand_read_page(uint32_t block, uint32_t page, uint8_t *buf);
int nand_erase_block(uint32_t block);
int nand_write_page(uint32_t block, uint32_t page, const uint8_t *buf);
int nand_read_mtd_range(uint32_t mtd_idx, uint32_t offset, uint8_t *out, uint32_t len);
void nand_set_restore_unlock(int allow);
const struct mtd_info_entry *get_mtd_table(uint32_t *count);
int hw_is_f7610m0(void);
int hw_is_hx5_fm1pro(void);
int hw_is_g7611v2(void);
int hw_is_sg350h(void);
int hw_is_sg679z(void);
const char *hw_get_model_name(void);

/* UBI & Flash manager (ubi_flash.c) */
int uboot_env_ensure_order(void);
int zxbw_load_state(struct zxbw_state *st);
int zxbw_save_state(const struct zxbw_state *st);
void zxbw_get_identity(uint8_t mac[6], char sn[32]);
void ubi_invalidate_cache(void);
void ubi_get_status(int *ubi_ready, int *fw_ok, uint32_t *bad_cnt,
		    uint32_t *kernel_bytes, uint32_t *avg_ec);
int ubi_rebuild_partition(char *msg_buf, size_t msg_sz);
int mtd8_check_ubi(uint32_t *bad_cnt, uint32_t *kernel_bytes, uint32_t *avg_ec);
int mtd8_load_fit_to_ram(uintptr_t dst_addr, uint32_t *out_size);
int mtd8_flash_image(const uint8_t *img, size_t img_len, char *msg_buf, size_t msg_sz);
int bootweb_self_update(const uint8_t *img, size_t img_len, char *msg_buf, size_t msg_sz);
int mtd_restore_partition(uint32_t mtd_idx, const uint8_t *img, size_t img_len,
			  char *msg_buf, size_t msg_sz);
int oem_k1_is_valid(void);
int bootweb_boot_oem_once(char *msg_buf, size_t msg_sz);
int bootweb_restore_oem_boot(char *msg_buf, size_t msg_sz);

/* Ethernet & HTTP recovery server (eth_httpd.c) */
void bootweb_server_run(const uint8_t mac[6], const char *sn);

#endif
