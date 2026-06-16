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

#ifndef AUTOSAROS_INC_UTILS_H
#define AUTOSAROS_INC_UTILS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Including File */
#include <nuttx/config.h>
#include "Os_Types.h"
#include "os_utils_types.h"

/* Global Macro Definition */

/*! Maximum busy-wait loop count to prevent infinite spin */
#define OS_UTILS_BUSYLOOP_MAX ((uint32)0xFFFFFFFFU)

/*! Convert milliseconds to microseconds */
#define OS_UTILS_MS_TO_US(_ms) ((uint32)(_ms) * 1000U)

/*! Convert microseconds to milliseconds (rounded down) */
#define OS_UTILS_US_TO_MS(_us) ((uint32)(_us) / 1000U)

/* Global Type & Structure Definition */

/*! OSUtils time stamp structure for lightweight timing */
typedef struct {
	uint32 upper;  /*!< Upper 32 bits of the timestamp */
	uint32 lower;  /*!< Lower 32 bits of the timestamp */
} OsUtils_TimeStampType;

/* Global Function Declaration */
#define OS_START_SEC_CODE
#include "os_memmap.h"

/*!  \brief         Perform a busy-wait delay for the specified number of
 *                  microseconds. This should only be used in early boot or
 *                  shutdown contexts where the system timer is unavailable.
 *  \details        Loops for approximately _us microseconds based on a
 *                  calibrated loop counter. Accuracy depends on CPU frequency.
 *
 *  \param[in]      _us  Delay duration in microseconds
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \context        KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(void, OS_CODE) OsUtils_BusyDelayUs(uint32 _us);

/*!  \brief         Read a free-running 64-bit timestamp from the platform
 *                  timer. Combines the hardware counter with an overflow
 *                  tracking variable to provide a monotonic wide counter.
 *  \details        Disables interrupts briefly to atomically read both the
 *                  hardware counter and the software overflow extension.
 *
 *  \param[in]      None
 *  \param[out]     pTimeStamp  Pointer to the timestamp structure to fill
 *
 *  \return         None
 *
 *  \context        ANY|TASK|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(void, OS_CODE) OsUtils_GetTimeStamp(OsUtils_TimeStampType *const pTimeStamp);

/*!  \brief         Compare two timestamps and return the difference in
 *                  microseconds.
 *  \details        Handles 64-bit wraparound correctly.
 *
 *  \param[in]      pStart  Pointer to the start timestamp
 *  \param[in]      pEnd    Pointer to the end timestamp
 *  \param[out]     None
 *
 *  \return         Elapsed time in microseconds (end - start)
 *
 *  \context        ANY|TASK|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(uint32, OS_CODE) OsUtils_TimeStampDiff(
	const OsUtils_TimeStampType *const pStart,
	const OsUtils_TimeStampType *const pEnd);

#define OS_STOP_SEC_CODE
#include "os_memmap.h"

#ifdef __cplusplus
}
#endif

#endif /* AUTOSAROS_INC_UTILS_H */