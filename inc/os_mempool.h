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

#ifndef OS_MEMPOOL_H
#define OS_MEMPOOL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Including File */
#include <nuttx/config.h>
#include "os_mempool_internal.h"

/* Global Macro Definition */
#define MEMPOOLCFGVAR(mempool_id) OS_LINK_ENTRY_NAME(os_mempool, mempool_id)
#define MEMPOOLOBJVAR(mempool_id) OS_LINK_ENTRY_NAME(os_mempool_obj, mempool_id)

#define GET_APP_CFG_BY_MEMPOOL_ID(mempool_id) os_app_cfg_ref_table[os_mempool_cfg_ref_table[mempool_id]->owner_app_id]
#define GET_MEMPOOL_ADDR(id) (os_mempool_cfg_ref_table[id]->obj_desc)

#define DeclareMemoryPool(section, mempool_id)                                                                      \
	OS_LINK_ENTRY_DECLARE(section, os_mempool_obj, os_mempool_inst_t, mempool_id);                              \
	OS_LINK_ENTRY_DECLARE(.rodata, os_mempool, os_mempool_cfg_t, mempool_id)

/* Global Variable Declaration */
#define OS_START_SEC_CONST
#include "os_memmap.h"
extern CONSTP2CONST(os_mempool_cfg_t, AUTOMATIC, OS_CONST) os_mempool_cfg_ref_table[];
extern CONST(OsObjIndexType, OS_CONST) os_mempool_cfg_ref_table_size;
#define OS_STOP_SEC_CONST
#include "os_memmap.h"

/* Global Function Declaration */
#define OS_START_SEC_CODE
#include "os_memmap.h"

/*!  \brief         Initialize all memory pools
 *  \details        Initialize the memory pool instances based on configuration table
 *
 *  \param[in]      os_mempool_cfg_table  Configuration table for memory pools
 *  \param[in]      size                  Number of memory pool configurations
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \context        KERNEL
 *
 *  \reentrant      FALSE
 *
 *  \synchronous    TRUE
 */
FUNC(void, OS_CODE) os_mempool_init(const os_mempool_cfg_t *const os_mempool_cfg_table[], OsObjIndexType size);

/*!  \brief         Allocate a fixed-size block from the memory pool
 *  \details        Returns a pointer to the allocated block or NULL if no free blocks
 *
 *  \param[in]      mempool_id   Memory pool ID
 *  \param[out]     None
 *
 *  \return         void*        Pointer to the allocated memory block
 *
 *  \context        TASK|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(void *, OS_CODE) os_mempool_alloc(MemoryPoolIdType mempool_id);

/*!  \brief         Release a previously allocated block back to the memory pool
 *  \details        Returns the block pointed to by ptr to the free list
 *
 *  \param[in]      mempool_id   Memory pool ID
 *  \param[in]      ptr          Pointer to the block to be freed
 *  \param[out]     None
 *
 *  \return         Os_StatusType  Status of the operation
 *
 *  \context        TASK|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(Os_StatusType, OS_CODE) os_mempool_free(MemoryPoolIdType mempool_id, void *ptr);

/*!  \brief         Get the current number of free blocks in the memory pool
 *  \details        Returns the number of blocks currently available for allocation
 *
 *  \param[in]      mempool_id   Memory pool ID
 *  \param[out]     count        Pointer to store the number of free blocks
 *
 *  \return         Os_StatusType  Status of the operation
 *
 *  \context        TASK|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(Os_StatusType, OS_CODE) os_mempool_get_free_block_count(MemoryPoolIdType mempool_id, uint32 *count);

/*!  \brief         Get the total number of blocks in the memory pool
 *  \details        Returns the total number of blocks in the memory pool
 *
 *  \param[in]      mempool_id   Memory pool ID
 *  \param[out]     count        Pointer to store the total number of blocks
 *
 *  \return         Os_StatusType  Status of the operation
 *
 *  \context        TASK|ISR2|KERNEL
 *
 *  \reentrant      TRUE
 *
 *  \synchronous    TRUE
 */
FUNC(Os_StatusType, OS_CODE) os_mempool_get_total_block_count(MemoryPoolIdType mempool_id, uint32 *count);

#define OS_STOP_SEC_CODE
#include "os_memmap.h"

#ifdef __cplusplus
}
#endif

#endif /* OS_MEMPOOL_H */
