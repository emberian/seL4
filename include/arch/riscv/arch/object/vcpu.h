
#ifndef __ARCH_OBJECT_VCPU_H
#define __ARCH_OBJECT_VCPU_H

#include <config.h>

#ifdef CONFIG_RISCV_HYPERVISOR_SUPPORT

#include <api/failures.h>
#include <linker.h>

/* A vCPU is the VS-level state of one guest hart. The guest's integer
 * registers, pc and privilege (VS or VU: sstatus.SPP) are the user context of
 * the thread it is bound to. */
struct vcpu {
    struct tcb *vcpuTCB;
    word_t regs[seL4_VCPUReg_Num];
};

typedef struct vcpu vcpu_t;
compile_assert(vcpu_size_correct, sizeof(struct vcpu) <= BIT(VCPU_SIZE_BITS));

BOOT_CODE bool_t vcpu_boot_init(void);
void vcpu_init(vcpu_t *vcpu);
void vcpu_finalise(vcpu_t *vcpu);
void associateVCPUTCB(vcpu_t *vcpu, tcb_t *tcb);
void dissociateVCPUTCB(vcpu_t *vcpu, tcb_t *tcb);

exception_t decodeRISCVVCPUInvocation(
    word_t label,
    unsigned int length,
    cptr_t cptr,
    cte_t *slot,
    cap_t cap,
    bool_t call,
    word_t *buffer
);

void vcpu_switch(vcpu_t *new);
void vcpu_own_vs_stage(vcpu_t *vcpu, hw_vmid_t hw_vmid);

exception_t decodeVCPUWriteReg(cap_t cap, unsigned int length, word_t *buffer);
exception_t decodeVCPUReadReg(cap_t cap, unsigned int length, bool_t call, word_t *buffer);
exception_t decodeVCPUSetTCB(cap_t cap, extra_caps_t extraCaps);

exception_t invokeVCPUWriteReg(vcpu_t *vcpu, word_t field, word_t value);
exception_t invokeVCPUReadReg(vcpu_t *vcpu, word_t field, bool_t call);
exception_t invokeVCPUSetTCB(vcpu_t *vcpu, tcb_t *tcb);

void handleVCPUFault(word_t cause);
#endif


#endif
