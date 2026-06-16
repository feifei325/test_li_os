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
#include "os_mempool.h"
#include "os_core.h"
#include "os_application.h"
#include "mempool_cfg.h"

#define OS_START_SEC_CODE
#include "os_memmap.h"

static inline boolean os_mempool_is_valid(MemoryPoolIdType mempool_id)
{
	boolean return_value = TRUE;

	if (UNLIKELY(mempool_id >= (MemoryPoolIdType)os_mempool_cfg_ref_table_size)) {
		return_value = FALSE;
	}

	return return_value;
}

static inline boolean os_mempool_is_ptr_in_pool(const os_mempool_cfg_t *mempool_cfg, const void *ptr)
{
	uint8 *pool_start = mempool_cfg->pool_area;
	uint8 *pool_end = pool_start + (mempool_cfg->block_size * mempool_cfg->block_count);
	uint8 *ptr_byte = (uint8 *)ptr;

	return ((ptr_byte >= pool_start) && (ptr_byte < pool_end));
}

static inline boolean os_mempool_is_block_aligned(const os_mempool_cfg_t *mempool_cfg, const void *ptr)
{
	uintptr_t offset = (uintptr_t)((uint8 *)ptr - mempool_cfg->pool_area);

	return ((offset % mempool_cfg->obj_desc->block_size) == 0U);
}

static inline void os_mempool_init_instance(os_mempool_inst_t *inst, const os_mempool_cfg_t *cfg)
{
	uint32 i;
	uint8 *block_ptr;
	os_mempool_free_node_t *node;

	inst->pool_base = cfg->pool_area;
	inst->block_size = OS_MEMPOOL_ALIGN_UP(cfg->block_size);
	inst->block_count = cfg->block_count;
	inst->free_count = cfg->block_count;
	inst->max_free_count = cfg->block_count;
	inst->is_initialized = TRUE;

	inst->free_list = (os_mempool_free_node_t *)(void *)inst->pool_base;
	node = inst->free_list;

	for (i = 0U; i < (inst->block_count - 1U); i++) {
		block_ptr = inst->pool_base + ((i + 1U) * inst->block_size);
		node->next = (os_mempool_free_node_t *)(void *)block_ptr;
		node = node->next;
	}
	node->next = NULL;
}

FUNC(void, OS_CODE) os_mempool_init(const os_mempool_cfg_t *const os_mempool_cfg_table[], OsObjIndexType size)
{
	const os_mempool_cfg_t *mempool_cfg = NULL;
	os_mempool_inst_t *mempool_inst = NULL;
	const os_app_cfg_t *app_cfg = NULL;
	CoreIdType core_id = os_get_core_id();

	for (OsObjIndexType i = 0; i < size; i++) {
		mempool_cfg = os_mempool_cfg_table[i];
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
		app_cfg = os_app_cfg_ref_table[mempool_cfg->owner_app_id];
		if (app_cfg->core_id != core_id) {
			continue;
		}
#else
		(void)app_cfg;
		(void)core_id;
#endif
		mempool_inst = mempool_cfg->obj_desc;
		mempool_inst->pool_base = NULL;
		mempool_inst->free_list = NULL;
		mempool_inst->block_size = 0U;
		mempool_inst->block_count = 0U;
		mempool_inst->free_count = 0U;
		mempool_inst->max_free_count = 0U;
		mempool_inst->is_initialized = FALSE;

		os_mempool_init_instance(mempool_inst, mempool_cfg);
	}
}

FUNC(void *, OS_CODE) os_mempool_alloc(MemoryPoolIdType mempool_id)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_mempool_cfg_t *mempool_cfg;
	const os_app_cfg_t *app_cfg;
	os_mempool_inst_t *mempool_inst;
	os_mempool_free_node_t *node;
	os_int_state_t int_state;
	void *block_ptr = NULL;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_MEMPOOL_ALLOC))) {
		return NULL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return NULL;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_mempool_is_valid(mempool_id))) {
		return NULL;
	}
#endif
	mempool_cfg = os_mempool_cfg_ref_table[mempool_id];
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	app_cfg = os_app_cfg_ref_table[mempool_cfg->owner_app_id];
	if (UNLIKELY(app_cfg->core_id != os_get_core_id())) {
		return NULL;
	}
	if (UNLIKELY(APPLICATION_ACCESSIBLE != app_cfg->instance->state)) {
		return NULL;
	}
#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
	if (UNLIKELY(OS_STATUS_OK != os_app_check_access(OS_CONTEXT_GET_CURRENT_APPID(current_context),
							 mempool_cfg->access_app_mask))) {
		return NULL;
	}
#endif
#else
	(void)app_cfg;
#endif
	mempool_inst = mempool_cfg->obj_desc;

	os_int_suspend_kernel(&int_state);

	if (LIKELY(mempool_inst->is_initialized && (mempool_inst->free_list != NULL))) {
		node = mempool_inst->free_list;
		mempool_inst->free_list = node->next;
		mempool_inst->free_count--;
		block_ptr = (void *)node;
	}

	os_int_resume_global(&int_state);

	return block_ptr;
}

FUNC(Os_StatusType, OS_CODE) os_mempool_free(MemoryPoolIdType mempool_id, void *ptr)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_mempool_cfg_t *mempool_cfg;
	const os_app_cfg_t *app_cfg;
	os_mempool_inst_t *mempool_inst;
	os_mempool_free_node_t *node;
	os_int_state_t int_state;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_MEMPOOL_FREE))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_mempool_is_valid(mempool_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	mempool_cfg = os_mempool_cfg_ref_table[mempool_id];
	if (UNLIKELY(NULL == ptr)) {
		return OS_STATUS_PARAM_POINTER_2;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_mempool_is_ptr_in_pool(mempool_cfg, ptr))) {
		return OS_STATUS_PARAM_POINTER_2;
	}
	if (UNLIKELY(FALSE == os_mempool_is_block_aligned(mempool_cfg, ptr))) {
		return OS_STATUS_PARAM_POINTER_2;
	}
#endif
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	app_cfg = os_app_cfg_ref_table[mempool_cfg->owner_app_id];
	if (UNLIKELY(app_cfg->core_id != os_get_core_id())) {
		return OS_STATUS_CORE;
	}
	if (UNLIKELY(APPLICATION_ACCESSIBLE != app_cfg->instance->state)) {
		return OS_STATUS_NOTACCESSIBLE_1;
	}
#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
	if (UNLIKELY(OS_STATUS_OK != os_app_check_access(OS_CONTEXT_GET_CURRENT_APPID(current_context),
							 mempool_cfg->access_app_mask))) {
		return OS_STATUS_ACCESSRIGHTS_1;
	}
#endif
#else
	(void)app_cfg;
#endif
	mempool_inst = mempool_cfg->obj_desc;

	os_int_suspend_kernel(&int_state);

	if (LIKELY(mempool_inst->is_initialized)) {
		node = (os_mempool_free_node_t *)ptr;
		node->next = mempool_inst->free_list;
		mempool_inst->free_list = node;
		mempool_inst->free_count++;
		if (mempool_inst->free_count > mempool_inst->max_free_count) {
			mempool_inst->max_free_count = mempool_inst->free_count;
		}
	}

	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

FUNC(Os_StatusType, OS_CODE) os_mempool_get_free_block_count(MemoryPoolIdType mempool_id, uint32 *count)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_mempool_cfg_t *mempool_cfg;
	const os_app_cfg_t *app_cfg;
	os_mempool_inst_t *mempool_inst;
	os_int_state_t int_state;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_MEMPOOL_STATUS))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_mempool_is_valid(mempool_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	mempool_cfg = os_mempool_cfg_ref_table[mempool_id];
	if (UNLIKELY(NULL == count)) {
		return OS_STATUS_PARAM_POINTER_2;
	}
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	app_cfg = os_app_cfg_ref_table[mempool_cfg->owner_app_id];
	if (UNLIKELY(app_cfg->core_id != os_get_core_id())) {
		return OS_STATUS_CORE;
	}
	if (UNLIKELY(APPLICATION_ACCESSIBLE != app_cfg->instance->state)) {
		return OS_STATUS_NOTACCESSIBLE_1;
	}
#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
	if (UNLIKELY(OS_STATUS_OK != os_app_check_access(OS_CONTEXT_GET_CURRENT_APPID(current_context),
							 mempool_cfg->access_app_mask))) {
		return OS_STATUS_ACCESSRIGHTS_1;
	}
#endif
#else
	(void)app_cfg;
#endif
	mempool_inst = mempool_cfg->obj_desc;

	os_int_suspend_kernel(&int_state);
	*count = mempool_inst->free_count;
	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

FUNC(Os_StatusType, OS_CODE) os_mempool_get_total_block_count(MemoryPoolIdType mempool_id, uint32 *count)
{
	const os_ctx_cfg_t *const current_context = os_context_get_contexthdl();
	const os_mempool_cfg_t *mempool_cfg;
	const os_app_cfg_t *app_cfg;
	os_mempool_inst_t *mempool_inst;
	os_int_state_t int_state;

	if (UNLIKELY(FALSE == os_context_check_curcontext_id(current_context, OS_CONTEXT_MEMPOOL_STATUS))) {
		return OS_STATUS_CALLEVEL;
	}
	if (UNLIKELY(TRUE == os_context_check_irq_disabled(current_context))) {
		return OS_STATUS_DISABLEDINT;
	}
#if (CONFIG_RT_FRAMEWORK_EXTENDED_STATUS == 1)
	if (UNLIKELY(FALSE == os_mempool_is_valid(mempool_id))) {
		return OS_STATUS_ID_1;
	}
#endif
	mempool_cfg = os_mempool_cfg_ref_table[mempool_id];
	if (UNLIKELY(NULL == count)) {
		return OS_STATUS_PARAM_POINTER_2;
	}
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	app_cfg = os_app_cfg_ref_table[mempool_cfg->owner_app_id];
	if (UNLIKELY(app_cfg->core_id != os_get_core_id())) {
		return OS_STATUS_CORE;
	}
	if (UNLIKELY(APPLICATION_ACCESSIBLE != app_cfg->instance->state)) {
		return OS_STATUS_NOTACCESSIBLE_1;
	}
#if (CONFIG_RT_FRAMEWORK_ACCESSCHECK == 1)
	if (UNLIKELY(OS_STATUS_OK != os_app_check_access(OS_CONTEXT_GET_CURRENT_APPID(current_context),
							 mempool_cfg->access_app_mask))) {
		return OS_STATUS_ACCESSRIGHTS_1;
	}
#endif
#else
	(void)app_cfg;
#endif
	mempool_inst = mempool_cfg->obj_desc;

	os_int_suspend_kernel(&int_state);
	*count = mempool_inst->block_count;
	os_int_resume_global(&int_state);

	return OS_STATUS_OK;
}

#define OS_STOP_SEC_CODE
#include "os_memmap.h"
