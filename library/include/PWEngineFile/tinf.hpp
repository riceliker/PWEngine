/*
 * tinf - tiny inflate library (inflate, gzip, zlib)
 *
 * Copyright (c) 2003-2019 Joergen Ibsen
 * Copyright (c) 2026 riceliker
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 *   1. The origin of this software must not be misrepresented; you must
 *      not claim that you wrote the original software. If you use this
 *      software in a product, an acknowledgment in the product
 *      documentation would be appreciated but is not required.
 *
 *   2. Altered source versions must be plainly marked as such, and must
 *      not be misrepresented as being the original software.
 *
 *   3. This notice may not be removed or altered from any source
 *      distribution.
 */

#pragma once
#include <assert.h>
#include <limits.h>

namespace PWEngineFile::Tinf {
	/* -------------------------------------------------------------
	| ▒███████▓   ▓████████  ████████ ▒██  ███     ██  █████████ |
	| ▒██    ███  ▓██        ██▓      ▒██  ████▓   ██  ███       |
	| ▒██     ███ ▓████████  ██▓▒▒▒▒  ▒██  ██████  ██  ████████  |
	| ▒██     ███ ▓██        ███████  ▒██  ███ ▓██ ██  ███       |
	| ▒██    ███  ▓██        ██▓      ▒██  ███   ████  ███       |
	| ▒████████   ▓████████  ██▓      ▒██  ███    ███  █████████ |
	---------------------------------------------------------------*/

	/**
	* Status codes returned.
	*
	* @see uncompress, gzip_uncompress, zlib_uncompress
	*/
	typedef enum {
		TINF_OK         = 0,  /**< Success */
		TINF_DATA_ERROR = -3, /**< Input error */
		TINF_BUF_ERROR  = -5  /**< Not enough room for output */
	} error_code;

	/**
	* Decompress `sourceLen` bytes of deflate data from `source` to `dest`.
	*
	* The variable `destLen` points to must contain the size of `dest` on entry,
	* and will be set to the size of the decompressed data on success.
	*
	* Reads at most `sourceLen` bytes from `source`.
	* Writes at most `*destLen` bytes to `dest`.
	*
	* @param dest pointer to where to place decompressed data
	* @param destLen pointer to variable containing size of `dest`
	* @param source pointer to compressed data
	* @param sourceLen size of compressed data
	* @return `TINF_OK` on success, error code on error
	*/
	inline int uncompress(void *dest, unsigned int *destLen,
							const void *source, unsigned int sourceLen);

	/**
	* Decompress `sourceLen` bytes of gzip data from `source` to `dest`.
	*
	* The variable `destLen` points to must contain the size of `dest` on entry,
	* and will be set to the size of the decompressed data on success.
	*
	* Reads at most `sourceLen` bytes from `source`.
	* Writes at most `*destLen` bytes to `dest`.
	*
	* @param dest pointer to where to place decompressed data
	* @param destLen pointer to variable containing size of `dest`
	* @param source pointer to compressed data
	* @param sourceLen size of compressed data
	* @return `TINF_OK` on success, error code on error
	*/
	inline int gzip_uncompress(void *dest, unsigned int *destLen,
									const void *source, unsigned int sourceLen);

	/**
	* Decompress `sourceLen` bytes of zlib data from `source` to `dest`.
	*
	* The variable `destLen` points to must contain the size of `dest` on entry,
	* and will be set to the size of the decompressed data on success.
	*
	* Reads at most `sourceLen` bytes from `source`.
	* Writes at most `*destLen` bytes to `dest`.
	*
	* @param dest pointer to where to place decompressed data
	* @param destLen pointer to variable containing size of `dest`
	* @param source pointer to compressed data
	* @param sourceLen size of compressed data
	* @return `TINF_OK` on success, error code on error
	*/
	inline int zlib_uncompress(void *dest, unsigned int *destLen,
									const void *source, unsigned int sourceLen);

	/**
	* Compute Adler-32 checksum of `length` bytes starting at `data`.
	*
	* @param data pointer to data
	* @param length size of data
	* @return Adler-32 checksum
	*/
	inline unsigned int adler32(const void *data, unsigned int length);

	/**
	* Compute CRC32 checksum of `length` bytes starting at `data`.
	*
	* @param data pointer to data
	* @param length size of data
	* @return CRC32 checksum
	*/
	inline unsigned int crc32(const void *data, unsigned int length);


	/*------------------------------------------
	| ░██  ████     ████  ████████   ██▓      |
	| ░██  █████   █████  ███    ██  ██▓      |
	| ░██  ██████  ██▓██  ███   ░██  ██▓      |
	| ░██  ███ ██ ██ ▓██  ████████   ██▓      |
	| ░██  ███ ░████ ▓██  ███        ██▓      |
	| ░██  ███  ███  ▓██  ███        ████████ |
	-------------------------------------------*/

	//////////////////
	/// tinflate.c ///
	//////////////////
	/* -- Internal data structures -- */

	struct tree {
		unsigned short counts[16]; /* Number of codes with a given length */
		unsigned short symbols[288]; /* Symbols sorted by code */
		int max_sym;
	};

	struct data {
		const unsigned char *source;
		const unsigned char *source_end;
		unsigned int tag;
		int bitcount;
		int overflow;

		unsigned char *dest_start;
		unsigned char *dest;
		unsigned char *dest_end;

		struct tree ltree; /* Literal/length tree */
		struct tree dtree; /* Distance tree */
	};

	/* -- Utility functions -- */

	static unsigned int read_le16(const unsigned char *p)
	{
		return ((unsigned int) p[0])
			| ((unsigned int) p[1] << 8);
	}

	/* Build fixed Huffman trees */
	static void build_fixed_trees(struct tree *lt, struct tree *dt)
	{
		int i;

		/* Build fixed literal/length tree */
		for (i = 0; i < 16; ++i) {
			lt->counts[i] = 0;
		}

		lt->counts[7] = 24;
		lt->counts[8] = 152;
		lt->counts[9] = 112;

		for (i = 0; i < 24; ++i) {
			lt->symbols[i] = 256 + i;
		}
		for (i = 0; i < 144; ++i) {
			lt->symbols[24 + i] = i;
		}
		for (i = 0; i < 8; ++i) {
			lt->symbols[24 + 144 + i] = 280 + i;
		}
		for (i = 0; i < 112; ++i) {
			lt->symbols[24 + 144 + 8 + i] = 144 + i;
		}

		lt->max_sym = 285;

		/* Build fixed distance tree */
		for (i = 0; i < 16; ++i) {
			dt->counts[i] = 0;
		}

		dt->counts[5] = 32;

		for (i = 0; i < 32; ++i) {
			dt->symbols[i] = i;
		}

		dt->max_sym = 29;
	}

	/* Given an array of code lengths, build a tree */
	static int build_tree(struct tree *t, const unsigned char *lengths,
							unsigned int num)
	{
		unsigned short offs[16];
		unsigned int i, num_codes, available;

		assert(num <= 288);

		for (i = 0; i < 16; ++i) {
			t->counts[i] = 0;
		}

		t->max_sym = -1;

		/* Count number of codes for each non-zero length */
		for (i = 0; i < num; ++i) {
			assert(lengths[i] <= 15);

			if (lengths[i]) {
				t->max_sym = i;
				t->counts[lengths[i]]++;
			}
		}

		/* Compute offset table for distribution sort */
		for (available = 1, num_codes = 0, i = 0; i < 16; ++i) {
			unsigned int used = t->counts[i];

			/* Check length contains no more codes than available */
			if (used > available) {
				return TINF_DATA_ERROR;
			}
			available = 2 * (available - used);

			offs[i] = num_codes;
			num_codes += used;
		}

		/*
		* Check all codes were used, or for the special case of only one
		* code that it has length 1
		*/
		if ((num_codes > 1 && available > 0)
		|| (num_codes == 1 && t->counts[1] != 1)) {
			return TINF_DATA_ERROR;
		}

		/* Fill in symbols sorted by code */
		for (i = 0; i < num; ++i) {
			if (lengths[i]) {
				t->symbols[offs[lengths[i]]++] = i;
			}
		}

		/*
		* For the special case of only one code (which will be 0) add a
		* code 1 which results in a symbol that is too large
		*/
		if (num_codes == 1) {
			t->counts[1] = 2;
			t->symbols[1] = t->max_sym + 1;
		}

		return TINF_OK;
	}

	/* -- Decode functions -- */

	static void refill(struct data *d, int num)
	{
		assert(num >= 0 && num <= 32);

		/* Read bytes until at least num bits available */
		while (d->bitcount < num) {
			if (d->source != d->source_end) {
				d->tag |= (unsigned int) *d->source++ << d->bitcount;
			}
			else {
				d->overflow = 1;
			}
			d->bitcount += 8;
		}

		assert(d->bitcount <= 32);
	}

	static unsigned int getbits_no_refill(struct data *d, int num)
	{
		unsigned int bits;

		assert(num >= 0 && num <= d->bitcount);

		/* Get bits from tag */
		bits = d->tag & ((1UL << num) - 1);

		/* Remove bits from tag */
		d->tag >>= num;
		d->bitcount -= num;

		return bits;
	}

	/* Get num bits from source stream */
	static unsigned int getbits(struct data *d, int num)
	{
		refill(d, num);
		return getbits_no_refill(d, num);
	}

	/* Read a num bit value from stream and add base */
	static unsigned int getbits_base(struct data *d, int num, int base)
	{
		return base + (num ? getbits(d, num) : 0);
	}

	/* Given a data stream and a tree, decode a symbol */
	static int decode_symbol(struct data *d, const struct tree *t)
	{
		int base = 0, offs = 0;
		int len;

		/*
		* Get more bits while code index is above number of codes
		*
		* Rather than the actual code, we are computing the position of the
		* code in the sorted order of codes, which is the index of the
		* corresponding symbol.
		*
		* Conceptually, for each code length (level in the tree), there are
		* counts[len] leaves on the left and internal nodes on the right.
		* The index we have decoded so far is base + offs, and if that
		* falls within the leaves we are done. Otherwise we adjust the range
		* of offs and add one more bit to it.
		*/
		for (len = 1; ; ++len) {
			offs = 2 * offs + getbits(d, 1);

			assert(len <= 15);

			if (offs < t->counts[len]) {
				break;
			}

			base += t->counts[len];
			offs -= t->counts[len];
		}

		assert(base + offs >= 0 && base + offs < 288);

		return t->symbols[base + offs];
	}

	/* Given a data stream, decode dynamic trees from it */
	static int decode_trees(struct data *d, struct tree *lt,
								struct tree *dt)
	{
		unsigned char lengths[288 + 32];

		/* Special ordering of code length codes */
		static const unsigned char clcidx[19] = {
			16, 17, 18, 0,  8, 7,  9, 6, 10, 5,
			11,  4, 12, 3, 13, 2, 14, 1, 15
		};

		unsigned int hlit, hdist, hclen;
		unsigned int i, num, length;
		int res;

		/* Get 5 bits HLIT (257-286) */
		hlit = getbits_base(d, 5, 257);

		/* Get 5 bits HDIST (1-32) */
		hdist = getbits_base(d, 5, 1);

		/* Get 4 bits HCLEN (4-19) */
		hclen = getbits_base(d, 4, 4);

		/*
		* The RFC limits the range of HLIT to 286, but lists HDIST as range
		* 1-32, even though distance codes 30 and 31 have no meaning. While
		* we could allow the full range of HLIT and HDIST to make it possible
		* to decode the fixed trees with this function, we consider it an
		* error here.
		*
		* See also: https://github.com/madler/zlib/issues/82
		*/
		if (hlit > 286 || hdist > 30) {
			return TINF_DATA_ERROR;
		}

		for (i = 0; i < 19; ++i) {
			lengths[i] = 0;
		}

		/* Read code lengths for code length alphabet */
		for (i = 0; i < hclen; ++i) {
			/* Get 3 bits code length (0-7) */
			unsigned int clen = getbits(d, 3);

			lengths[clcidx[i]] = clen;
		}

		/* Build code length tree (in literal/length tree to save space) */
		res = build_tree(lt, lengths, 19);

		if (res != TINF_OK) {
			return res;
		}

		/* Check code length tree is not empty */
		if (lt->max_sym == -1) {
			return TINF_DATA_ERROR;
		}

		/* Decode code lengths for the dynamic trees */
		for (num = 0; num < hlit + hdist; ) {
			int sym = decode_symbol(d, lt);

			if (sym > lt->max_sym) {
				return TINF_DATA_ERROR;
			}

			switch (sym) {
			case 16:
				/* Copy previous code length 3-6 times (read 2 bits) */
				if (num == 0) {
					return TINF_DATA_ERROR;
				}
				sym = lengths[num - 1];
				length = getbits_base(d, 2, 3);
				break;
			case 17:
				/* Repeat code length 0 for 3-10 times (read 3 bits) */
				sym = 0;
				length = getbits_base(d, 3, 3);
				break;
			case 18:
				/* Repeat code length 0 for 11-138 times (read 7 bits) */
				sym = 0;
				length = getbits_base(d, 7, 11);
				break;
			default:
				/* Values 0-15 represent the actual code lengths */
				length = 1;
				break;
			}

			if (length > hlit + hdist - num) {
				return TINF_DATA_ERROR;
			}

			while (length--) {
				lengths[num++] = sym;
			}
		}

		/* Check EOB symbol is present */
		if (lengths[256] == 0) {
			return TINF_DATA_ERROR;
		}

		/* Build dynamic trees */
		res = build_tree(lt, lengths, hlit);

		if (res != TINF_OK) {
			return res;
		}

		res = build_tree(dt, lengths + hlit, hdist);

		if (res != TINF_OK) {
			return res;
		}

		return TINF_OK;
	}

	/* -- Block inflate functions -- */

	/* Given a stream and two trees, inflate a block of data */
	static int inflate_block_data(struct data *d, struct tree *lt,
									struct tree *dt)
	{
		/* Extra bits and base tables for length codes */
		static const unsigned char length_bits[30] = {
			0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
			1, 1, 2, 2, 2, 2, 3, 3, 3, 3,
			4, 4, 4, 4, 5, 5, 5, 5, 0, 127
		};

		static const unsigned short length_base[30] = {
			3,  4,  5,   6,   7,   8,   9,  10,  11,  13,
			15, 17, 19,  23,  27,  31,  35,  43,  51,  59,
			67, 83, 99, 115, 131, 163, 195, 227, 258,   0
		};

		/* Extra bits and base tables for distance codes */
		static const unsigned char dist_bits[30] = {
			0, 0,  0,  0,  1,  1,  2,  2,  3,  3,
			4, 4,  5,  5,  6,  6,  7,  7,  8,  8,
			9, 9, 10, 10, 11, 11, 12, 12, 13, 13
		};

		static const unsigned short dist_base[30] = {
			1,    2,    3,    4,    5,    7,    9,    13,    17,    25,
			33,   49,   65,   97,  129,  193,  257,   385,   513,   769,
			1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
		};

		for (;;) {
			int sym = decode_symbol(d, lt);

			/* Check for overflow in bit reader */
			if (d->overflow) {
				return TINF_DATA_ERROR;
			}

			if (sym < 256) {
				if (d->dest == d->dest_end) {
					return TINF_BUF_ERROR;
				}
				*d->dest++ = sym;
			}
			else {
				int length, dist, offs;
				int i;

				/* Check for end of block */
				if (sym == 256) {
					return TINF_OK;
				}

				/* Check sym is within range and distance tree is not empty */
				if (sym > lt->max_sym || sym - 257 > 28 || dt->max_sym == -1) {
					return TINF_DATA_ERROR;
				}

				sym -= 257;

				/* Possibly get more bits from length code */
				length = getbits_base(d, length_bits[sym],
										length_base[sym]);

				dist = decode_symbol(d, dt);

				/* Check dist is within range */
				if (dist > dt->max_sym || dist > 29) {
					return TINF_DATA_ERROR;
				}

				/* Possibly get more bits from distance code */
				offs = getbits_base(d, dist_bits[dist],
										dist_base[dist]);

				if (offs > d->dest - d->dest_start) {
					return TINF_DATA_ERROR;
				}

				if (d->dest_end - d->dest < length) {
					return TINF_BUF_ERROR;
				}

				/* Copy match */
				for (i = 0; i < length; ++i) {
					d->dest[i] = d->dest[i - offs];
				}

				d->dest += length;
			}
		}
	}

	/* Inflate an uncompressed block of data */
	static int inflate_uncompressed_block(struct data *d)
	{
		unsigned int length, invlength;

		if (d->source_end - d->source < 4) {
			return TINF_DATA_ERROR;
		}

		/* Get length */
		length = read_le16(d->source);

		/* Get one's complement of length */
		invlength = read_le16(d->source + 2);

		/* Check length */
		if (length != (~invlength & 0x0000FFFF)) {
			return TINF_DATA_ERROR;
		}

		d->source += 4;

		if (d->source_end - d->source < length) {
			return TINF_DATA_ERROR;
		}

		if (d->dest_end - d->dest < length) {
			return TINF_BUF_ERROR;
		}

		/* Copy block */
		while (length--) {
			*d->dest++ = *d->source++;
		}

		/* Make sure we start next block on a byte boundary */
		d->tag = 0;
		d->bitcount = 0;

		return TINF_OK;
	}

	/* Inflate a block of data compressed with fixed Huffman trees */
	static int inflate_fixed_block(struct data *d)
	{
		/* Build fixed Huffman trees */
		build_fixed_trees(&d->ltree, &d->dtree);

		/* Decode block using fixed trees */
		return inflate_block_data(d, &d->ltree, &d->dtree);
	}

	/* Inflate a block of data compressed with dynamic Huffman trees */
	static int inflate_dynamic_block(struct data *d)
	{
		/* Decode trees from stream */
		int res = decode_trees(d, &d->ltree, &d->dtree);

		if (res != TINF_OK) {
			return res;
		}

		/* Decode block using decoded trees */
		return inflate_block_data(d, &d->ltree, &d->dtree);
	}

	/* -- Public functions -- */

	/* Inflate stream from source to dest */
	int uncompress(void *dest, unsigned int *destLen,
						const void *source, unsigned int sourceLen)
	{
		struct data d;
		int bfinal;

		/* Initialise data */
		d.source = (const unsigned char *) source;
		d.source_end = d.source + sourceLen;
		d.tag = 0;
		d.bitcount = 0;
		d.overflow = 0;

		d.dest = (unsigned char *) dest;
		d.dest_start = d.dest;
		d.dest_end = d.dest + *destLen;

		do {
			unsigned int btype;
			int res;

			/* Read final block flag */
			bfinal = getbits(&d, 1);

			/* Read block type (2 bits) */
			btype = getbits(&d, 2);

			/* Decompress block */
			switch (btype) {
			case 0:
				/* Decompress uncompressed block */
				res = inflate_uncompressed_block(&d);
				break;
			case 1:
				/* Decompress block with fixed Huffman trees */
				res = inflate_fixed_block(&d);
				break;
			case 2:
				/* Decompress block with dynamic Huffman trees */
				res = inflate_dynamic_block(&d);
				break;
			default:
				res = TINF_DATA_ERROR;
				break;
			}

			if (res != TINF_OK) {
				return res;
			}
		} while (!bfinal);

		/* Check for overflow in bit reader */
		if (d.overflow) {
			return TINF_DATA_ERROR;
		}

		*destLen = d.dest - d.dest_start;

		return TINF_OK;
	}

	//////////////////
	/// tinfgzip.c ///
	//////////////////
	typedef enum {
		FTEXT    = 1,
		FHCRC    = 2,
		FEXTRA   = 4,
		FNAME    = 8,
		FCOMMENT = 16
	} gzip_flag;

	static unsigned int read_le32(const unsigned char *p)
	{
		return ((unsigned int) p[0])
			| ((unsigned int) p[1] << 8)
			| ((unsigned int) p[2] << 16)
			| ((unsigned int) p[3] << 24);
	}

	int gzip_uncompress(void *dest, unsigned int *destLen,
							const void *source, unsigned int sourceLen)
	{
		const unsigned char *src = (const unsigned char *) source;
		unsigned char *dst = (unsigned char *) dest;
		const unsigned char *start;
		unsigned int dlen, crc32_value;
		int res;
		unsigned char flg;

		/* -- Check header -- */

		/* Check room for at least 10 byte header and 8 byte trailer */
		if (sourceLen < 18) {
			return TINF_DATA_ERROR;
		}

		/* Check id bytes */
		if (src[0] != 0x1F || src[1] != 0x8B) {
			return TINF_DATA_ERROR;
		}

		/* Check method is deflate */
		if (src[2] != 8) {
			return TINF_DATA_ERROR;
		}

		/* Get flag byte */
		flg = src[3];

		/* Check that reserved bits are zero */
		if (flg & 0xE0) {
			return TINF_DATA_ERROR;
		}

		/* -- Find start of compressed data -- */

		/* Skip base header of 10 bytes */
		start = src + 10;

		/* Skip extra data if present */
		if (flg & FEXTRA) {
			unsigned int xlen = read_le16(start);

			if (xlen > sourceLen - 12) {
				return TINF_DATA_ERROR;
			}

			start += xlen + 2;
		}

		/* Skip file name if present */
		if (flg & FNAME) {
			do {
				if (start - src >= sourceLen) {
					return TINF_DATA_ERROR;
				}
			} while (*start++);
		}

		/* Skip file comment if present */
		if (flg & FCOMMENT) {
			do {
				if (start - src >= sourceLen) {
					return TINF_DATA_ERROR;
				}
			} while (*start++);
		}

		/* Check header crc if present */
		if (flg & FHCRC) {
			unsigned int hcrc;

			if (start - src > sourceLen - 2) {
				return TINF_DATA_ERROR;
			}

			hcrc = read_le16(start);

			if (hcrc != (crc32(src, start - src) & 0x0000FFFF)) {
				return TINF_DATA_ERROR;
			}

			start += 2;
		}

		/* -- Get decompressed length -- */

		dlen = read_le32(&src[sourceLen - 4]);

		if (dlen > *destLen) {
			return TINF_BUF_ERROR;
		}

		/* -- Get CRC32 checksum of original data -- */

		crc32_value = read_le32(&src[sourceLen - 8]);

		/* -- Decompress data -- */

		if ((src + sourceLen) - start < 8) {
			return TINF_DATA_ERROR;
		}

		res = uncompress(dst, destLen, start,
							(src + sourceLen) - start - 8);

		if (res != TINF_OK) {
			return TINF_DATA_ERROR;
		}

		if (*destLen != dlen) {
			return TINF_DATA_ERROR;
		}

		/* -- Check CRC32 checksum -- */

		if (crc32_value != crc32(dst, dlen)) {
			return TINF_DATA_ERROR;
		}

		return TINF_OK;
	}

	//////////////////
	/// tinfzlib.c ///
	//////////////////

	static unsigned int read_be32(const unsigned char *p)
	{
		return ((unsigned int) p[0] << 24)
			| ((unsigned int) p[1] << 16)
			| ((unsigned int) p[2] << 8)
			| ((unsigned int) p[3]);
	}

	int zlib_uncompress(void *dest, unsigned int *destLen,
							const void *source, unsigned int sourceLen)
	{
		const unsigned char *src = (const unsigned char *) source;
		unsigned char *dst = (unsigned char *) dest;
		unsigned int a32;
		int res;
		unsigned char cmf, flg;

		/* -- Check header -- */

		/* Check room for at least 2 byte header and 4 byte trailer */
		if (sourceLen < 6) {
			return TINF_DATA_ERROR;
		}

		/* Get header bytes */
		cmf = src[0];
		flg = src[1];

		/* Check checksum */
		if ((256 * cmf + flg) % 31) {
			return TINF_DATA_ERROR;
		}

		/* Check method is deflate */
		if ((cmf & 0x0F) != 8) {
			return TINF_DATA_ERROR;
		}

		/* Check window size is valid */
		if ((cmf >> 4) > 7) {
			return TINF_DATA_ERROR;
		}

		/* Check there is no preset dictionary */
		if (flg & 0x20) {
			return TINF_DATA_ERROR;
		}

		/* -- Get Adler-32 checksum of original data -- */

		a32 = read_be32(&src[sourceLen - 4]);

		/* -- Decompress data -- */

		res = uncompress(dst, destLen, src + 2, sourceLen - 6);

		if (res != TINF_OK) {
			return TINF_DATA_ERROR;
		}

		/* -- Check Adler-32 checksum -- */

		if (a32 != adler32(dst, *destLen)) {
			return TINF_DATA_ERROR;
		}

		return TINF_OK;
	}

	/////////////////
	/// adler32.c ///
	/////////////////

	#define A32_BASE 65521
	#define A32_NMAX 5552

	unsigned int adler32(const void *data, unsigned int length)
	{
		const unsigned char *buf = (const unsigned char *) data;

		unsigned int s1 = 1;
		unsigned int s2 = 0;

		while (length > 0) {
			int k = length < A32_NMAX ? length : A32_NMAX;
			int i;

			for (i = k / 16; i; --i, buf += 16) {
				s1 += buf[0];
				s2 += s1;
				s1 += buf[1];
				s2 += s1;
				s1 += buf[2];
				s2 += s1;
				s1 += buf[3];
				s2 += s1;
				s1 += buf[4];
				s2 += s1;
				s1 += buf[5];
				s2 += s1;
				s1 += buf[6];
				s2 += s1;
				s1 += buf[7];
				s2 += s1;

				s1 += buf[8];
				s2 += s1;
				s1 += buf[9];
				s2 += s1;
				s1 += buf[10];
				s2 += s1;
				s1 += buf[11];
				s2 += s1;
				s1 += buf[12];
				s2 += s1;
				s1 += buf[13];
				s2 += s1;
				s1 += buf[14];
				s2 += s1;
				s1 += buf[15];
				s2 += s1;
			}

			for (i = k % 16; i; --i) {
				s1 += *buf++;
				s2 += s1;
			}

			s1 %= A32_BASE;
			s2 %= A32_BASE;

			length -= k;
		}

		return (s2 << 16) | s1;
	}

	///////////////
	/// crc32.c ///
	///////////////

	static const unsigned int crc32tab[16] = {
		0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190,
		0x6B6B51F4, 0x4DB26158, 0x5005713C, 0xEDB88320, 0xF00F9344,
		0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278,
		0xBDBDF21C
	};

	unsigned int crc32(const void *data, unsigned int length)
	{
		const unsigned char *buf = (const unsigned char *) data;
		unsigned int crc = 0xFFFFFFFF;
		unsigned int i;

		if (length == 0) {
			return 0;
		}

		for (i = 0; i < length; ++i) {
			crc ^= buf[i];
			crc = crc32tab[crc & 0x0F] ^ (crc >> 4);
			crc = crc32tab[crc & 0x0F] ^ (crc >> 4);
		}

		return crc ^ 0xFFFFFFFF;
	}
}