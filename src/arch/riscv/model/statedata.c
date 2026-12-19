/*
 * Copyright 2020, DornerWorks
 * Copyright 2020, Data61, CSIRO (ABN 41 687 119 230)
 * Copyright 2015, 2016 Hesham Almatary <heshamelmatary@gmail.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include <util.h>
#include <api/types.h>
#include <arch/types.h>
#include <arch/model/statedata.h>
#include <arch/object/structures.h>
#include <linker.h>
#include <plat/machine/hardware.h>

/* The top level asid mapping table */
asid_pool_t *riscvKSASIDTable[nASIDPools];

/* Kernel Page Tables */
pte_t kernel_root_pageTable[BIT(PT_INDEX_BITS)] ALIGN_BSS(BIT(seL4_PageTableBits));

#if __riscv_xlen != 32
pte_t kernel_image_level1_pt[BIT(PT_INDEX_BITS)] ALIGN_BSS(BIT(seL4_PageTableBits));
pte_t kernel_image_level1_dev_pt[BIT(PT_INDEX_BITS)] ALIGN_BSS(BIT(seL4_PageTableBits));
#elif defined(CONFIG_KERNEL_LOG_BUFFER)
pte_t kernel_image_level1_log_buffer_pt[BIT(PT_INDEX_BITS)] ALIGN_BSS(BIT(seL4_PageTableBits));
#endif

SMP_STATE_DEFINE(core_map_t, coreMap);
#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
/* An Sv39x4 root with no valid entry, under the reserved VMID: hgatp for a
 * thread without a VSpace and for the idle thread (AArch64's
 * armKSGlobalUserVSpace) */
pte_t riscvKSGlobalUserVSpace[BIT(seL4_VSpaceIndexBits)] ALIGN_BSS(BIT(seL4_VSpaceBits));
/* scounteren and senvcfg as the kernel found them at boot: what a thread
 * without a vCPU runs with, as it would without the hypervisor extension */
word_t riscvKSNativeSCounterEn;
word_t riscvKSNativeSEnvCfg;
UP_STATE_DEFINE(vcpu_t, *riscvHSCurVCPU);
UP_STATE_DEFINE(bool_t, riscvHSVCPUActive);
UP_STATE_DEFINE(vcpu_t, *riscvHSVSStageVCPU);
UP_STATE_DEFINE(hw_vmid_t, riscvHSVSStageVMID);

/* The hardware VMID to ASID mapping table: the VSpace that holds each VMID,
 * or asidInvalid for a VMID that is free. */
asid_t riscvKSVMIDTable[BIT(vmidBits)];
hw_vmid_t riscvKSNextVMID = vmidMin;
/* The largest VMID in use: what the hart's hgatp.VMID holds, found at boot,
 * and at most what the table does. */
hw_vmid_t riscvKSMaxVMID;
#endif
