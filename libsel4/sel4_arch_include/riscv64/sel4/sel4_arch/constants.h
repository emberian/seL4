/*
 * Copyright 2020, Data61, CSIRO (ABN 41 687 119 230)
 * Copyright 2015, 2016 Hesham Almatary <heshamelmatary@gmail.com>
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#include <sel4/config.h>
#include <sel4/macros.h>

#define seL4_WordBits           64
/* log 2 bits in a word */
#define seL4_WordSizeBits       3

#define seL4_SlotBits           5
#ifdef CONFIG_KERNEL_MCS
#define seL4_NotificationBits   6
#define seL4_ReplyBits          5
#else
#define seL4_NotificationBits   5
#endif
#define seL4_EndpointBits       4
#define seL4_IPCBufferSizeBits  10
#ifdef CONFIG_HAVE_FPU
#define seL4_TCBBits            11
#else
#define seL4_TCBBits            10
#endif

/* Sv39/Sv48 pages/ptes sizes */
#define seL4_PageTableEntryBits 3
#define seL4_PageTableIndexBits 9

#define seL4_PageBits          12
#define seL4_LargePageBits     21
#define seL4_HugePageBits      30
#define seL4_TeraPageBits      39
#define seL4_PageTableBits     12

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
/* A VSpace is a G-stage table. Its root (Sv39x4) is 16 KiB: two more bits of
 * index than a page table, for 41 bits of guest-physical address. */
#define seL4_S2RootPageTableBits    14
#define seL4_VSpaceBits        seL4_S2RootPageTableBits
#define seL4_VSpaceEntryBits   3
#define seL4_VSpaceIndexBits   11
#else
#define seL4_VSpaceBits        seL4_PageTableBits
#endif

#define seL4_NumASIDPoolsBits   7
#define seL4_ASIDPoolIndexBits  9
#define seL4_ASIDPoolBits       12

/* Untyped size limits */
#define seL4_MinUntypedBits     4
#define seL4_MaxUntypedBits     38

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
/* VCPU-related definitions */
#define seL4_VCPUBits               10
#endif

#ifndef __ASSEMBLER__

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
SEL4_SIZE_SANITY(seL4_VSpaceEntryBits, seL4_VSpaceIndexBits, seL4_VSpaceBits);
#endif

typedef enum {
    seL4_VMFault_IP,
    seL4_VMFault_Addr,
    seL4_VMFault_PrefetchFault,
    seL4_VMFault_FSR,
#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
    /* the faulting instruction (htinst) of a guest page fault; appended so
     * that the other fields keep their positions without H. Unlike AArch64,
     * whose FSR carries the syndrome of the access: scause holds only the
     * cause, and the transformed instruction is a register of its own. */
    seL4_VMFault_Instruction,
#endif
    seL4_VMFault_Length,
} seL4_VMFault_Msg;

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
typedef enum {
    seL4_VCPUFault_Cause,
    seL4_VCPUFault_Data,
    seL4_VCPUFault_Length,
} seL4_VCPUFault_Msg;
#endif

typedef enum {
    seL4_UnknownSyscall_FaultIP,
    seL4_UnknownSyscall_SP,
    seL4_UnknownSyscall_RA,
    seL4_UnknownSyscall_A0,
    seL4_UnknownSyscall_A1,
    seL4_UnknownSyscall_A2,
    seL4_UnknownSyscall_A3,
    seL4_UnknownSyscall_A4,
    seL4_UnknownSyscall_A5,
    seL4_UnknownSyscall_A6,
    seL4_UnknownSyscall_Syscall,
    seL4_UnknownSyscall_Length,
} seL4_UnknownSyscall_Msg;

typedef enum {
    seL4_UserException_FaultIP,
    seL4_UserException_SP,
    seL4_UserException_Number,
    seL4_UserException_Code,
    seL4_UserException_Length,
} seL4_UserException_Msg;

#ifdef CONFIG_KERNEL_MCS
typedef enum {
    seL4_TimeoutReply_FaultIP,
    seL4_TimeoutReply_LR,
    seL4_TimeoutReply_SP,
    seL4_TimeoutReply_GP,
    seL4_TimeoutReply_s0,
    seL4_TimeoutReply_s1,
    seL4_TimeoutReply_s2,
    seL4_TimeoutReply_s3,
    seL4_TimeoutReply_s4,
    seL4_TimeoutReply_s5,
    seL4_TimeoutReply_s6,
    seL4_TimeoutReply_s7,
    seL4_TimeoutReply_s8,
    seL4_TimeoutReply_s9,
    seL4_TimeoutReply_s10,
    seL4_TimeoutReply_s11,
#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
    seL4_TimeoutReply_SSTATUS,  /* where seL4_UserContext has it */
#endif
    seL4_TimeoutReply_a0,
    seL4_TimeoutReply_a1,
    seL4_TimeoutReply_a2,
    seL4_TimeoutReply_a3,
    seL4_TimeoutReply_a4,
    seL4_TimeoutReply_a5,
    seL4_TimeoutReply_a6,
    seL4_TimeoutReply_a7,
    seL4_TimeoutReply_t0,
    seL4_TimeoutReply_t1,
    seL4_TimeoutReply_t2,
    seL4_TimeoutReply_t3,
    seL4_TimeoutReply_t4,
    seL4_TimeoutReply_t5,
    seL4_TimeoutReply_t6,
    seL4_TimeoutReply_TP,
    seL4_TimeoutReply_Length,
} seL4_TimeoutReply_Msg;

typedef enum {
    seL4_Timeout_Data,
    seL4_Timeout_Consumed,
    seL4_Timeout_Length,
} seL4_Timeout_Msg;
#endif

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT

/* A guest hart's supervisor state, as the guest sees it. The guest's
 * integer registers, pc and privilege (VS or VU: seL4_UserContext's sstatus)
 * are those of the thread the vCPU is bound to. */
typedef enum {
    seL4_VCPUReg_SSTATUS = 0,   /* vsstatus */
    seL4_VCPUReg_SIE,           /* vsie: SSIE, STIE, SEIE (bits 1, 5, 9) */
    seL4_VCPUReg_STVEC,         /* vstvec */
    seL4_VCPUReg_SSCRATCH,      /* vsscratch */
    seL4_VCPUReg_SEPC,          /* vsepc */
    seL4_VCPUReg_SCAUSE,        /* vscause */
    seL4_VCPUReg_STVAL,         /* vstval */
    seL4_VCPUReg_SIP,           /* interrupts the VMM makes pending (hvip):
                                 * SSIP, STIP, SEIP (bits 1, 5, 9) */
    seL4_VCPUReg_SATP,          /* vsatp */
    seL4_VCPUReg_SCOUNTEREN,    /* the guest's scounteren */
    seL4_VCPUReg_SENVCFG,       /* the guest's senvcfg */
    seL4_VCPUReg_TIMECMP,       /* vstimecmp (Sstc): the guest's STIP is
                                 * time + TIMEDELTA >= TIMECMP, or SIP.STIP */
    seL4_VCPUReg_TIMEDELTA,     /* htimedelta: the guest's time is the
                                 * hart's plus this */
    seL4_VCPUReg_Num,
} seL4_VCPUReg;

#endif /* end of CONFIG_RISCV_HYPERVISOR_SUPPORT */

#endif /* __ASSEMBLER__ */

/* (Deprecated) First address in the virtual address space that is not accessible to user level */
#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT
/* A thread's addresses are guest-physical (Sv39x4: 41 bits), less the last
 * page as without the hypervisor extension */
#define seL4_UserTop 0x000001fffffff000
#else
#define seL4_UserTop 0x0000003ffffff000
#endif

/* Last address in the virtual address space that is accessible to user level */
#define seL4_UserVSpaceTop (seL4_UserTop - 1)

#ifdef CONFIG_ENABLE_BENCHMARKS
/* size of kernel log buffer in bytes */
#define seL4_LogBufferSize (LIBSEL4_BIT(seL4_LargePageBits))
#endif /* CONFIG_ENABLE_BENCHMARKS */
