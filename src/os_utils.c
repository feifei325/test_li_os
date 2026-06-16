/*
 * Copyright (c) 2025 Li Auto Inc. and its affiliates
 * Licensed under the Apache License, Version 2.0(the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/* Including File */
#include <nuttx/config.h>
#include "os_atomic.h"
#include "os_utils.h"
#include "core_cfg.h"

/*
 * Software overflow counter for the 64-bit extended timestamp.
 * Incremented each time the hardware timer wraps around.
 */
static uint32 g_osutils_timer_overflow = 0U;

/*
 * Previous raw hardware counter snapshot used to detect wraparound.
 */
static uint32 g_osutils_last_hw_cnt = 0U;

#define OS_START_SEC_CODE
#include "os_memmap.h"

FUNC(void, OS_CODE) OsUtils_BusyDelayUs(uint32 _us)
{
	volatile uint32 loopCnt;
	uint32 totalLoops;

	if (_us == 0U) {
		return;
	}

	/* Clamp to prevent overflow in multiplication */
	if (_us > (OS_UTILS_BUSYLOOP_MAX / OS_UTILS_LOOPS_PER_US)) {
		_us = OS_UTILS_BUSYLOOP_MAX / OS_UTILS_LOOPS_PER_US;
	}

	totalLoops = _us * OS_UTILS_LOOPS_PER_US;

	for (loopCnt = 0U; loopCnt < totalLoops; loopCnt++) {
		/* Compiler barrier - prevent optimization of the empty loop */
		__asm__ volatile("" : : "r"(loopCnt) : "memory");
	}
}

FUNC(void, OS_CODE) OsUtils_GetTimeStamp(OsUtils_TimeStampType *const pTimeStamp)
{
	uint32 hwCnt;
	uint32 overflowSnapshot;
	sint32 imask;

	if (pTimeStamp == NULL) {
		return;
	}

	/* Disable interrupts to atomically read both the hardware counter
	 * and the software overflow extension. */
	imask = Os_SuspendAllInterrupts();

	hwCnt = Os_GetHwTimerCount();
	overflowSnapshot = g_osutils_timer_overflow;

	/* Detect hardware timer wraparound.
	 * If the current count is less than the previous count and interrupts
	 * were not disabled at that time, we may have missed an overflow IRQ.
	 * Correct the overflow counter here. */
	if (hwCnt < g_osutils_last_hw_cnt) {
		overflowSnapshot++;
		g_osutils_timer_overflow = overflowSnapshot;
	}

	g_osutils_last_hw_cnt = hwCnt;

	Os_ResumeAllInterrupts(imask);

	pTimeStamp->upper = overflowSnapshot;
	pTimeStamp->lower = hwCnt;
}

FUNC(uint32, OS_CODE) OsUtils_TimeStampDiff(
	const OsUtils_TimeStampType *const pStart,
	const OsUtils_TimeStampType *const pEnd)
{
	uint64 start64;
	uint64 end64;
	uint64 diff64;

	if ((pStart == NULL) || (pEnd == NULL)) {
		return 0U;
	}

	/* Assemble 64-bit timestamps */
	start64 = (((uint64)pStart->upper) << 32U) | ((uint64)pStart->lower);
	end64   = (((uint64)pEnd->upper)   << 32U) | ((uint64)pEnd->lower);

	/* Calculate difference with wraparound handling */
	if (end64 >= start64) {
		diff64 = end64 - start64;
	} else {
		/* Timer has wrapped around */
		diff64 = (((uint64)0xFFFFFFFFU) << 32U) | (uint64)0xFFFFFFFFU;
		diff64 = diff64 - start64 + end64 + 1ULL;
	}

	/* Convert hardware ticks to microseconds.
	 * Returns 0 if diff64 is too large to fit in uint32 after conversion. */
	if (diff64 > ((uint64)OS_UTILS_BUSYLOOP_MAX)) {
		return OS_UTILS_BUSYLOOP_MAX;
	}

	return (uint32)diff64;
}

#define OS_STOP_SEC_CODE
#include "os_memmap.h"