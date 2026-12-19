/*
 * Copyright 2020, Data61, CSIRO (ABN 41 687 119 230)
 * Copyright 2015, 2016 Hesham Almatary <heshamelmatary@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#pragma once

#include <config.h>
#include <assert.h>
#include <stdint.h>
#include <mode/types.h>

typedef unsigned long word_t;
typedef signed long sword_t;
/* for printf() formatting */
#define _seL4_word_fmt  l

typedef word_t vptr_t;
typedef word_t paddr_t;
typedef word_t pptr_t;
typedef word_t cptr_t;
typedef word_t dev_id_t;
typedef word_t cpu_id_t;
typedef word_t node_id_t;
typedef word_t dom_t;

typedef uint64_t timestamp_t;

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
/* A hardware VMID: the tag in hgatp under which a hart caches the
 * translations of one VSpace. VMID 0 is never given to a VSpace. The kernel
 * uses VMIDs of at most vmidBits bits, and fewer where the hart has fewer
 * (riscvKSMaxVMID). */
typedef uint8_t hw_vmid_t;

enum vmidConstants {
    vmidReserved = 0,
    vmidMin = 1,
    vmidBits = 8
};
#endif

#define wordBits BIT(wordRadix)

typedef struct kernel_frame {
    paddr_t paddr;
    pptr_t pptr;
} kernel_frame_t;
