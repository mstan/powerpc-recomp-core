/* SPDX-License-Identifier: MIT */
#include "cpu/cpu.h"
#include "frontend/decoder.h"
#include "backend/ppc_cycles.h"
#include <powerpc/interpreter.inc>
#include <stdio.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr,"interpreter include check failed at line %d\n",__LINE__); \
    return 1; } } while (0)

int main(void) {
    u8 memory[64]={0};
    CPUState cpu={.ram=memory,.ram_size=sizeof(memory)};
    const u32 entry=0x80003100u;
    PPCInst instruction=ppc_decode(0x38600007u,entry); /* addi r3,r0,7 */
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(cpu.gpr[3]==7u && cpu.pc==entry+4u && cpu.cycles==1u);

    cpu.gpr[4]=GC_RAM_BASE;
    instruction=ppc_decode(0x90640000u,entry+4u); /* stw r3,0(r4) */
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(memory[0]==0 && memory[1]==0 && memory[2]==0 && memory[3]==7);
    instruction=ppc_decode(0x80a40000u,entry+8u); /* lwz r5,0(r4) */
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(cpu.gpr[5]==7u && cpu.pc==entry+12u && !cpu.exception);

    instruction=(PPCInst){.op=PPC_OP_LWBRX,.address=entry+12u,.rD=6,.rA=4};
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(cpu.gpr[6]==0x07000000u);
    cpu.gpr[3]=0x12345678u;
    instruction=(PPCInst){.op=PPC_OP_STWBRX,.address=entry+16u,.rS=3,.rA=4};
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(memory[0]==0x78 && memory[1]==0x56 && memory[2]==0x34 && memory[3]==0x12);
    instruction=(PPCInst){.op=PPC_OP_LHBRX,.address=entry+20u,.rD=6,.rA=4};
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(cpu.gpr[6]==0x5678u);
    instruction=(PPCInst){.op=PPC_OP_STHBRX,.address=entry+24u,.rS=3,.rA=4};
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(memory[0]==0x78 && memory[1]==0x56);

    cpu.msr=MSR_FP;cpu.fpr[1]=1.5;cpu.fpr[2]=2.25;
    instruction=ppc_decode(0xfc61102au,entry+28u); /* fadd f3,f1,f2 */
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK(cpu.fpr[3]==3.75 && !cpu.exception);
    cpu.msr=0;instruction.address=entry+32u;
    const u64 cycles=cpu.cycles;
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK((cpu.exception&PPC_EXC_FP_UNAVAILABLE) && cpu.srr0==entry+32u &&
          cpu.fpr[3]==3.75 && cpu.cycles>cycles);

    cpu.exception=0;cpu.program_exception=0;
    instruction=ppc_decode(0u,entry+36u);
    CHECK(dr_ppc_interpret_decoded(&cpu,&instruction));
    CHECK((cpu.exception&PPC_EXC_PROGRAM) &&
          (cpu.program_exception&PPC_PROGRAM_ILLEGAL) && cpu.srr0==entry+36u);
    return 0;
}
