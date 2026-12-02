/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef MW12_NOR_POLICY_H
#define MW12_NOR_POLICY_H

#define MW12_NOR_SIZE       0x1000000ULL
#define MW12_NOR_ERASE_SIZE 0x10000U
#define MW12_NOR_PAGE_SIZE  256U

/* Actual callbacks use this second fence, independently of MTD flags. */
static inline int mw12_nor_range_writable(unsigned long long start,
					unsigned long long len)
{
	static const unsigned int regions[][2] = {
		{ 0x050000, 0xe90000 },
		{ 0xe90000, 0xea0000 },
		{ 0xea0000, 0xeb0000 },
	};
	unsigned int i;

	if (!len || start >= MW12_NOR_SIZE || len > MW12_NOR_SIZE - start)
		return 0;
	for (i = 0; i < sizeof(regions) / sizeof(regions[0]); ++i)
		if (start >= regions[i][0] && start < regions[i][1] &&
		    len <= regions[i][1] - start)
			return 1;
	return 0;
}

static inline unsigned int mw12_nor_page_chunk(unsigned int address,
					       unsigned int remaining)
{
	unsigned int count = MW12_NOR_PAGE_SIZE - (address & 255U);

	return count < remaining ? count : remaining;
}

/* Reject any BP/TB/SEC setting, CMP, or suspended operation conservatively.
 * BH SR1[6:2] = BP4..0. Winbond SR1[6:2] = SEC,TB,BP2..0.
 * BH SR2[7,2] = SUS1,SUS2; Winbond SR2[7] = SUS, bit2 reserved.
 * Winbond SR3[2] = WPS (individual lock scheme), unsupported here.
 */
static inline int mw12_nor_status_writable(unsigned int sr1,
		unsigned int sr2, unsigned int sr3, int winbond)
{
	return !(sr1 & 0x7dU) && !(sr2 & 0xc4U) &&
		(!winbond || !(sr3 & 0x04U));
}
#endif
