/* SPDX-License-Identifier: GPL-2.0-only */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include "mw12_nor_policy.h"

int main(void)
{
	unsigned int a, n, sr1, sr2;
	unsigned long tests = 0;

	for (a = 0; a < MW12_NOR_SIZE; ++a) {
		assert(mw12_nor_range_writable(a, 1) ==
		       (a >= 0x50000 && a < 0xeb0000));
		++tests;
	}
	assert(!mw12_nor_range_writable(0, MW12_NOR_SIZE));
	assert(!mw12_nor_range_writable(0x50000, 0));
	assert(!mw12_nor_range_writable(0x50000, ULLONG_MAX));
	assert(!mw12_nor_range_writable(ULLONG_MAX, 1));
	assert(mw12_nor_range_writable(0x50000, 0xe40000));
	assert(!mw12_nor_range_writable(0x4ffff, 2));
	assert(!mw12_nor_range_writable(0xe8ffff, 2));
	assert(!mw12_nor_range_writable(0xe9ffff, 2));
	assert(!mw12_nor_range_writable(0xeaffff, 2));
	assert(!mw12_nor_range_writable(0xffffff, 2));
	assert(mw12_nor_range_writable(0xe90000, 0x10000));
	assert(mw12_nor_range_writable(0xea0000, 0x10000));
	for (a = 0; a < 1024; ++a) {
		for (n = 1; n < 1024; ++n) {
			unsigned int chunk = mw12_nor_page_chunk(a, n);
			assert(chunk && chunk <= n && chunk <= 256);
			assert((a / 256) == ((a + chunk - 1) / 256));
			if (chunk < n)
				assert(((a + chunk) % 256) == 0);
			++tests;
		}
	}
	for (sr1 = 0; sr1 < 256; ++sr1) {
		for (sr2 = 0; sr2 < 256; ++sr2) {
			int expected = !(sr1 & 1) && !(sr1 & 0x7c) &&
				!(sr2 & 0x40) && !(sr2 & 0x84);
			assert(mw12_nor_status_writable(sr1, sr2, 0, 0) == expected);
			assert(mw12_nor_status_writable(sr1, sr2, 0, 1) == expected);
			assert(!mw12_nor_status_writable(sr1, sr2, 4, 1));
			++tests;
		}
	}
	assert(mw12_nor_status_writable(0, 2, 0, 1)); /* QE preserved. */
	assert(mw12_nor_status_writable(2, 2, 0, 1)); /* WEL is not BP. */
	assert(!mw12_nor_status_writable(0, 0x40, 0, 0)); /* CMP. */
	assert(!mw12_nor_status_writable(0x04, 0, 0, 0)); /* BP0. */
	printf("NOR policy checks passed: %lu exhaustive cases plus boundaries\n", tests);
	return 0;
}
