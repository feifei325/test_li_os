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
#include "Os_Types.h"
#include "os_alarm.h"
#include "os_alarm_internal.h"
#include "os_counter.h"
#include "os_core.h"
#include "os_task.h"
#include "os_event.h"
#include "os_application.h"

/* Static helper: validate alarm ID */
static inline boolean os_alarm_is_valid(AlarmType alarm_id)
{
	boolean return_value = TRUE;

	if (UNLIKELY(alarm_id >= (AlarmType)os_alarm_cfg_ref_table_size)) {
		return_value = FALSE;
	}

	return return_value;
}

/* Static helper: check alarm access rights */
static inline Os_StatusType os_alarm_check_access(const os_alarm_cfg_t *alarm_cfg,
						   const os_ctx_cfg_t *current_context)
{
	const os_app_cfg_t *app_cfg;

	app_cfg = os_app_cfg_ref_table[alarm_cfg->owner_app_id];
	if (UNLIKELY(app_cfg->core_id != os_get_core_id())) {
		return OS_STATUS_CORE;
	}
	if (UNLIKELY(APPLICATION_ACCESSIBLE != app_cfg->instance->state)) {
		return OS_STATUS_NOTACCESSIBLE_1;
	}
#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
	if (UNLIKELY(OS_STATUS_OK != os_app_check_access(OS_CONTEXT_GET_CURRENT_APPID(current_context),
							 alarm_cfg->access_app_mask))) {
		return OS_STATUS_ACCESSRIGHTS_1;
	}
#else
	UNUSED(current_context);
#endif

	return OS_STATUS_OK;
}

/* hrtimer callback for alarm expiration - matches hrtimer_callback_t signature */
static FUNC(void, OS_CODE) os_alarm_expiry_callback(struct hrtimer_s *hrtimer)
{
	const os_action_cfg_t *action_cfg = (const os_action_cfg_t *)(hrtimer->arg);
	const os_alarm_cfg_t *alarm_cfg = action_cfg->arg;
	os_alarm_inst_t *alarm_inst = alarm_cfg->obj_desc;

	/* Handle cyclic alarm reload */
	if (alarm_inst->cycle_time != (TickType)0) {
		os_counter_reload_action(action_cfg, alarm_inst->cycle_time);
	} else {
		alarm_inst->state = OS_ALARM_STATE_EXPIRED;
	}

	/* Execute the alarm action */
	switch (alarm_cfg->alarm_action.action_type) {
	case OS_ALARM_ACTION_ACTIVATETASK:
		os_activate_task(alarm_cfg->alarm_action.action.task_id);
		break;
	case OS_ALARM_ACTION_SETEVENT:
		os_set_event(alarm_cfg->alarm_action.action.set_event.task_id,
			     alarm_cfg->alarm_action.action.set_event.event_mask);
		break;
	case OS_ALARM_ACTION_ALARMCALLBACK:
		if (alarm_cfg->alarm_action.action.callback != NULL) {
			alarm_cfg->alarm_action.action.callback();
		}
		break;
	case OS_ALARM_ACTION_INCREMENTCOUNTER:
		os_counter_increment(alarm_cfg->alarm_action.action.counter_id);
		break;
	default:
		break;
	}
}

#define OS_START_SEC_CODE
#include "os_memmap.h"

FUNC(void, OS_CODE) os_alarm_init(const os_alarm_cfg_t *const os_alarm_cfg_table[], OsObjIndexType size)
{
	const os_alarm_cfg_t *alarm_cfg = NULL;
	os_alarm_inst_t *alarm_inst = NULL;
	const os_app_cfg_t *app_cfg = NULL;
	CoreIdType core_id = os_get_core_id();

	if ((os_alarm_cfg_table == NULL) || (size == (OsObjIndexType)0)) {
		return;
	}

	for (OsObjIndexType i = 0; i < size; i++) {
		alarm_cfg = os_alarm_cfg_table[i];
		if (alarm_cfg == NULL) {
			continue;
		}
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
		app_cfg = os_app_cfg_ref_table[alarm_cfg->owner_app_id];
		if (app_cfg->core_id != core_id) {
			continue;
		}
#endif
		alarm_inst = alarm_cfg->obj_desc;
		alarm_inst->state = OS_ALARM_STATE_UNUSED;
		alarm_inst->alarm_time = (TickType)0;
		alarm_inst->cycle_time = (TickType)0;

		alarm_inst->action_cfg.hrtimer = &alarm_inst->hrtimer;
		alarm_inst->action_cfg.counter = alarm_cfg->counter;
		alarm_inst->action_cfg.action_callback = os_alarm_expiry_callback;
		alarm_inst->action_cfg.arg = (void *)alarm_cfg;

		/* Handle autostart alarms */
		if (alarm_cfg->autostart) {
			alarm_inst->state = OS_ALARM_STATE_ACTIVE;
			alarm_inst->alarm_time = alarm_cfg->autostart_time;
			alarm_inst->cycle_time = alarm_cfg->autostart_cycle;
			os_counter_add_rel_action(&alarm_inst->action_cfg, alarm_cfg->autostart_time);
		}
	}
}

FUNC(Os_StatusType, OS_CODE) os_set_alarm(AlarmType alarm_id, TickType increment, TickType cycle)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_alarm_cfg_t *alarm_cfg;
	os_alarm_inst_t *alarm_inst;
	os_int_state_t int_state;
	Os_StatusType status;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_SETRELALARM))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_alarm_is_valid(alarm_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	alarm_cfg = os_alarm_cfg_ref_table[alarm_id];
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	status = os_alarm_check_access(alarm_cfg, current_context);
	if (status != OS_STATUS_OK) {
		return status;
	}
#else
	UNUSED(current_context);
#endif
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(increment > alarm_cfg->counter->max_allowed_value)) {
		return OS_STATUS_VALUE_IS_TOO_HIGH_2;
	}
	if (UNLIKELY((cycle != (TickType)0) && (cycle < alarm_cfg->counter->min_cycle))) {
		return OS_STATUS_VALUE_IS_TOO_LOW_3;
	}
#endif
	alarm_inst = alarm_cfg->obj_desc;

	os_int_suspend_kernel(&int_state);

	/* Cancel existing alarm if active */
	if (alarm_inst->state == OS_ALARM_STATE_ACTIVE) {
		os_counter_delete_action(&alarm_inst->action_cfg);
	}

	alarm_inst->state = OS_ALARM_STATE_ACTIVE;
	alarm_inst->alarm_time = increment;
	alarm_inst->cycle_time = cycle;

	os_counter_add_rel_action(&alarm_inst->action_cfg, increment);

	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

FUNC(Os_StatusType, OS_CODE) os_cancel_alarm(AlarmType alarm_id)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_alarm_cfg_t *alarm_cfg;
	os_alarm_inst_t *alarm_inst;
	os_int_state_t int_state;
	Os_StatusType status;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_CANCELALARM))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_alarm_is_valid(alarm_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	alarm_cfg = os_alarm_cfg_ref_table[alarm_id];
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	status = os_alarm_check_access(alarm_cfg, current_context);
	if (status != OS_STATUS_OK) {
		return status;
	}
#else
	UNUSED(current_context);
#endif
	alarm_inst = alarm_cfg->obj_desc;

	os_int_suspend_kernel(&int_state);

	if (alarm_inst->state != OS_ALARM_STATE_ACTIVE) {
		os_int_resume_global(&int_state);
		return OS_STATUS_STATE_1;
	}

	os_counter_delete_action(&alarm_inst->action_cfg);
	alarm_inst->state = OS_ALARM_STATE_UNUSED;
	alarm_inst->alarm_time = (TickType)0;
	alarm_inst->cycle_time = (TickType)0;

	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

FUNC(Os_StatusType, OS_CODE) os_get_alarm(AlarmType alarm_id, TickType *tick_ref)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_alarm_cfg_t *alarm_cfg;
	os_alarm_inst_t *alarm_inst;
	os_int_state_t int_state;
	Os_StatusType status;
	TickType current_counter_value;
	TickType remaining_ticks;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_GETALARM))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_alarm_is_valid(alarm_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	alarm_cfg = os_alarm_cfg_ref_table[alarm_id];
	if (UNLIKELY(NULL == tick_ref)) {
		return OS_STATUS_PARAM_POINTER_2;
	}
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	status = os_alarm_check_access(alarm_cfg, current_context);
	if (status != OS_STATUS_OK) {
		return status;
	}
#else
	UNUSED(current_context);
#endif
	alarm_inst = alarm_cfg->obj_desc;

	os_int_suspend_kernel(&int_state);

	if (alarm_inst->state != OS_ALARM_STATE_ACTIVE) {
		os_int_resume_global(&int_state);
		return OS_STATUS_STATE_1;
	}

	current_counter_value = os_counter_get_user_value(alarm_cfg->counter);
	remaining_ticks = os_counter_diff(alarm_inst->alarm_time, current_counter_value,
					  alarm_cfg->counter->max_allowed_value);
	*tick_ref = remaining_ticks;

	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

FUNC(Os_StatusType, OS_CODE) os_set_rel_alarm(AlarmType alarm_id, TickType increment, TickType cycle)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_alarm_cfg_t *alarm_cfg;
	os_alarm_inst_t *alarm_inst;
	os_int_state_t int_state;
	Os_StatusType status;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_SETRELALARM))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_alarm_is_valid(alarm_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	alarm_cfg = os_alarm_cfg_ref_table[alarm_id];
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	status = os_alarm_check_access(alarm_cfg, current_context);
	if (status != OS_STATUS_OK) {
		return status;
	}
#else
	UNUSED(current_context);
#endif
	alarm_inst = alarm_cfg->obj_desc;

#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(increment > alarm_cfg->counter->max_allowed_value)) {
		return OS_STATUS_VALUE_IS_TOO_HIGH_2;
	}
	if (UNLIKELY((cycle != (TickType)0) && (cycle < alarm_cfg->counter->min_cycle))) {
		return OS_STATUS_VALUE_IS_TOO_LOW_3;
	}
#endif

	os_int_suspend_kernel(&int_state);

	if (alarm_inst->state == OS_ALARM_STATE_ACTIVE) {
		os_int_resume_global(&int_state);
		return OS_STATUS_STATE_1;
	}

	alarm_inst->state = OS_ALARM_STATE_ACTIVE;
	alarm_inst->cycle_time = cycle;

	/* Calculate absolute alarm time from current counter value */
	TickType current_value = os_counter_get_user_value(alarm_cfg->counter);
	alarm_inst->alarm_time = os_counter_add(current_value, increment, alarm_cfg->counter->max_allowed_value);

	os_counter_add_rel_action(&alarm_inst->action_cfg, increment);

	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

FUNC(Os_StatusType, OS_CODE) os_set_abs_alarm(AlarmType alarm_id, TickType start, TickType cycle)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_alarm_cfg_t *alarm_cfg;
	os_alarm_inst_t *alarm_inst;
	os_int_state_t int_state;
	Os_StatusType status;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_SETABSALARM))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_alarm_is_valid(alarm_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	alarm_cfg = os_alarm_cfg_ref_table[alarm_id];
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	status = os_alarm_check_access(alarm_cfg, current_context);
	if (status != OS_STATUS_OK) {
		return status;
	}
#else
	UNUSED(current_context);
#endif
	alarm_inst = alarm_cfg->obj_desc;

#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(start > alarm_cfg->counter->max_allowed_value)) {
		return OS_STATUS_VALUE_IS_TOO_HIGH_2;
	}
	if (UNLIKELY((cycle != (TickType)0) && (cycle < alarm_cfg->counter->min_cycle))) {
		return OS_STATUS_VALUE_IS_TOO_LOW_3;
	}
#endif

	os_int_suspend_kernel(&int_state);

	if (alarm_inst->state == OS_ALARM_STATE_ACTIVE) {
		os_int_resume_global(&int_state);
		return OS_STATUS_STATE_1;
	}

	alarm_inst->state = OS_ALARM_STATE_ACTIVE;
	alarm_inst->alarm_time = start;
	alarm_inst->cycle_time = cycle;

	os_counter_add_abs_action(&alarm_inst->action_cfg, start);

	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

#define OS_STOP_SEC_CODE
#include "os_memmap.h"
