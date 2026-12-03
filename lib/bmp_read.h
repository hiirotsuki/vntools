#ifndef BMP_READ_H
#define BMP_READ_H

#include <stddef.h>
#include <stdint.h>

/*
 * Parse a BMP held entirely in memory. After bmp_read_image(), 'pixels' points into
 * the same buffer; keep the buffer valid for the lifetime of 'struct bmp_image'.
 */

struct bmp_image
{
	uint32_t width;
	uint32_t height;
	int top_down;
	uint16_t bpp;
	unsigned stride;
	const unsigned char *pixels;
};

unsigned bmp_row_stride(uint32_t width, uint16_t bpp);

int bmp_read_image(const unsigned char *buf, size_t buf_size, struct bmp_image *out);

void bmp_decode_to_rgb888(const struct bmp_image *bmp, uint8_t *rgb_topdown);

void bmp_decode_to_rgb565_le(const struct bmp_image *bmp, uint8_t *rgb565_le);

#endif
