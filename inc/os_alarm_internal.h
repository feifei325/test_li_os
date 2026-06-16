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

#ifndef AUTOSAROS_INC_OS_ALARM_INTERNAL_H
#define AUTOSAROS_INC_OS_ALARM_INTERNAL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Including File */
#include <nuttx/config.h>
#include <nuttx/hrtimer.h>
#include "Os_Types.h"
#include "os_alarm_types.h"
#include "os_counter_types.h"
#include "os_context_internal.h"

/* Global Enumeration Definition */
typedef enum {
	OS_ALARM_STATE_UNUSED = 0,
	OS_ALARM_STATE_ACTIVE,
	OS_ALARM_STATE_EXPIRED
} os_alarm_state_t;

/* Alarm action types per AUTOSAR OS specification */
typedef enum {
	OS_ALARM_ACTION_ACTIVATETASK = 0,
	OS_ALARM_ACTION_SETEVENT,
	OS_ALARM_ACTION_ALARMCALLBACK,
	OS_ALARM_ACTION_INCREMENTCOUNTER
} os_alarm_action_type_t;

/* Alarm action definition */
struct os_alarm_action_s {
	os_alarm_action_type_t action_type;
	union {
		TaskType task_id;
		struct {
			TaskType task_id;
			os_event_mask_t event_mask;
		} set_event;
		void (*callback)(void);
		CounterType counter_id;
	} action;
};
typedef struct os_alarm_action_s os_alarm_action_t;

/* Alarm instance */
struct os_alarm_inst {
	struct hrtimer_s hrtimer; /* must come first for hrtimer compatibility */
	os_action_cfg_t action_cfg;
	os_alarm_state_t state;
	TickType alarm_time;
	TickType cycle_time;
};

/* Alarm configuration */
struct os_alarm_cfg_s {
	os_alarm_inst_t *obj_desc;
	os_counter_cfg_t *counter;
	AlarmType alarm_id;
	const char *alarm_name;
	os_alarm_action_t alarm_action;
	TickType autostart_time;
	TickType autostart_cycle;
	boolean autostart;
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	ApplicationIDType owner_app_id;
	uint32 access_app_mask;
#endif
};

/* Global Macro Definition */
#define OS_ALARM_GET_INSTANCE_REF(alarm_cfg) ((alarm_cfg)->obj_desc)
#define OS_ALARM_GET_COUNTER_REF(alarm_cfg) ((alarm_cfg)->counter)
#define OS_ALARM_GET_STATE(alarm_cfg) ((alarm_cfg)->obj_desc->state)
#define OS_ALARM_GET_ALARM_TIME(alarm_cfg) ((alarm_cfg)->obj_desc->alarm_time)
#define OS_ALARM_GET_CYCLE_TIME(alarm_cfg) ((alarm_cfg)->obj_desc->cycle_time)

DeclareOsRefTable_H(alarm)

/* Global Variable Declaration */
#define OS_START_SEC_CONST
#include "os_memmap.h"
extern CONSTP2CONST(os_alarm_cfg_t, AUTOMATIC, OS_CONST) os_alarm_cfg_ref_table[];
extern CONST(OsObjIndexType, OS_CONST) os_alarm_cfg_ref_table_size;
#define OS_STOP_SEC_CONST
#include "os_memmap.h"

/* Global Function Declaration */
#define OS_START_SEC_CODE
#include "os_memmap.h"

extern FUNC(void, OS_CODE) os_alarm_init(const os_alarm_cfg_t *const os_alarm_cfg_table[], OsObjIndexType size);

#define OS_STOP_SEC_CODE
#include "os_memmap.h"

#ifdef __cplusplus
}
#endif

#endif /* AUTOSAROS_INC_OS_ALARM_INTERNAL_H */
