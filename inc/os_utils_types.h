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

#ifndef AUTOSAROS_INC_UTILS_TYPES_H
#define AUTOSAROS_INC_UTILS_TYPES_H

/* Including File */
#include "Os_Types.h"

/*
 * Constants for OS Utils module configuration.
 * These values are tuned for the target platform and should be adjusted
 * per-platform via Kconfig / core_cfg.h overrides.
 */

/*! Default CPU frequency in MHz used for busy-loop calibration */
#ifndef OS_UTILS_CPU_FREQ_MHZ
#define OS_UTILS_CPU_FREQ_MHZ (200U)
#endif

/*! Approximate loop iterations per microsecond at the default frequency.
 *  Derived empirically: one iteration ~5 CPU cycles on Cortex-R52 at 200 MHz */
#ifndef OS_UTILS_LOOPS_PER_US
#define OS_UTILS_LOOPS_PER_US (40U)
#endif

#endif /* AUTOSAROS_INC_UTILS_TYPES_H */