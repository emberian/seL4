/*
 * Copyright 2026, ember arlynx
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

/*
 * The machine interface of the RISC-V hypervisor extension (H, v1.0): every
 * CSR access and privileged instruction that the kernel executes only with
 * CONFIG_RISCV_HYPERVISOR_SUPPORT is defined here and nowhere else. Kernel
 * code reaches the hardware through these functions only.
 *
 * Included from arch/machine.h; not to be included directly.
 */

#pragma once

#include <config.h>

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT

#ifdef ENABLE_SMP_SUPPORT
/* Remote G-stage fences (SBI RFENCE remote_hfence_gvma) and per-hart vCPU
 * state are not implemented. */
#error "RISC-V hypervisor support is uniprocessor only"
#endif

/* CSR numbers */
#define CSR_HSTATUS     0x600
#define CSR_HEDELEG     0x602
#define CSR_HIDELEG     0x603
#define CSR_HIE         0x604
#define CSR_HTIMEDELTA  0x605
#define CSR_HCOUNTEREN  0x606
#define CSR_HENVCFG     0x60A
#define CSR_HTVAL       0x643
#define CSR_HVIP        0x645
#define CSR_HTINST      0x64A
#define CSR_HGATP       0x680
#define CSR_SCOUNTEREN  0x106
#define CSR_SENVCFG     0x10A
#define CSR_VSSTATUS    0x200
#define CSR_VSIE        0x204
#define CSR_VSTVEC      0x205
#define CSR_VSSCRATCH   0x240
#define CSR_VSEPC       0x241
#define CSR_VSCAUSE     0x242
#define CSR_VSTVAL      0x243
#define CSR_VSTIMECMP   0x24D
#define CSR_VSATP       0x280

/* hstatus. SPV: the virtualisation mode an SRET returns to (set for every
 * user thread, clear for the idle thread). VTW: a guest's WFI raises a
 * virtual-instruction exception (to its VMM) rather than stalling the hart.
 * VTSR and VTVM stay clear: SRET, SFENCE.VMA and satp are the guest's own.
 * HU stays clear: no thread uses hypervisor instructions from U-mode.
 * VSXL: VS-mode is 64-bit. */
#define HSTATUS_SPV         BIT(7)
#define HSTATUS_VTW         BIT(21)
#define HSTATUS_VSXL_SHIFT  32
#define HSTATUS_VSXL_64     2ul
#define HSTATUS_BOOT        (HSTATUS_VTW | (HSTATUS_VSXL_64 << HSTATUS_VSXL_SHIFT))

/* henvcfg. STCE (Sstc): a guest's stimecmp is vstimecmp, read and written
 * without a trap, and VSTIP follows it; the kernel requires Sstc.
 * CBZE, CBCFE: cbo.zero, cbo.clean and cbo.flush execute in the guest.
 * CBIE = 01: cbo.inval executes as a flush, never as an invalidate, so a
 * guest cannot discard dirty lines and read what memory held before (the
 * kernel clears memory through the cache on retype).
 * PBMTE, ADUE, FIOM stay clear: a guest cannot give its VS-stage mappings
 * attributes other than the G-stage's (non-cacheable aliases would read
 * memory around the cache, as above), and its VS-stage A/D bits are
 * updated by its own software (Svade). Fields of extensions the hart does
 * not implement are read-only zero. */
#define HENVCFG_CBIE_FLUSH  (1ul << 4)
#define HENVCFG_CBCFE       BIT(6)
#define HENVCFG_CBZE        BIT(7)
#define HENVCFG_STCE        BIT(63)
#define HENVCFG_BOOT        (HENVCFG_STCE | HENVCFG_CBZE | HENVCFG_CBCFE | HENVCFG_CBIE_FLUSH)

/* The VS-level interrupts: bits of hie, hip, hvip and hideleg. In the
 * guest's own view (vsie, vsip) each is one bit lower (SSIE/STIE/SEIE). */
#define HIP_VSSIP   BIT(2)
#define HIP_VSTIP   BIT(6)
#define HIP_VSEIP   BIT(10)
#define HIP_VS_MASK (HIP_VSSIP | HIP_VSTIP | HIP_VSEIP)

/* hedeleg while a vCPU is loaded: the synchronous exceptions a guest takes
 * itself, as a hart without a hypervisor would deliver them to its
 * supervisor: misaligned fetch, fetch/load/store access faults, illegal
 * instruction, breakpoint, misaligned load/store, ecall from VU-mode and the
 * VS-stage page faults. Everything else (VS-mode ecall, guest-page faults,
 * virtual instruction) comes to the kernel and from it to the VMM. While a
 * thread without a vCPU runs, hedeleg and hideleg are zero. */
#define HEDELEG_VCPU    (BIT(0) | BIT(1) | BIT(2) | BIT(3) | BIT(4) | BIT(5) | \
                         BIT(6) | BIT(7) | BIT(8) | BIT(12) | BIT(13) | BIT(15))
/* hideleg while a vCPU is loaded: the VS-level interrupts. */
#define HIDELEG_VCPU    HIP_VS_MASK

/* hcounteren: cycle, time and instret readable with V=1 (in VU-mode also
 * gated by scounteren, the guest's or, for a thread without a vCPU, the
 * value the kernel found at boot); no hpmcounter. */
#define HCOUNTEREN_BOOT (BIT(0) | BIT(1) | BIT(2))

static inline word_t read_hstatus(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_HSTATUS) : "=r"(r));
    return r;
}

static inline void write_hstatus(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HSTATUS)", %0" :: "r"(v));
}

static inline void hstatus_set(word_t bits)
{
    asm volatile("csrs "STRINGIFY(CSR_HSTATUS)", %0" :: "r"(bits));
}

static inline void hstatus_clear(word_t bits)
{
    asm volatile("csrc "STRINGIFY(CSR_HSTATUS)", %0" :: "r"(bits));
}

static inline void write_hedeleg(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HEDELEG)", %0" :: "r"(v));
}

static inline void write_hideleg(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HIDELEG)", %0" :: "r"(v));
}

static inline void write_hie(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HIE)", %0" :: "r"(v));
}

static inline word_t read_henvcfg(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_HENVCFG) : "=r"(r));
    return r;
}

static inline void write_henvcfg(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HENVCFG)", %0" :: "r"(v));
}

static inline word_t read_htimedelta(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_HTIMEDELTA) : "=r"(r));
    return r;
}

static inline void write_htimedelta(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HTIMEDELTA)", %0" :: "r"(v));
}

static inline word_t read_vstimecmp(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSTIMECMP) : "=r"(r));
    return r;
}

static inline void write_vstimecmp(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSTIMECMP)", %0" :: "r"(v));
}

static inline void write_hcounteren(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HCOUNTEREN)", %0" :: "r"(v));
}

static inline word_t read_htval(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_HTVAL) : "=r"(r));
    return r;
}

static inline word_t read_hvip(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_HVIP) : "=r"(r));
    return r;
}

static inline void write_hvip(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HVIP)", %0" :: "r"(v));
}

static inline word_t read_htinst(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_HTINST) : "=r"(r));
    return r;
}

static inline word_t read_hgatp(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_HGATP) : "=r"(r));
    return r;
}

static inline void write_hgatp(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_HGATP)", %0" :: "r"(v));
}

static inline word_t read_vsstatus(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSSTATUS) : "=r"(r));
    return r;
}

static inline void write_vsstatus(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSSTATUS)", %0" :: "r"(v));
}

static inline word_t read_vsie(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSIE) : "=r"(r));
    return r;
}

static inline void write_vsie(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSIE)", %0" :: "r"(v));
}

static inline word_t read_vstvec(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSTVEC) : "=r"(r));
    return r;
}

static inline void write_vstvec(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSTVEC)", %0" :: "r"(v));
}

static inline word_t read_vsscratch(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSSCRATCH) : "=r"(r));
    return r;
}

static inline void write_vsscratch(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSSCRATCH)", %0" :: "r"(v));
}

static inline word_t read_vsepc(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSEPC) : "=r"(r));
    return r;
}

static inline void write_vsepc(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSEPC)", %0" :: "r"(v));
}

static inline word_t read_vscause(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSCAUSE) : "=r"(r));
    return r;
}

static inline void write_vscause(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSCAUSE)", %0" :: "r"(v));
}

static inline word_t read_vstval(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSTVAL) : "=r"(r));
    return r;
}

static inline void write_vstval(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSTVAL)", %0" :: "r"(v));
}

static inline word_t read_vsatp(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_VSATP) : "=r"(r));
    return r;
}

static inline void write_vsatp(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_VSATP)", %0" :: "r"(v));
}

/* scounteren and senvcfg have no VS-level copy: with V=1 the guest's
 * accesses reach these registers, so they are per-vCPU state. */
static inline word_t read_scounteren(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_SCOUNTEREN) : "=r"(r));
    return r;
}

static inline void write_scounteren(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_SCOUNTEREN)", %0" :: "r"(v));
}

static inline word_t read_senvcfg(void)
{
    word_t r;
    asm volatile("csrr %0, "STRINGIFY(CSR_SENVCFG) : "=r"(r));
    return r;
}

static inline void write_senvcfg(word_t v)
{
    asm volatile("csrw "STRINGIFY(CSR_SENVCFG)", %0" :: "r"(v));
}

/* Invalidate all G-stage (and combined VS+G) translations of every VMID.
 * HFENCE.GVMA orders this hart's earlier stores before its later implicit
 * G-stage reads. */
static inline void hfence_gvma_all(void)
{
    asm volatile("hfence.gvma x0, x0" ::: "memory");
}

/* Invalidate all VS-stage translations cached for the VMID in hgatp, which
 * HFENCE.GVMA need not reach when the hart caches them apart from the
 * G-stage. */
static inline void hfence_vvma_all(void)
{
    asm volatile("hfence.vvma x0, x0" ::: "memory");
}

/* Invalidate the G-stage translations cached under one VMID. */
static inline void hfence_gvma_vmid(word_t vmid)
{
    asm volatile("hfence.gvma x0, %0" :: "r"(vmid) : "memory");
}

/* Order and invalidate translations of user mappings after a change to a
 * thread's VSpace, which with the hypervisor extension is a G-stage table:
 * under every VMID, as the kernel without the extension invalidates under
 * every ASID at the same places. A guest's VS-stage translations do not
 * depend on the G-stage tables and stay. Unlike AArch64, which invalidates
 * the one VMID and address changed: this keeps the places and the extent of
 * upstream RISC-V's SFENCE.VMA, at the cost of other VSpaces' entries. */
static inline void userVSpaceFence(void)
{
    hfence_gvma_all();
}

#endif /* CONFIG_RISCV_HYPERVISOR_SUPPORT */
