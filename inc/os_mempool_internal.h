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

#ifndef OS_MEMPOOL_INTERNAL_H
#define OS_MEMPOOL_INTERNAL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Including File */
#include <nuttx/config.h>
#include <stdlib.h>
#include <string.h>
#include "Os_Types.h"
#include "os_mempool_types.h"

/* Global Macro Definition */
#define OS_MEMPOOL_ALIGNMENT sizeof(void *)
#define OS_MEMPOOL_ALIGN_UP(size) (((size) + (OS_MEMPOOL_ALIGNMENT - 1U)) & ~(OS_MEMPOOL_ALIGNMENT - 1U))

/* Global Type & Structure Definition */

/*! Memory pool free block node */
typedef struct os_mempool_free_node_s {
	struct os_mempool_free_node_s *next;
} os_mempool_free_node_t;

/*! Memory pool instance structure */
struct os_mempool_inst_s {
	uint8 *pool_base;                   /* Base address of the memory pool */
	os_mempool_free_node_t *free_list;  /* Free block list head */
	uint32 block_size;                   /* Size of each block (aligned) */
	uint32 block_count;                  /* Total number of blocks */
	uint32 free_count;                   /* Number of free blocks */
	uint32 max_free_count;               /* Maximum number of free blocks (for status query) */
	boolean is_initialized;              /* Initialization flag */
};

/*! Memory pool configuration structure */
struct os_mempool_cfg_s {
	os_mempool_inst_t *obj_desc;         /* Instance descriptor */
	MemoryPoolIdType mempool_id;         /* Memory pool ID */
	const char *mempool_name;            /* Memory pool name */
	uint32 block_size;                   /* Size of each block in bytes */
	uint32 block_count;                  /* Number of blocks in the pool */
	uint8 *pool_area;                    /* Pointer to the memory area */
#if defined(CONFIG_RT_FRAMEWORK_MULTIAPP) && (CONFIG_RT_FRAMEWORK_MULTIAPP == 1)
	ApplicationIDType owner_app_id;      /* Owner application ID */
	uint32 access_app_mask;              /* Access application mask */
#endif
};

#ifdef __cplusplus
}
#endif

#endif /* OS_MEMPOOL_INTERNAL_H */
