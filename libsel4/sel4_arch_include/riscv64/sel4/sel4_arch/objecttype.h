/*
 * Copyright 2020, Data61, CSIRO (ABN 41 687 119 230)
 * Copyright 2015, 2016 Hesham Almatary <heshamelmatary@gmail.com>
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <sel4/config.h>

typedef enum _mode_object {
    seL4_RISCV_Giga_Page = seL4_NonArchObjectTypeCount,
#if CONFIG_PT_LEVELS > 3
    seL4_RISCV_Tera_Page,
#endif
#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
    /* A G-stage (Sv39x4) root: seL4_VSpaceBits, aligned to its size. A mode
     * object type as AArch64's seL4_ARM_VSpaceObject; only with the
     * hypervisor extension, so that the numbering without it is unchanged. */
    seL4_RISCV_VSpaceObject,
#endif
    seL4_ModeObjectTypeCount
} seL4_ModeObjectType;

#if CONFIG_PT_LEVELS <= 3
#define seL4_RISCV_Tera_Page 0xffffffff
#endif
