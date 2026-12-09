#include "cpu_common.h"

/* 每个阶段通过 CPU 结构体中的暂存值传递数据。请补全以下六个阶段。 */
void fetch(CPU *cpu)
{
	uint64_t byte0 = read_mem(cpu, cpu->pc, 1);
	if (cpu->stat != AOK) return;
	cpu->icode = (int)(byte0 >> 4);
	cpu->ifun = (int)(byte0 & 15);
	cpu->rA=cpu->rB=15;cpu->valC=0;
	unsigned rid;
	switch(cpu->icode)
	{
	case I_HALT:
		if(cpu->ifun){cpu->stat=INS;return;}
		cpu->stat=HLT;
		break;
	case I_NOP:
		if(cpu->ifun){cpu->stat=INS;return;}
		cpu->valP=cpu->pc+1;
		break;
	case I_RRMOVQ:
		if(cpu->ifun>6){cpu->stat=INS;return;}
		rid=read_mem(cpu,cpu->pc+1,1);
		if(cpu->stat!=AOK)return;
		cpu->rA=rid>>4;
		cpu->rB=rid&15;
		if(cpu->rA>14){cpu->stat=INS;return;}
		if(cpu->rB>14){cpu->stat=INS;return;}
		cpu->valP=cpu->pc+2;
		break;
	case I_IRMOVQ:
		if(cpu->ifun){cpu->stat=INS;return;}
		rid=read_mem(cpu,cpu->pc+1,1);
		if(cpu->stat!=AOK)return;
		cpu->rA=rid>>4;
		cpu->rB=rid&15;
		if(cpu->rA^15){cpu->stat=INS;return;}
		if(cpu->rB>14){cpu->stat=INS;return;}
		cpu->valC=read_mem(cpu,cpu->pc+2,8);
		cpu->valP=cpu->pc+10;
		break;
	case I_RMMOVQ:case I_MRMOVQ:
		if(cpu->ifun){cpu->stat=INS;return;}
		rid=read_mem(cpu,cpu->pc+1,1);
		if(cpu->stat!=AOK)return;
		cpu->rA=rid>>4;
		cpu->rB=rid&15;
		if(cpu->rA>14){cpu->stat=INS;return;}
		if(cpu->rB>14){cpu->stat=INS;return;}
		cpu->valC=read_mem(cpu,cpu->pc+2,8);
		cpu->valP=cpu->pc+10;
		break;
	case I_ALU:
		if(cpu->ifun>3){cpu->stat=INS;return;}
		rid=read_mem(cpu,cpu->pc+1,1);
		if(cpu->stat!=AOK)return;
		cpu->rA=rid>>4;
		cpu->rB=rid&15;
		if(cpu->rA>14){cpu->stat=INS;return;}
		if(cpu->rB>14){cpu->stat=INS;return;}
		cpu->valP=cpu->pc+2;
		break;
	case I_JMP:
		if(cpu->ifun>6){cpu->stat=INS;return;}
		cpu->valC=read_mem(cpu,cpu->pc+1,8);
		if(cpu->stat!=AOK)return;
		cpu->valP=cpu->pc+9;
		break;
	case I_CALL:
		if(cpu->ifun){cpu->stat=INS;return;}
		cpu->valC=read_mem(cpu,cpu->pc+1,8);
		if(cpu->stat!=AOK)return;
		cpu->rB=RSP;
		cpu->valP=cpu->pc+9;
		break;
	case I_RET:
		if(cpu->ifun){cpu->stat=INS;return;}
		cpu->rB=RSP;
		cpu->valP=cpu->pc+1;
		break;
	case I_PUSHQ:
		if(cpu->ifun){cpu->stat=INS;return;}
		rid=read_mem(cpu,cpu->pc+1,1);
		if(cpu->stat!=AOK)return;
		cpu->rA=rid>>4;
		cpu->rB=rid&15;
		if(cpu->rA>14){cpu->stat=INS;return;}
		if(cpu->rB^15){cpu->stat=INS;return;}
		cpu->rB=RSP;
		cpu->valP=cpu->pc+2;
		break;
	case I_POPQ:
		if(cpu->ifun){cpu->stat=INS;return;}
		rid=read_mem(cpu,cpu->pc+1,1);
		if(cpu->stat!=AOK)return;
		cpu->rA=rid>>4;
		cpu->rB=rid&15;
		if(cpu->rA>14){cpu->stat=INS;return;}
		if(cpu->rB^15){cpu->stat=INS;return;}
		cpu->rB=RSP;
		cpu->valP=cpu->pc+2;
		break;
	default:cpu->stat=INS;return;
	}
}

void decode(CPU *cpu)
{
	if(cpu->rA==RNONE)cpu->valA=0;
	else cpu->valA=cpu->reg[cpu->rA];
	if(cpu->rB==RNONE)cpu->valB=0;
	else cpu->valB=cpu->reg[cpu->rB];
}

void execute(CPU *cpu)
{
	switch(cpu->icode)
	{
	case I_RRMOVQ:
		cpu->valE=cpu->valA;
		break;
	case I_IRMOVQ:
		cpu->valE=cpu->valC;
		break;
	case I_RMMOVQ:
		cpu->valE=cpu->valC+cpu->valB;
		break;
	case I_MRMOVQ:
		cpu->valE=cpu->valC+cpu->valB;
		break;
	case I_ALU:
		if(!cpu->ifun)cpu->valE=cpu->valA+cpu->valB;
		else if(cpu->ifun==1)cpu->valE=cpu->valB-cpu->valA;
		else if(cpu->ifun==2)cpu->valE=cpu->valA&cpu->valB;
		else cpu->valE=cpu->valA^cpu->valB;
		cpu->zf=cpu->valE==0;
		cpu->sf=cpu->valE>>63;
		if(!cpu->ifun)cpu->of=
			((cpu->valA>>63)==(cpu->valB>>63))&&((cpu->valE>>63)!=(cpu->valA>>63));
		else if(cpu->ifun==1)cpu->of=
			((cpu->valA>>63)!=(cpu->valB>>63))&&((cpu->valE>>63)!=(cpu->valB>>63));
		else cpu->of=0;
		break;
	case I_CALL:case I_PUSHQ:
		cpu->valE=cpu->valB-8;
		break;
	case I_RET:case I_POPQ:
		cpu->valE=cpu->valB+8;
		break;
	}
	cpu->cnd=check_cond(cpu,cpu->ifun);
}

void memory_stage(CPU *cpu)
{
	switch(cpu->icode)
	{
	case I_RMMOVQ:
		write_mem(cpu,cpu->valE,8,cpu->valA);
		break;
	case I_MRMOVQ:
		cpu->valM=read_mem(cpu,cpu->valE,8);
		break;
	case I_CALL:
		write_mem(cpu,cpu->valE,8,cpu->valP);
		break;
	case I_PUSHQ:
		write_mem(cpu,cpu->valE,8,cpu->valA);
		break;
	case I_RET:case I_POPQ:
		cpu->valM=read_mem(cpu,cpu->valB,8);
	}
}

void write_back(CPU *cpu)
{
	unsigned char dstE=15,dstM=15;
	switch(cpu->icode)
	{
	case I_RRMOVQ:
		if(cpu->cnd)dstE=cpu->rB;
		break;
	case I_IRMOVQ:case I_ALU:
		dstE=cpu->rB;
		break;
	case I_MRMOVQ:
		dstM=cpu->rA;
		break;
	case I_CALL:case I_PUSHQ:
		dstE=RSP;
		break;
	case I_RET:
		dstE=RSP;
		break;
	case I_POPQ:
		dstE=RSP;
		dstM=cpu->rA;
		break;
	}
	cpu->reg[dstE]=cpu->valE;
	cpu->reg[dstM]=cpu->valM;
}

void update_pc(CPU *cpu)
{
	switch(cpu->icode)
	{
	case I_JMP:
		if(cpu->cnd)cpu->pc=cpu->valC;
		else cpu->pc=cpu->valP;
		break;
	case I_CALL:
		cpu->pc=cpu->valC;
		break;
	case I_RET:
		cpu->pc=cpu->valM;
		break;
	default:cpu->pc=cpu->valP;
	}
}
