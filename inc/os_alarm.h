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

#ifndef AUTOSAROS_INC_OS_ALARM_H
#define AUTOSAROS_INC_OS_ALARM_H

#ifdef __cplusplus
extern "C" {
#endif

/* Including File */
#include <nuttx/config.h>
#include "os_alarm_internal.h"

/* Global Enumeration Definition */

/* Global Type & Structure Definition */

/*! Alarm Instance Description */

/* Global Variable Declaration */

/* Global Function Declaration */

/* Global Macro Definition */
/*! Alarm declare */
#define DeclareAlarm(section, alarm_id)                                                                                 \
	OS_LINK_ENTRY_DECLARE(section, os_obj, os_alarm_inst_t, alarm_id);                                                 \
	OS_LINK_ENTRY_DECLARE(.rodata, os_alarm, os_alarm_cfg_t, alarm_id)

#define ALARMCFGVAR(alarm_id) OS_LINK_ENTRY_NAME(os_alarm, alarm_id)
#define ALARMOBJVAR(alarm_id) OS_LINK_ENTRY_NAME(os_obj, alarm_id)

#define OS_START_SEC_CODE
#include "os_memmap.h"

FUNC(void, OS_CODE) os_alarm_init(const os_alarm_cfg_t *const os_alarm_cfg_table[], OsObjIndexType size);
FUNC(Os_StatusType, OS_CODE) os_set_alarm(AlarmType alarm_id, TickType increment, TickType cycle);
FUNC(Os_StatusType, OS_CODE) os_cancel_alarm(AlarmType alarm_id);
FUNC(Os_StatusType, OS_CODE) os_get_alarm(AlarmType alarm_id, TickType *tick_ref);
FUNC(Os_StatusType, OS_CODE) os_set_rel_alarm(AlarmType alarm_id, TickType increment, TickType cycle);
FUNC(Os_StatusType, OS_CODE) os_set_abs_alarm(AlarmType alarm_id, TickType start, TickType cycle);

#define OS_STOP_SEC_CODE
#include "os_memmap.h"

#ifdef __cplusplus
}
#endif

#endif /* AUTOSAROS_INC_OS_ALARM_H */
