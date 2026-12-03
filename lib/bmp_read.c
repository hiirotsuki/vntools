#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "bmp_read.h"
#include "readint.h"

#define BI_RGB        0u
#define BI_BITFIELDS  3u

#define MASK565_R  0x0000f800u
#define MASK565_G  0x000007e0u
#define MASK565_B  0x0000001fu

unsigned bmp_row_stride(uint32_t width, uint16_t bpp)
{
	uint32_t bits = (uint32_t)width * (uint32_t)bpp;

	return (unsigned)((bits + 31u) / 32u * 4u);
}

int bmp_read_image(const unsigned char *buf, size_t sz, struct bmp_image *out)
{
	const unsigned char *dib;
	uint32_t bi_size, w, abs_h;
	int32_t bi_height;
	uint16_t planes, bpp, comp;
	uint32_t bf_off_bits;
	unsigned stride;
	uint32_t mask_r = 0, mask_g = 0, mask_b = 0;

	memset(out, 0, sizeof(*out));

	if(sz < 14u + 40u)
	{
		fprintf(stderr, "bmp_read: buffer too small for BMP\n");
		return -1;
	}

	if(buf[0] != 'B' || buf[1] != 'M')
	{
		fprintf(stderr, "bmp_read: not a BMP (expected BM)\n");
		return -1;
	}

	bf_off_bits = read_uint32_le(&buf[10]);
	dib = buf + 14;
	bi_size = read_uint32_le(&dib[0]);

	if(bi_size < 40u || 14u + bi_size > sz)
	{
		fprintf(stderr, "bmp_read: bad BITMAPINFO size\n");
		return -1;
	}

	w = read_uint32_le(&dib[4]);
	bi_height = (int32_t)read_uint32_le(&dib[8]);
	planes = read_uint16_le(&dib[12]);
	bpp = read_uint16_le(&dib[14]);
	comp = read_uint32_le(&dib[16]);

	if(w == 0u || bi_height == 0)
	{
		fprintf(stderr, "bmp_read: invalid dimensions\n");
		return -1;
	}

	if(bi_height < 0)
	{
		abs_h = (uint32_t)(-bi_height);
		out->top_down = 1;
	}
	else
	{
		abs_h = (uint32_t)bi_height;
		out->top_down = 0;
	}

	if(planes != 1u)
	{
		fprintf(stderr, "bmp_read: unsupported plane count\n");
		return -1;
	}

	if(bpp == 16u && comp == BI_BITFIELDS)
	{
		if(bi_size >= 52u)
		{
			mask_r = read_uint32_le(&dib[40]);
			mask_g = read_uint32_le(&dib[44]);
			mask_b = read_uint32_le(&dib[48]);
		}
		else if(bi_size == 40u)
		{
			const unsigned char *m = buf + 14u + 40u;

			if((size_t)(m - buf) + 12u > sz)
			{
				fprintf(stderr, "bmp_read: missing color masks\n");
				return -1;
			}
			mask_r = read_uint32_le(&m[0]);
			mask_g = read_uint32_le(&m[4]);
			mask_b = read_uint32_le(&m[8]);
		}
		else
		{
			fprintf(stderr, "bmp_read: unsupported 16-bit header layout\n");
			return -1;
		}

		if(mask_r != MASK565_R || mask_g != MASK565_G || mask_b != MASK565_B)
		{
			fprintf(stderr, "bmp_read: 16-bit image is not RGB565\n");
			return -1;
		}
	}
	else if(bpp == 24u && comp == BI_RGB)
		;
	else if(bpp == 32u && comp == BI_RGB)
		;
	else
	{
		fprintf(stderr, "bmp_read: unsupported format\n");
		return -1;
	}

	stride = bmp_row_stride(w, bpp);
	if(bf_off_bits > sz || (uint64_t)stride * (uint64_t)abs_h > (uint64_t)(sz - bf_off_bits))
	{
		fprintf(stderr, "bmp_read: pixel data out of range\n");
		return -1;
	}

	if((size_t)w > SIZE_MAX / 3u / (size_t)abs_h)
	{
		fprintf(stderr, "bmp_read: dimension overflow\n");
		return -1;
	}

	out->width = w;
	out->height = abs_h;
	out->bpp = bpp;
	out->stride = stride;
	out->pixels = buf + bf_off_bits;
	return 0;
}

void bmp_decode_to_rgb888(const struct bmp_image *bmp, uint8_t *rgb_topdown)
{
	uint32_t vy, x;

	for(vy = 0; vy < bmp->height; vy++)
	{
		uint32_t file_row = bmp->top_down ? vy : (bmp->height - 1u - vy);
		const unsigned char *row = bmp->pixels + (size_t)file_row * bmp->stride;

		for(x = 0; x < bmp->width; x++)
		{
			size_t o = ((size_t)vy * (size_t)bmp->width + (size_t)x) * 3u;
			uint8_t b, g, r;

			if(bmp->bpp == 24u)
			{
				b = row[x * 3u + 0];
				g = row[x * 3u + 1];
				r = row[x * 3u + 2];
			}
			else
			{
				b = row[x * 4u + 0];
				g = row[x * 4u + 1];
				r = row[x * 4u + 2];
			}
			rgb_topdown[o + 0] = r;
			rgb_topdown[o + 1] = g;
			rgb_topdown[o + 2] = b;
		}
	}
}

void bmp_decode_to_rgb565_le(const struct bmp_image *bmp, uint8_t *rgb565_le)
{
	uint32_t vy, x;

	for(vy = 0; vy < bmp->height; vy++)
	{
		uint32_t file_row = bmp->top_down ? vy : (bmp->height - 1u - vy);
		const unsigned char *row = bmp->pixels + (size_t)file_row * bmp->stride;

		for(x = 0; x < bmp->width; x++)
		{
			uint16_t v = read_uint16_le(&row[x * 2u]);
			size_t o = ((size_t)vy * (size_t)bmp->width + (size_t)x) * 2u;

			rgb565_le[o + 0] = (uint8_t)(v & 0xffu);
			rgb565_le[o + 1] = (uint8_t)(v >> 8);
		}
	}
}
