#include <config.h>

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT

/*
 * Copyright 2025, UNSW
 * Copyright 2026, ember arlynx
 *
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include <arch/object/vcpu.h>
#include <api/syscall.h>

/* The vCPU state machine follows the AArch64 hypervisor configuration's
 * (src/arch/arm/object/vcpu.c): riscvHSCurVCPU is the vCPU whose state the
 * hardware holds or last held, riscvHSVCPUActive whether it is loaded.
 *
 * Invariant: when no vCPU is active, the VS-level CSRs, hedeleg, hideleg,
 * hie and hvip hold the native state of vcpu_native(), which is what a
 * thread without a vCPU runs with. A vCPU is loaded only from the native
 * state, so a register write the hardware ignores (a WARL field) leaves
 * the native value, never another guest's.
 */

static word_t vcpu_hw_read_reg(word_t reg_index)
{
    switch (reg_index) {
    case seL4_VCPUReg_SSTATUS:
        return read_vsstatus();
    case seL4_VCPUReg_SIE:
        return read_vsie();
    case seL4_VCPUReg_STVEC:
        return read_vstvec();
    case seL4_VCPUReg_SSCRATCH:
        return read_vsscratch();
    case seL4_VCPUReg_SEPC:
        return read_vsepc();
    case seL4_VCPUReg_SCAUSE:
        return read_vscause();
    case seL4_VCPUReg_STVAL:
        return read_vstval();
    case seL4_VCPUReg_SIP:
        /* the interrupts the VMM has made pending, in the guest's bit
         * positions; a guest clearing its SSIP clears hvip.VSSIP */
        return (read_hvip() & HIP_VS_MASK) >> 1;
    case seL4_VCPUReg_SATP:
        return read_vsatp();
    case seL4_VCPUReg_SCOUNTEREN:
        return read_scounteren();
    case seL4_VCPUReg_SENVCFG:
        return read_senvcfg();
    case seL4_VCPUReg_TIMECMP:
        return read_vstimecmp();
    case seL4_VCPUReg_TIMEDELTA:
        return read_htimedelta();
    default:
        fail("RISCV/HYP: register without a hardware copy");
    }
}

static void vcpu_hw_write_reg(word_t reg_index, word_t reg)
{
    switch (reg_index) {
    case seL4_VCPUReg_SSTATUS:
        write_vsstatus(reg);
        break;
    case seL4_VCPUReg_SIE:
        write_vsie(reg);
        break;
    case seL4_VCPUReg_STVEC:
        write_vstvec(reg);
        break;
    case seL4_VCPUReg_SSCRATCH:
        write_vsscratch(reg);
        break;
    case seL4_VCPUReg_SEPC:
        write_vsepc(reg);
        break;
    case seL4_VCPUReg_SCAUSE:
        write_vscause(reg);
        break;
    case seL4_VCPUReg_STVAL:
        write_vstval(reg);
        break;
    case seL4_VCPUReg_SIP:
        write_hvip((reg << 1) & HIP_VS_MASK);
        break;
    case seL4_VCPUReg_SATP:
        write_vsatp(reg);
        break;
    case seL4_VCPUReg_SCOUNTEREN:
        write_scounteren(reg);
        break;
    case seL4_VCPUReg_SENVCFG:
        write_senvcfg(reg);
        break;
    case seL4_VCPUReg_TIMECMP:
        write_vstimecmp(reg);
        break;
    case seL4_VCPUReg_TIMEDELTA:
        write_htimedelta(reg);
        break;
    default:
        fail("RISCV/HYP: register without a hardware copy");
    }
}

static inline void vcpu_save_reg_range(vcpu_t *vcpu, word_t start, word_t end)
{
    for (word_t i = start; i <= end; i++) {
        vcpu->regs[i] = vcpu_hw_read_reg(i);
    }
}

static inline void vcpu_restore_reg_range(vcpu_t *vcpu, word_t start, word_t end)
{
    for (word_t i = start; i <= end; i++) {
        vcpu_hw_write_reg(i, vcpu->regs[i]);
    }
}

/* The VS-level state a thread without a vCPU runs with.
 *
 * Unlike AArch64, where a disabled vCPU's registers may stay in the hardware
 * (EL1 state does not act on EL0 under HCR.TGE) and vcpu_save saves them only
 * when another vCPU needs the hardware, a vCPU here is saved in full and
 * replaced by this state whenever it stops being active: a thread without a
 * vCPU runs with V=1, so vsatp, vsstatus.FS, hedeleg, hideleg, hvip and
 * vstimecmp all act on it. */
static void vcpu_native(void)
{
    write_hedeleg(0);
    write_hideleg(0);
    write_hie(0);
    write_hvip(0);

#ifdef CONFIG_HAVE_FPU
    /* With V=1 both vsstatus.FS and sstatus.FS gate the FPU; a thread
     * without a vCPU is gated by its own sstatus.FS alone. */
    write_vsstatus(SSTATUS_FS_INITIAL);
#else
    write_vsstatus(0);
#endif
    write_vstvec(0);
    write_vsscratch(0);
    write_vsepc(0);
    write_vscause(0);
    write_vstval(0);
    /* Bare: no VS-stage, so a native thread's addresses are guest-physical */
    write_vsatp(0);
    write_scounteren(riscvKSNativeSCounterEn);
    write_senvcfg(riscvKSNativeSEnvCfg);
    /* no guest timer: hip.VSTIP stays clear */
    write_vstimecmp(~(word_t)0);
    write_htimedelta(0);
}

static void vcpu_enable(vcpu_t *vcpu)
{
    write_hedeleg(HEDELEG_VCPU);
    /* before vsie and hvip: vsie holds only the interrupts hideleg delegates */
    write_hideleg(HIDELEG_VCPU);
    vcpu_restore_reg_range(vcpu, seL4_VCPUReg_SSTATUS, seL4_VCPUReg_TIMEDELTA);
}

static void vcpu_disable(vcpu_t *vcpu)
{
    if (vcpu != NULL) {
        vcpu_save_reg_range(vcpu, seL4_VCPUReg_SSTATUS, seL4_VCPUReg_TIMEDELTA);
    }
    vcpu_native();
}

BOOT_CODE void vcpu_boot_init(void)
{
    write_hstatus(HSTATUS_BOOT);
    write_hcounteren(HCOUNTEREN_BOOT);
    write_henvcfg(HENVCFG_BOOT);
    riscvKSNativeSCounterEn = read_scounteren();
    riscvKSNativeSEnvCfg = read_senvcfg();
    vcpu_native();
    ARCH_NODE_STATE(riscvHSCurVCPU) = NULL;
    ARCH_NODE_STATE(riscvHSVCPUActive) = false;
    init_vmids();
    ARCH_NODE_STATE(riscvHSVSStageVCPU) = NULL;
    ARCH_NODE_STATE(riscvHSVSStageVMID) = vmidReserved;
}

void vcpu_init(vcpu_t *vcpu)
{
    vcpu->vcpuTCB = NULL;
    for (word_t i = 0; i < seL4_VCPUReg_Num; i++) {
        vcpu->regs[i] = 0;
    }
    vcpu->regs[seL4_VCPUReg_TIMECMP] = ~(word_t)0;
}

void vcpu_switch(vcpu_t *new)
{
    if (likely(ARCH_NODE_STATE(riscvHSCurVCPU) != new)) {
        if (unlikely(new != NULL)) {
            if (unlikely(ARCH_NODE_STATE(riscvHSVCPUActive))) {
                vcpu_disable(ARCH_NODE_STATE(riscvHSCurVCPU));
            }
            vcpu_enable(new);
            ARCH_NODE_STATE(riscvHSCurVCPU) = new;
            ARCH_NODE_STATE(riscvHSVCPUActive) = true;
        } else if (unlikely(ARCH_NODE_STATE(riscvHSVCPUActive))) {
            /* keep riscvHSCurVCPU, its state saved, the hardware native */
            vcpu_disable(ARCH_NODE_STATE(riscvHSCurVCPU));
            ARCH_NODE_STATE(riscvHSVCPUActive) = false;
        }
    } else if (likely(!ARCH_NODE_STATE(riscvHSVCPUActive) && new != NULL)) {
        vcpu_enable(new);
        ARCH_NODE_STATE(riscvHSVCPUActive) = true;
    }
}

static void vcpu_invalidate_active(void)
{
    if (ARCH_NODE_STATE(riscvHSVCPUActive)) {
        vcpu_disable(NULL);
        ARCH_NODE_STATE(riscvHSVCPUActive) = false;
    }
    ARCH_NODE_STATE(riscvHSCurVCPU) = NULL;
}

/* A guest's VS-stage translations are its own (from its page tables, by its
 * vsatp), and the hart caches them tagged with the guest's ASID and the VMID
 * in hgatp. Two vCPUs under one VMID, the harts of one guest for instance,
 * would use each other's: two harts each have their own cache, and a guest
 * counts on that.
 *
 * So the VS-stage translations cached under a VMID are those of the vCPU
 * that last ran under it. The kernel remembers that for the last vCPU to
 * run only (riscvHSVSStageVCPU, under riscvHSVSStageVMID): any other vCPU,
 * and that one under any other VMID, starts with the VS-stage translations of
 * its VMID invalidated. Called with hw_vmid in hgatp, before vcpu runs.
 * AArch64's hypervisor support has no counterpart. */
void vcpu_own_vs_stage(vcpu_t *vcpu, hw_vmid_t hw_vmid)
{
    if (unlikely(ARCH_NODE_STATE(riscvHSVSStageVCPU) != vcpu ||
                 ARCH_NODE_STATE(riscvHSVSStageVMID) != hw_vmid)) {
        hfence_vvma_all();
        ARCH_NODE_STATE(riscvHSVSStageVCPU) = vcpu;
        ARCH_NODE_STATE(riscvHSVSStageVMID) = hw_vmid;
    }
}

void vcpu_finalise(vcpu_t *vcpu)
{
    if (vcpu->vcpuTCB) {
        dissociateVCPUTCB(vcpu, vcpu->vcpuTCB);
    }
    /* another vCPU may be made where this one was */
    if (ARCH_NODE_STATE(riscvHSVSStageVCPU) == vcpu) {
        ARCH_NODE_STATE(riscvHSVSStageVCPU) = NULL;
    }
}

void associateVCPUTCB(vcpu_t *vcpu, tcb_t *tcb)
{
    if (tcb->tcbArch.tcbVCPU) {
        dissociateVCPUTCB(tcb->tcbArch.tcbVCPU, tcb);
    }
    if (vcpu->vcpuTCB) {
        dissociateVCPUTCB(vcpu, vcpu->vcpuTCB);
    }
    tcb->tcbArch.tcbVCPU = vcpu;
    vcpu->vcpuTCB = tcb;

    if (tcb == NODE_STATE(ksCurThread)) {
        vcpu_switch(vcpu);
    }
}

void dissociateVCPUTCB(vcpu_t *vcpu, tcb_t *tcb)
{
    if (tcb->tcbArch.tcbVCPU != vcpu || vcpu->vcpuTCB != tcb) {
        fail("TCB and VCPU not associated.");
    }
    if (vcpu == ARCH_NODE_STATE(riscvHSCurVCPU)) {
        vcpu_invalidate_active();
    }
    tcb->tcbArch.tcbVCPU = NULL;
    vcpu->vcpuTCB = NULL;

    /* sanitize sstatus as without a VCPU a thread should only be in VU-mode */
    setRegister(tcb, SSTATUS, sanitiseRegister(SSTATUS, getRegister(tcb, SSTATUS), false));
}

static word_t readVCPUReg(vcpu_t *vcpu, word_t field)
{
    if (ARCH_NODE_STATE(riscvHSCurVCPU) == vcpu && ARCH_NODE_STATE(riscvHSVCPUActive)) {
        return vcpu_hw_read_reg(field);
    }
    return vcpu->regs[field];
}

static void writeVCPUReg(vcpu_t *vcpu, word_t field, word_t value)
{
    /* SIE and SIP hold the VS-level interrupts only, in the guest's bit
     * positions; the saved copy is what the hardware would hold. Unlike
     * AArch64, which stores any value: hvip and vsie are WARL, and a vCPU
     * that is not loaded must read back what it would read once loaded. */
    if (field == seL4_VCPUReg_SIE || field == seL4_VCPUReg_SIP) {
        value = value & (HIP_VS_MASK >> 1);
    }
    if (ARCH_NODE_STATE(riscvHSCurVCPU) == vcpu && ARCH_NODE_STATE(riscvHSVCPUActive)) {
        vcpu_hw_write_reg(field, value);
    } else {
        vcpu->regs[field] = value;
    }
}

exception_t invokeVCPUWriteReg(vcpu_t *vcpu, word_t field, word_t value)
{
    writeVCPUReg(vcpu, field, value);
    return EXCEPTION_NONE;
}

exception_t decodeVCPUWriteReg(cap_t cap, word_t length, word_t *buffer)
{
    word_t field;
    word_t value;
    if (length < 2) {
        userError("VCPUWriteReg: Truncated message.");
        current_syscall_error.type = seL4_TruncatedMessage;
        return EXCEPTION_SYSCALL_ERROR;
    }
    field = getSyscallArg(0, buffer);
    value = getSyscallArg(1, buffer);
    if (field >= seL4_VCPUReg_Num) {
        userError("VCPUWriteReg: Invalid field 0x%lx.", (long)field);
        current_syscall_error.type = seL4_InvalidArgument;
        current_syscall_error.invalidArgumentNumber = 1;
        return EXCEPTION_SYSCALL_ERROR;
    }
    setThreadState(NODE_STATE(ksCurThread), ThreadState_Restart);
    return invokeVCPUWriteReg(VCPU_PTR(cap_vcpu_cap_get_capVCPUPtr(cap)), field, value);
}

exception_t invokeVCPUReadReg(vcpu_t *vcpu, word_t field, bool_t call)
{
    tcb_t *thread;
    thread = NODE_STATE(ksCurThread);
    word_t value = readVCPUReg(vcpu, field);
    if (call) {
        word_t *ipcBuffer = lookupIPCBuffer(true, thread);
        setRegister(thread, badgeRegister, 0);
        unsigned int length = setMR(thread, ipcBuffer, 0, value);
        setRegister(thread, msgInfoRegister, wordFromMessageInfo(
                        seL4_MessageInfo_new(0, 0, 0, length)));
    }
    setThreadState(NODE_STATE(ksCurThread), ThreadState_Running);
    return EXCEPTION_NONE;
}

exception_t decodeVCPUReadReg(cap_t cap, word_t length, bool_t call, word_t *buffer)
{
    word_t field;
    if (length < 1) {
        userError("VCPUReadReg: Truncated message.");
        current_syscall_error.type = seL4_TruncatedMessage;
        return EXCEPTION_SYSCALL_ERROR;
    }

    field = getSyscallArg(0, buffer);

    if (field >= seL4_VCPUReg_Num) {
        userError("VCPUReadReg: Invalid field 0x%lx.", (long)field);
        current_syscall_error.type = seL4_InvalidArgument;
        current_syscall_error.invalidArgumentNumber = 1;
        return EXCEPTION_SYSCALL_ERROR;
    }

    setThreadState(NODE_STATE(ksCurThread), ThreadState_Restart);
    return invokeVCPUReadReg(VCPU_PTR(cap_vcpu_cap_get_capVCPUPtr(cap)), field, call);
}

exception_t invokeVCPUSetTCB(vcpu_t *vcpu, tcb_t *tcb)
{
    associateVCPUTCB(vcpu, tcb);

    return EXCEPTION_NONE;
}

exception_t decodeVCPUSetTCB(cap_t cap)
{
    cap_t tcbCap;
    if (current_extra_caps.excaprefs[0] == NULL) {
        userError("VCPU SetTCB: Truncated message.");
        current_syscall_error.type = seL4_TruncatedMessage;
        return EXCEPTION_SYSCALL_ERROR;
    }
    tcbCap = current_extra_caps.excaprefs[0]->cap;

    if (cap_get_capType(tcbCap) != cap_thread_cap) {
        userError("TCB cap is not a TCB cap.");
        current_syscall_error.type = seL4_IllegalOperation;
        return EXCEPTION_SYSCALL_ERROR;
    }

    setThreadState(NODE_STATE(ksCurThread), ThreadState_Restart);
    return invokeVCPUSetTCB(VCPU_PTR(cap_vcpu_cap_get_capVCPUPtr(cap)), TCB_PTR(cap_thread_cap_get_capTCBPtr(tcbCap)));
}

exception_t decodeRISCVVCPUInvocation(
    word_t label,
    word_t length,
    cptr_t cptr,
    cte_t *slot,
    cap_t cap,
    bool_t call,
    word_t *buffer
)
{
    switch (label) {
    case RISCVVCPUSetTCB:
        return decodeVCPUSetTCB(cap);
    case RISCVVCPUReadReg:
        return decodeVCPUReadReg(cap, length, call, buffer);
    case RISCVVCPUWriteReg:
        return decodeVCPUWriteReg(cap, length, buffer);
    default:
        userError("RISCV VCPU: Illegal operation.");
        current_syscall_error.type = seL4_IllegalOperation;
        return EXCEPTION_SYSCALL_ERROR;
    }
}

void handleVCPUFault(word_t cause)
{
    MCS_DO_IF_BUDGET({
        /* On a virtual-instruction exception stval holds the instruction's
         * bits, or zero where the hart does not supply them; then the VMM
         * reads the instruction at the guest's pc itself. The kernel never
         * reads guest memory. A VS-mode ecall reports no data. */
        word_t data = 0;
        if (cause == RISCVVirtualInstruction)
        {
            data = read_stval();
        }
        current_fault = seL4_Fault_VCPUFault_new(data, cause);
        handleFault(NODE_STATE(ksCurThread));
    })
    schedule();
    activateThread();
}

#endif /* CONFIG_RISCV_HYPERVISOR_SUPPORT */
