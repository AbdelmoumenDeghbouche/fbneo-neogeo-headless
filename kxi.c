/* made by gen68.py: do not edit */
#include "m68kcpu.h"
extern unsigned char* kxRam; extern const unsigned char* kxRom; extern const unsigned char* kxBank; extern int kx_ev;
extern const unsigned char* kxBios; extern unsigned kx_idle[2];
typedef struct { const unsigned char* rom; const unsigned char* bank; uint x, n, z, v, c, i0, i1; int ev, trap; } S;
typedef struct { m68ki_cpu_core* k; unsigned char* ram; const unsigned char* cb; uint pc, ir; int cy; uint pp; } L;
#define AI static inline __attribute__((always_inline))
#define NI static __attribute__((noinline))
#define likely(a) __builtin_expect(!!(a), 1)
#define unlikely(a) __builtin_expect(!!(a), 0)
#undef m68ki_remaining_cycles
extern int m68k_ICount; void kx_vram(uint a, uint v);
#ifdef KX_DEBUG
extern unsigned kx_cnt[512];
#define CNT(a, w) kx_cnt[(w) << 8 | ((a) >> 16 & 255)]++;
#else
#define CNT(a, w)
#endif
NI uint sl_r8(uint a, int cy) { CNT(a, 0) m68k_ICount = cy; return M68KReadByte(a); }
NI uint sl_r16(uint a, int cy) { CNT(a, 0) m68k_ICount = cy; return M68KReadWord(a); }
NI uint sl_r32(uint a, int cy) { CNT(a, 0) m68k_ICount = cy; return M68KReadLong(a); }
/* a write to hardware: kx_ev = it changed the time left, asked for a stop or changed the ROM bank */
NI int sl_w8(uint a, uint v, int cy) { CNT(a, 1) m68k_ICount = cy; M68KWriteByte(a, v); kx_ev = m68k_ICount != cy || m68ki_cpu.end_run; return m68k_ICount; }
NI int sl_w16(uint a, uint v, int cy) { CNT(a, 1) m68k_ICount = cy; M68KWriteWord(a, v); kx_ev = m68k_ICount != cy || m68ki_cpu.end_run; return m68k_ICount; }
NI int sl_w32(uint a, uint v, int cy) { CNT(a, 1) m68k_ICount = cy; M68KWriteLong(a, v); kx_ev = m68k_ICount != cy || m68ki_cpu.end_run; return m68k_ICount; }
AI uint rot(uint v) { return v >> 16 | v << 16; }
#define VR(a) ((a) >> 3 == 0x3C0000 >> 3 && ((a) & 7) < 6 && !((a) & 1))
#define FA static __attribute__((noinline, cold))
#define BIG (1 << 29)	/* the time left minus BIG = something happened: leave after this instruction */
static uint f_r8(S* s, uint a, int cy) { if (likely(a - 0x400 < 0xFFC00)) return s->rom[a ^ 1]; if (likely((a >> 20) == 2)) return s->bank[(a & 0xFFFFF) ^ 1]; return sl_r8(a, cy) & 255; }
static uint f_r16(S* s, uint a, int cy) { if (likely(!(a & 1))) { if (likely(a - 0x400 < 0xFFC00)) return *(const unsigned short*)(s->rom + a); if (likely((a >> 20) == 2)) return *(const unsigned short*)(s->bank + (a & 0xFFFFF)); } return sl_r16(a, cy) & 65535; }
static uint f_r32(S* s, uint a, int cy) { if (likely(!(a & 1))) { if (likely(a - 0x400 < 0xFFC00)) return rot(*(const uint*)(s->rom + a)); if (likely((a >> 20) == 2)) return rot(*(const uint*)(s->bank + (a & 0xFFFFF))); } return sl_r32(a, cy); }
static int ev(S* s, int cy) { s->bank = kxBank; if (kx_ev && !s->ev) { s->ev = 1; cy -= BIG; } return cy; }
FA int f_w8(S* s, uint a, uint v, int cy) { return ev(s, sl_w8(a, v & 255, cy)); }
FA int f_w16(S* s, uint a, uint v, int cy) { if (VR(a)) { kx_vram(a, v & 65535); return cy; } return ev(s, sl_w16(a, v & 65535, cy)); }
FA int f_w32(S* s, uint a, uint v, int cy) { if (VR(a) && VR(a + 2)) { kx_vram(a, v >> 16); kx_vram(a + 2, v & 65535); return cy; } return ev(s, sl_w32(a, v, cy)); }
AI uint r8(S* s, L* l, uint a) { a &= 0xFFFFFF; if (likely((a >> 16) == 0x10)) return l->ram[(a & 0xFFFF) ^ 1]; return f_r8(s, a, l->cy); }
AI uint r16(S* s, L* l, uint a) { a &= 0xFFFFFF; if (likely((a & 0xFF0001) == 0x100000)) return *(const unsigned short*)(l->ram + (a & 0xFFFF)); return f_r16(s, a, l->cy); }
AI uint r32(S* s, L* l, uint a) { a &= 0xFFFFFF; if (likely((a & 0xFF0001) == 0x100000)) return rot(*(const uint*)(l->ram + (a & 0xFFFF))); return f_r32(s, a, l->cy); }
AI void w8(S* s, L* l, uint a, uint v) { a &= 0xFFFFFF; if (likely((a >> 16) == 0x10)) l->ram[(a & 0xFFFF) ^ 1] = v; else l->cy = f_w8(s, a, v, l->cy); }
AI void w16(S* s, L* l, uint a, uint v) { a &= 0xFFFFFF; if (likely((a & 0xFF0001) == 0x100000)) *(unsigned short*)(l->ram + (a & 0xFFFF)) = v; else l->cy = f_w16(s, a, v, l->cy); }
AI void w32(S* s, L* l, uint a, uint v) { a &= 0xFFFFFF; if (likely((a & 0xFF0001) == 0x100000)) *(uint*)(l->ram + (a & 0xFFFF)) = rot(v); else l->cy = f_w32(s, a, v, l->cy); }
#define KXO(m, n) sl_##m
#undef m68ki_read_8
#undef m68ki_read_16
#undef m68ki_read_32
#undef m68ki_write_8
#undef m68ki_write_16
#undef m68ki_write_32
#undef m68ki_read_imm_8
#undef m68ki_read_pcrel_8
#undef m68ki_read_pcrel_16
#undef m68ki_read_pcrel_32
#define m68ki_read_8(A) r8(s, l, A)
#define m68ki_read_16(A) r16(s, l, A)
#define m68ki_read_32(A) r32(s, l, A)
#define m68ki_read_pcrel_8(A) r8(s, l, A)
#define m68ki_read_pcrel_16(A) r16(s, l, A)
#define m68ki_read_pcrel_32(A) r32(s, l, A)
#define m68ki_write_8(A, V) w8(s, l, A, V)
#define m68ki_write_16(A, V) w16(s, l, A, V)
#define m68ki_write_32(A, V) w32(s, l, A, V)
AI uint imm16(S* s, L* l) { uint v = *(const unsigned short*)(l->cb + l->pc); l->pc += 2; return v; }
AI uint imm32(S* s, L* l) { uint a = imm16(s, l); return a << 16 | imm16(s, l); }
#define m68ki_read_imm_8() (imm16(s, l) & 255)
#define m68ki_read_imm_16() imm16(s, l)
#define m68ki_read_imm_32() imm32(s, l)
#define m68ki_cpu (*l->k)
#undef REG_PC
#undef REG_PPC
#undef REG_IR
#undef FLAG_X
#undef FLAG_N
#undef FLAG_Z
#undef FLAG_V
#undef FLAG_C
#define REG_PC l->pc
#define REG_PPC l->pp
#define REG_IR l->ir
#define FLAG_X s->x
#define FLAG_N s->n
#define FLAG_Z s->z
#define FLAG_V s->v
#define FLAG_C s->c
#undef USE_CYCLES
#undef USE_ALL_CYCLES
#undef GET_CYCLES
#define USE_CYCLES(A) (l->cy -= (int)(A))
#define USE_ALL_CYCLES() (l->cy = 0)
#define GET_CYCLES() l->cy
#undef CYC_SCC_R_TRUE
#undef CYC_MOVEM_W
#undef CYC_MOVEM_L
#undef CYC_SHIFT
#define CYC_SCC_R_TRUE 2
#define CYC_MOVEM_W 2
#define CYC_MOVEM_L 3
#define CYC_SHIFT 1
#undef m68ki_cmpild_callback
#define m68ki_cmpild_callback(v, r)
#undef m68ki_trace_t0
#define m68ki_trace_t0()
#undef m68ki_exception_trap
#define m68ki_exception_trap(v) (s->trap = 1)
AI uint ea_ix(S* s, L* l, uint An) { uint e = imm16(s, l), X = l->k->dar[e >> 12]; if (!(e & 0x800)) X = (sint16)X; return An + X + (sint8)e; }
#define m68ki_get_ea_ix(A) ea_ix(s, l, A)
AI uint ea_pcdi(S* s, L* l) { uint p = l->pc; return p + (sint16)imm16(s, l); }
#define m68ki_get_ea_pcdi() ea_pcdi(s, l)
#define m68ki_get_ea_pcix() ea_ix(s, l, l->pc)
AI void push32(S* s, L* l, uint v) { REG_SP -= 4; w32(s, l, REG_SP, v); }
AI uint pull32(S* s, L* l) { uint a = REG_SP; REG_SP = a + 4; return r32(s, l, a); }
#define m68ki_push_32(V) push32(s, l, V)
#define m68ki_pull_32() pull32(s, l)
#define m68ki_jump(A) (l->pc = (A))
#define OPER_AY_AI_8() m68ki_read_8(EA_AY_AI_8())
#define OPER_AY_AI_16() m68ki_read_16(EA_AY_AI_16())
#define OPER_AY_AI_32() m68ki_read_32(EA_AY_AI_32())
#define OPER_AY_PI_8() m68ki_read_8(EA_AY_PI_8())
#define OPER_AY_PI_16() m68ki_read_16(EA_AY_PI_16())
#define OPER_AY_PI_32() m68ki_read_32(EA_AY_PI_32())
#define OPER_AY_PD_8() m68ki_read_8(EA_AY_PD_8())
#define OPER_AY_PD_16() m68ki_read_16(EA_AY_PD_16())
#define OPER_AY_PD_32() m68ki_read_32(EA_AY_PD_32())
#define OPER_AY_DI_8() m68ki_read_8(EA_AY_DI_8())
#define OPER_AY_DI_16() m68ki_read_16(EA_AY_DI_16())
#define OPER_AY_DI_32() m68ki_read_32(EA_AY_DI_32())
#define OPER_AY_IX_8() m68ki_read_8(EA_AY_IX_8())
#define OPER_AY_IX_16() m68ki_read_16(EA_AY_IX_16())
#define OPER_AY_IX_32() m68ki_read_32(EA_AY_IX_32())
#define OPER_AX_AI_8() m68ki_read_8(EA_AX_AI_8())
#define OPER_AX_AI_16() m68ki_read_16(EA_AX_AI_16())
#define OPER_AX_AI_32() m68ki_read_32(EA_AX_AI_32())
#define OPER_AX_PI_8() m68ki_read_8(EA_AX_PI_8())
#define OPER_AX_PI_16() m68ki_read_16(EA_AX_PI_16())
#define OPER_AX_PI_32() m68ki_read_32(EA_AX_PI_32())
#define OPER_AX_PD_8() m68ki_read_8(EA_AX_PD_8())
#define OPER_AX_PD_16() m68ki_read_16(EA_AX_PD_16())
#define OPER_AX_PD_32() m68ki_read_32(EA_AX_PD_32())
#define OPER_AX_DI_8() m68ki_read_8(EA_AX_DI_8())
#define OPER_AX_DI_16() m68ki_read_16(EA_AX_DI_16())
#define OPER_AX_DI_32() m68ki_read_32(EA_AX_DI_32())
#define OPER_AX_IX_8() m68ki_read_8(EA_AX_IX_8())
#define OPER_AX_IX_16() m68ki_read_16(EA_AX_IX_16())
#define OPER_AX_IX_32() m68ki_read_32(EA_AX_IX_32())
#define OPER_A7_PI_8() m68ki_read_8(EA_A7_PI_8())
#define OPER_A7_PD_8() m68ki_read_8(EA_A7_PD_8())
#define OPER_AW_8() m68ki_read_8(EA_AW_8())
#define OPER_AW_16() m68ki_read_16(EA_AW_16())
#define OPER_AW_32() m68ki_read_32(EA_AW_32())
#define OPER_AL_8() m68ki_read_8(EA_AL_8())
#define OPER_AL_16() m68ki_read_16(EA_AL_16())
#define OPER_AL_32() m68ki_read_32(EA_AL_32())
#define OPER_PCDI_8() m68ki_read_pcrel_8(EA_PCDI_8())
#define OPER_PCDI_16() m68ki_read_pcrel_16(EA_PCDI_16())
#define OPER_PCDI_32() m68ki_read_pcrel_32(EA_PCDI_32())
#define OPER_PCIX_8() m68ki_read_pcrel_8(EA_PCIX_8())
#define OPER_PCIX_16() m68ki_read_pcrel_16(EA_PCIX_16())
#define OPER_PCIX_32() m68ki_read_pcrel_32(EA_PCIX_32())
#undef CYC_BCC_NOTAKE_B
#undef CYC_BCC_NOTAKE_W
#undef CYC_DBCC_F_NOEXP
#undef CYC_DBCC_F_EXP
#define CYC_BCC_NOTAKE_B (-2)
#define CYC_BCC_NOTAKE_W 2
#define CYC_DBCC_F_NOEXP (-2)
#define CYC_DBCC_F_EXP 2
#define m68ki_branch_8(A) (l->pc += (sint8)(A))
#define m68ki_branch_16(A) (l->pc += (sint16)(A))
#define PN __attribute__((preserve_none))
typedef PN int (*op_t)(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy);
static const op_t F[]; static const unsigned short N[65536];
static PN __attribute__((noinline, cold)) int leave(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint r, int cy) { k->x_flag = s->x; k->n_flag = s->n; k->not_z_flag = s->z; k->v_flag = s->v; k->c_flag = s->c; k->pc = pc; m68k_ICount = s->ev ? cy + BIG : cy; return r; }
#define TAIL __attribute__((musttail)) return
/* the next instruction. JUMP (after a branch): s->i0..i1 = the waiting loop (the old interpreter skips its turns); another program area: far_ */
#define GO() do { uint ir = *(const unsigned short*)(cb + pc); TAIL F[N[ir]](s, k, ram, cb, pc + 2, ir, cy); } while (0)
#define SEQ() do { uint pc = l->pc; int cy = l->cy; if (unlikely(cy <= 0)) TAIL leave(s, k, ram, cb, pc, 1, cy); GO(); } while (0)
#define JUMP() do { uint pc = l->pc; int cy = l->cy; if (unlikely(cy <= 0)) TAIL leave(s, k, ram, cb, pc, 1, cy); if (unlikely(pc - s->i0 <= s->i1)) TAIL leave(s, k, ram, cb, pc, 0, cy); if (unlikely(pc >= 0x100000)) TAIL far_(s, k, ram, cb, pc, 0, cy); cb = s->rom; GO(); } while (0)
static PN __attribute__((noinline)) int far_(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { if (pc - 0xC00000 >= 0x20000) TAIL leave(s, k, ram, cb, pc, 0, cy); cb = kxBios - 0xC00000; GO(); }
static PN int O_old(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { TAIL leave(s, k, ram, cb, pc - 2, 0, cy); }

AI void m68k_op_beq_8(S* const s, L* const l)
{
	if(COND_EQ())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_beq_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_beq_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_dbf_16(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = MASK_OUT_ABOVE_16(*r_dst - 1);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
	if(res != 0xffff)
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		USE_CYCLES(CYC_DBCC_F_NOEXP);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_DBCC_F_EXP);
}
static PN int O_dbf_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_dbf_16(s, l); l->cy -= 12; JUMP(); }

AI void m68k_op_move_16_d_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_di_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_d(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_16_d_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_addi_16_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_addi_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_d_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_rts_32(S* const s, L* const l)
{
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_jump(m68ki_pull_32());
}
static PN int O_rts_32(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_rts_32(s, l); l->cy -= 16; JUMP(); }

AI void m68k_op_moveq_32(S* const s, L* const l)
{
	uint res = DX = MAKE_INT_8(MASK_OUT_ABOVE_8(REG_IR));

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_moveq_32(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_moveq_32(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_16_pi_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_add_16_er_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_16_ai_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bcc_8(S* const s, L* const l)
{
	if(COND_CC())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bcc_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bcc_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_8_d_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_cmpi_16_d(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(DY);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmpi_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_beq_16(S* const s, L* const l)
{
	if(COND_EQ())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_beq_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_beq_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_tst_8_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_8_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_btst_8_s_di(S* const s, L* const l)
{
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_DI_8() & (1 << bit);
}
static PN int O_btst_8_s_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_s_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bne_8(S* const s, L* const l)
{
	if(COND_NE())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bne_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bne_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_bhi_8(S* const s, L* const l)
{
	if(COND_HI())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bhi_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bhi_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_add_16_er_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bpl_8(S* const s, L* const l)
{
	if(COND_PL())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bpl_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bpl_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_add_8_er_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_addq_16_di(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addq_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_lea_32_di(S* const s, L* const l)
{
	AX = EA_AY_DI_32();
}
static PN int O_lea_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lea_32_di(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_di_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_16_ai_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_d_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_ai_i(S* const s, L* const l)
{
	uint res = OPER_I_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_addq_32_a(S* const s, L* const l)
{
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + (((REG_IR >> 9) - 1) & 7) + 1);
}
static PN int O_addq_32_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_swap_32(S* const s, L* const l)
{
	uint* r_dst = &DY;

	FLAG_Z = MASK_OUT_ABOVE_32(*r_dst<<16);
	*r_dst = (*r_dst>>16) | FLAG_Z;

	FLAG_Z = *r_dst;
	FLAG_N = NFLAG_32(*r_dst);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_swap_32(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_swap_32(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_32_pi_d(S* const s, L* const l)
{
	uint res = DY;
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_d(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_addi_16_di(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addi_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_16_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_bne_16(S* const s, L* const l)
{
	if(COND_NE())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bne_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bne_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_add_16_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_add_16_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bcs_8(S* const s, L* const l)
{
	if(COND_CS())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bcs_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bcs_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_8_pi_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_16_di_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bsr_16(S* const s, L* const l)
{
	uint offset = OPER_I_16();
	m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	REG_PC -= 2;
	m68ki_branch_16(offset);
}
static PN int O_bsr_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bsr_16(s, l); l->cy -= 18; JUMP(); }

AI void m68k_op_lsl_16_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (8-shift);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_16_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_16_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_bra_8(S* const s, L* const l)
{
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_bra_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bra_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_movea_32_d(S* const s, L* const l)
{
	AX = DY;
}
static PN int O_movea_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_16_ai_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_andi_16_d(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DY &= (OPER_I_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_andi_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmpi_16_di(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint dst = OPER_AY_DI_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmpi_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_andi_8_d(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DY &= (OPER_I_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_andi_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_8_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmp_16_di(S* const s, L* const l)
{
	uint src = OPER_AY_DI_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_nop(S* const s, L* const l)
{
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
}
static PN int O_nop(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_nop(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_8_di_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_d(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subq_16_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_subq_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_movea_32_di(S* const s, L* const l)
{
	AX = OPER_AY_DI_32();
}
static PN int O_movea_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bra_16(S* const s, L* const l)
{
	uint offset = OPER_I_16();
	REG_PC -= 2;
	m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
	m68ki_branch_16(offset);
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_bra_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bra_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_jmp_32_ai(S* const s, L* const l)
{
	m68ki_jump(EA_AY_AI_32());
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_jmp_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jmp_32_ai(s, l); l->cy -= 8; JUMP(); }

AI void m68k_op_clr_16_d(S* const s, L* const l)
{
	DY &= 0xffff0000;

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_add_16_er_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_d_a(S* const s, L* const l)
{
	uint res = AY;
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_bmi_16(S* const s, L* const l)
{
	if(COND_MI())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bmi_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bmi_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_adda_16_d(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + MAKE_INT_16(DY));
}
static PN int O_adda_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_d_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_movea_32_pcix(S* const s, L* const l)
{
	AX = OPER_PCIX_32();
}
static PN int O_movea_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_addq_16_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_addq_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_neg_16_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_16(*r_dst);

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (*r_dst & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_neg_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_16_d_i(S* const s, L* const l)
{
	uint res = OPER_I_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bmi_8(S* const s, L* const l)
{
	if(COND_MI())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bmi_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bmi_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_sub_16_er_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_cmp_8_di(S* const s, L* const l)
{
	uint src = OPER_AY_DI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_clr_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_8_d_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_sub_16_er_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_tst_16_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_16_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_d_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_pd(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_clr_16_di(S* const s, L* const l)
{
	m68ki_write_16(EA_AY_DI_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_lea_32_al(S* const s, L* const l)
{
	AX = EA_AL_32();
}
static PN int O_lea_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lea_32_al(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_di_d(S* const s, L* const l)
{
	uint res = DY;
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_or_16_er_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= MASK_OUT_ABOVE_16(DY)));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_cmpi_8_di(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = OPER_AY_DI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmpi_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_add_16_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_add_16_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_subq_16_di(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subq_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_ix_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_d(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_32_er_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_jsr_32_pcdi(S* const s, L* const l)
{
	uint ea = EA_PCDI_32();
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
}
static PN int O_jsr_32_pcdi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jsr_32_pcdi(s, l); l->cy -= 18; JUMP(); }

AI void m68k_op_lsr_16_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_16_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_16_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_clr_8_d(S* const s, L* const l)
{
	DY &= 0xffffff00;

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_8_pd7_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_jsr_32_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
}
static PN int O_jsr_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jsr_32_al(s, l); l->cy -= 20; JUMP(); }

AI void m68k_op_move_8_di_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_lea_32_pcdi(S* const s, L* const l)
{
	AX = EA_PCDI_32();
}
static PN int O_lea_32_pcdi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lea_32_pcdi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmp_16_d(S* const s, L* const l)
{
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_32_al_d(S* const s, L* const l)
{
	uint res = DY;
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_d(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_and_8_er_d(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (DY | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_sub_8_er_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bgt_16(S* const s, L* const l)
{
	if(COND_GT())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bgt_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bgt_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_ori_8_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DY |= OPER_I_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_8_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_sub_8_er_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bls_8(S* const s, L* const l)
{
	if(COND_LS())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bls_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bls_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_jsr_32_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
}
static PN int O_jsr_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jsr_32_ai(s, l); l->cy -= 16; JUMP(); }

AI void m68k_op_move_8_di_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_movea_32_ix(S* const s, L* const l)
{
	AX = OPER_AY_IX_32();
}
static PN int O_movea_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_addi_32_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_addi_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_32_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_ble_16(S* const s, L* const l)
{
	if(COND_LE())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_ble_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ble_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_32_d_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_pi_i(S* const s, L* const l)
{
	uint res = OPER_I_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_d_i(S* const s, L* const l)
{
	uint res = OPER_I_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movea_32_ai(S* const s, L* const l)
{
	AX = OPER_AY_AI_32();
}
static PN int O_movea_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_d_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subq_8_di(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subq_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_addq_8_pi(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addq_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_rol_8_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint orig_shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROL_8(src, shift);

	if(orig_shift != 0)
		USE_CYCLES(orig_shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = src << orig_shift;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_rol_8_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_rol_8_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_ext_16(S* const s, L* const l)
{
	uint* r_dst = &DY;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | MASK_OUT_ABOVE_8(*r_dst) | (GET_MSB_8(*r_dst) ? 0xff00 : 0);

	FLAG_N = NFLAG_16(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_16(*r_dst);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_ext_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ext_16(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_32_pd_a(S* const s, L* const l)
{
	uint res = AY;
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_a(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movea_32_pi(S* const s, L* const l)
{
	AX = OPER_AY_PI_32();
}
static PN int O_movea_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_d_d(S* const s, L* const l)
{
	uint res = DY;
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_ori_8_di(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_8_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_eor_8_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY ^= MASK_OUT_ABOVE_8(DX));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_mulu_16_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_16(DY) * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_d(s, l); l->cy -= 54; SEQ(); }

AI void m68k_op_andi_8_di(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
}
static PN int O_andi_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_8_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_tst_16_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_or_8_er_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= MASK_OUT_ABOVE_8(DY)));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_32_di_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_pi(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_32_pi_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_movea_32_a(S* const s, L* const l)
{
	AX = AY;
}
static PN int O_movea_32_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_cmpi_32_d(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint dst = DY;
	uint res = dst - src;

	m68ki_cmpild_callback(src, REG_IR & 7);		   /* auto-disable (see m68kcpu.h) */

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpi_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_32_d(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_jmp_32_al(S* const s, L* const l)
{
	m68ki_jump(EA_AL_32());
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_jmp_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jmp_32_al(s, l); l->cy -= 12; JUMP(); }

AI void m68k_op_bpl_16(S* const s, L* const l)
{
	if(COND_PL())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bpl_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bpl_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_32_di_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_di(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_btst_32_s_d(S* const s, L* const l)
{
	FLAG_Z = DY & (1 << (OPER_I_8() & 0x1f));
}
static PN int O_btst_32_s_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_32_s_d(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_cmpi_8_d(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(DY);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmpi_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_8_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_di_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_tst_16_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_16_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_d_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_d_a(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(AY);
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_16_d_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bvc_8(S* const s, L* const l)
{
	if(COND_VC())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bvc_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bvc_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_jmp_32_pcix(S* const s, L* const l)
{
	m68ki_jump(EA_PCIX_32());
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_jmp_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jmp_32_pcix(s, l); l->cy -= 14; JUMP(); }

AI void m68k_op_move_16_di_i(S* const s, L* const l)
{
	uint res = OPER_I_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_neg_32_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = 0 - *r_dst;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(*r_dst, 0, res);
	FLAG_V = (*r_dst & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_neg_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_32_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_addq_8_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_addq_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_subi_16_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_subi_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_pd_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_di_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sub_16_er_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_al_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY);
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_and_8_er_di(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_DI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_not_8_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = MASK_OUT_ABOVE_8(~*r_dst);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_cmp_16_al(S* const s, L* const l)
{
	uint src = OPER_AL_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_btst_8_r_di(S* const s, L* const l)
{
	FLAG_Z = OPER_AY_DI_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_jsr_32_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
}
static PN int O_jsr_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jsr_32_aw(s, l); l->cy -= 18; JUMP(); }

AI void m68k_op_cmp_8_d(S* const s, L* const l)
{
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_16_d_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_bge_8(S* const s, L* const l)
{
	if(COND_GE())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bge_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bge_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_sub_16_er_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_pi_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_pi_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_al_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_32_di_a(S* const s, L* const l)
{
	uint res = AY;
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_a(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bclr_8_s_di(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_s_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_s_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_cmpi_8_ai(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = OPER_AY_AI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmpi_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_lsl_8_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = MASK_OUT_ABOVE_8(src << shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << shift;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_8_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_8_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_tst_32_d(S* const s, L* const l)
{
	uint res = DY;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_32_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_add_32_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_add_32_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_re_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_tst_8_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_8_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_or_8_er_di(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_DI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_tst_8_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_8_d_i(S* const s, L* const l)
{
	uint res = OPER_I_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bcs_16(S* const s, L* const l)
{
	if(COND_CS())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bcs_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bcs_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_32_di_i(S* const s, L* const l)
{
	uint res = OPER_I_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_i(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_clr_32_di(S* const s, L* const l)
{
	m68ki_write_32(EA_AY_DI_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_sub_32_er_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_lea_32_ix(S* const s, L* const l)
{
	AX = EA_AY_IX_32();
}
static PN int O_lea_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lea_32_ix(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movea_32_i(S* const s, L* const l)
{
	AX = OPER_I_32();
}
static PN int O_movea_32_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_32_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_16_pi_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_tst_32_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_32_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bge_16(S* const s, L* const l)
{
	if(COND_GE())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bge_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bge_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_tst_8_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_8_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_addq_8_di(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addq_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bhi_16(S* const s, L* const l)
{
	if(COND_HI())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bhi_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bhi_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_16_ix_a(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_a(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_32_er_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_tst_8_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_8_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_di_i(S* const s, L* const l)
{
	uint res = OPER_I_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_addx_8_rr(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
}
static PN int O_addx_8_rr(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addx_8_rr(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_move_8_al_i(S* const s, L* const l)
{
	uint res = OPER_I_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_i(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_lea_32_ai(S* const s, L* const l)
{
	AX = EA_AY_AI_32();
}
static PN int O_lea_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lea_32_ai(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_cmpi_8_al(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = OPER_AL_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmpi_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_movem_32_er_pi(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_er_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movem_32_re_pd(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			ea -= 4;
			m68ki_write_16(ea+2, REG_DA[15-i] & 0xFFFF );
			m68ki_write_16(ea, (REG_DA[15-i] >> 16) & 0xFFFF );
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_re_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_re_pd(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_andi_32_d(S* const s, L* const l)
{
	FLAG_Z = DY &= (OPER_I_32());

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_andi_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_32_d(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_subq_32_a(S* const s, L* const l)
{
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - ((((REG_IR >> 9) - 1) & 7) + 1));
}
static PN int O_subq_32_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_32_pi_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_pi_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_or_8_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_8_ai_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_al_i(S* const s, L* const l)
{
	uint res = OPER_I_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_i(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_exg_32_dd(S* const s, L* const l)
{
	uint* reg_a = &DX;
	uint* reg_b = &DY;
	uint tmp = *reg_a;
	*reg_a = *reg_b;
	*reg_b = tmp;
}
static PN int O_exg_32_dd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_exg_32_dd(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_adda_16_di(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_DI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_32_di_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_ix(s, l); l->cy -= 30; SEQ(); }

AI void m68k_op_mulu_16_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = OPER_I_16() * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_i(s, l); l->cy -= 58; SEQ(); }

AI void m68k_op_move_8_ai_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmp_32_di(S* const s, L* const l)
{
	uint src = OPER_AY_DI_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_eori_8_di(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_8_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_addq_32_di(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addq_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_8_d_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_bsr_8(S* const s, L* const l)
{
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
}
static PN int O_bsr_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bsr_8(s, l); l->cy -= 18; JUMP(); }

AI void m68k_op_move_8_ai_i(S* const s, L* const l)
{
	uint res = OPER_I_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_ai_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_tst_16_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_16_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_tst_16_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_16_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_sub_32_er_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sub_8_er_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_subq_32_di(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subq_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_ror_16_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = ROR_16(src, shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_16_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_16_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_or_8_er_ix(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_IX_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_8_ai(S* const s, L* const l)
{
	uint src = OPER_AY_AI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_ai_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_pi_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_andi_16_di(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
}
static PN int O_andi_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_16_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_addi_8_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_addi_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_8_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_or_8_er_pi(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_PI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_adda_32_d(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + DY);
}
static PN int O_adda_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_pi_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_clr_16_pi(S* const s, L* const l)
{
	m68ki_write_16(EA_AY_PI_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_asr_32_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = src >> shift;

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	if(GET_MSB_32(src))
		res |= m68ki_shift_32_table[shift];

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_X = FLAG_C = src << (9-shift);
}
static PN int O_asr_32_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_asr_32_s(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_exg_32_da(S* const s, L* const l)
{
	uint* reg_a = &DX;
	uint* reg_b = &AY;
	uint tmp = *reg_a;
	*reg_a = *reg_b;
	*reg_b = tmp;
}
static PN int O_exg_32_da(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_exg_32_da(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_ble_8(S* const s, L* const l)
{
	if(COND_LE())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_ble_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ble_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_8_d_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_d_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_d_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_lsr_8_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_8_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_8_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_jmp_32_aw(S* const s, L* const l)
{
	m68ki_jump(EA_AW_32());
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_jmp_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jmp_32_aw(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_lsl_32_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (24-shift);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_32_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_32_s(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bchg_32_s_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint mask = ((uint)1 << (OPER_I_8() & 0x1f));

	FLAG_Z = *r_dst & mask;
	*r_dst ^= mask;
}
static PN int O_bchg_32_s_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_32_s_d(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_divu_16_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_d(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 140; SEQ(); }

AI void m68k_op_move_16_al_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_btst_8_s_al(S* const s, L* const l)
{
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AL_8() & (1 << bit);
}
static PN int O_btst_8_s_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_s_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_adda_32_di(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_DI_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_bgt_8(S* const s, L* const l)
{
	if(COND_GT())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_bgt_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bgt_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_andi_16_pi(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
}
static PN int O_andi_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_16_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_or_16_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_32_d_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_neg_8_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_8(*r_dst);

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = *r_dst & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_neg_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_blt_8(S* const s, L* const l)
{
	if(COND_LT())
	{
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_8(MASK_OUT_ABOVE_8(REG_IR));
		return;
	}
	USE_CYCLES(CYC_BCC_NOTAKE_B);
}
static PN int O_blt_8(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_blt_8(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_btst_32_r_d(S* const s, L* const l)
{
	FLAG_Z = DY & (1 << (DX & 0x1f));
}
static PN int O_btst_32_r_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_32_r_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_bchg_8_s_di(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_s_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_s_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_bclr_32_s_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint mask = ((uint)1 << (OPER_I_8() & 0x1f));

	FLAG_Z = *r_dst & mask;
	*r_dst &= ~mask;
}
static PN int O_bclr_32_s_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_32_s_d(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_or_16_er_pi(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_PI_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_btst_8_s_ai(S* const s, L* const l)
{
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_AI_8() & (1 << bit);
}
static PN int O_btst_8_s_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_s_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_ai_i(S* const s, L* const l)
{
	uint res = OPER_I_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_i(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_16_pi_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sub_32_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_sub_32_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_re_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_sub_8_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_sub_8_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bset_8_r_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_r_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_r_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_btst_8_r_ai(S* const s, L* const l)
{
	FLAG_Z = OPER_AY_AI_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bls_16(S* const s, L* const l)
{
	if(COND_LS())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bls_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bls_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_32_ai_d(S* const s, L* const l)
{
	uint res = DY;
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_d(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_di_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_ai(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_neg_32_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_neg_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_cmp_32_d(S* const s, L* const l)
{
	uint src = DY;
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_subi_32_di(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subi_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_32_di(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_addi_32_di(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addi_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_32_di(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_move_8_ix_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_ix(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_sub_32_er_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_di_a(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_a(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_ext_32(S* const s, L* const l)
{
	uint* r_dst = &DY;

	*r_dst = MASK_OUT_ABOVE_16(*r_dst) | (GET_MSB_16(*r_dst) ? 0xffff0000 : 0);

	FLAG_N = NFLAG_32(*r_dst);
	FLAG_Z = *r_dst;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_ext_32(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ext_32(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_asr_16_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	if(GET_MSB_16(src))
		res |= m68ki_shift_16_table[shift];

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_X = FLAG_C = src << (9-shift);
}
static PN int O_asr_16_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_asr_16_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_move_16_di_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_or_32_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_re_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_cmpa_32_i(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_i(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_st_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), 0xff);
}
static PN int O_st_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_st_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_ori_16_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY |= OPER_I_16());

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bset_8_r_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_r_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_r_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_ix_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_di(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_bcc_16(S* const s, L* const l)
{
	if(COND_CC())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bcc_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bcc_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_move_32_pd_d(S* const s, L* const l)
{
	uint res = DY;
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_d(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subi_16_di(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subi_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_16_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_16_ix_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_di(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_lsl_16_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 16)
		{
			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
			FLAG_X = FLAG_C = (src << shift) >> 8;
			FLAG_N = NFLAG_16(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return;
		}

		*r_dst &= 0xffff0000;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_16_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_16_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_sub_16_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_sub_16_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_subq_8_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_subq_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_clr_16_ai(S* const s, L* const l)
{
	m68ki_write_16(EA_AY_AI_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_add_16_er_al(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AL_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_lsr_32_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = src >> shift;

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_X = FLAG_C = src << (9-shift);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_32_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_32_s(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_roxl_8_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROL_9(src | (XFLAG_AS_1() << 8), shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	FLAG_C = FLAG_X = res;
	res = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_roxl_8_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_roxl_8_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_move_32_ai_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_or_32_er_d(S* const s, L* const l)
{
	uint res = DX |= DY;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_er_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_8_ix_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY);
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_d(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmpi_32_di(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint dst = OPER_AY_DI_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpi_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_32_ai_a(S* const s, L* const l)
{
	uint res = AY;
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_a(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_adda_32_i(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_I_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_32_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_movea_16_ix(S* const s, L* const l)
{
	AX = MAKE_INT_16(OPER_AY_IX_16());
}
static PN int O_movea_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmpi_16_ai(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint dst = OPER_AY_AI_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmpi_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_add_8_er_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subi_32_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	*r_dst = FLAG_Z;
}
static PN int O_subi_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_32_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_or_16_er_pcix(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_PCIX_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_32_er_a(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = AY;
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_add_8_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_add_8_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_clr_32_pi(S* const s, L* const l)
{
	m68ki_write_32(EA_AY_PI_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_di_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_pcix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_move_16_d_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_roxr_8_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROR_9(src | (XFLAG_AS_1() << 8), shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	FLAG_C = FLAG_X = res;
	res = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_roxr_8_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_roxr_8_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_eor_16_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY ^= MASK_OUT_ABOVE_16(DX));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_movem_16_er_pi(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_er_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movem_16_re_pd(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = AY;
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			ea -= 2;
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[15-i]));
			count++;
		}
	AY = ea;

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_re_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_re_pd(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_lsr_16_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 16)
		{
			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
			FLAG_C = FLAG_X = (src >> (shift - 1))<<8;
			FLAG_N = NFLAG_CLEAR;
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return;
		}

		*r_dst &= 0xffff0000;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_16_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_16_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_move_32_di_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_DI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_di_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_di_pcix(s, l); l->cy -= 30; SEQ(); }

AI void m68k_op_bclr_8_r_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_r_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_r_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_clr_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subq_8_ix(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subq_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_and_8_er_ai(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_AI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmpi_32_ai(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint dst = OPER_AY_AI_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpi_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_neg_16_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_neg_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_exg_32_aa(S* const s, L* const l)
{
	uint* reg_a = &AX;
	uint* reg_b = &AY;
	uint tmp = *reg_a;
	*reg_a = *reg_b;
	*reg_b = tmp;
}
static PN int O_exg_32_aa(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_exg_32_aa(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_blt_16(S* const s, L* const l)
{
	if(COND_LT())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_blt_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_blt_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_add_16_er_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_tst_8_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_8_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_clr_32_ai(S* const s, L* const l)
{
	m68ki_write_32(EA_AY_AI_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_bset_32_r_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint mask = 1 << (DX & 0x1f);

	FLAG_Z = *r_dst & mask;
	*r_dst |= mask;
}
static PN int O_bset_32_r_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_32_r_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_clr_32_d(S* const s, L* const l)
{
	DY = 0;

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_32_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_st_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), 0xff);
}
static PN int O_st_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_st_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bclr_8_s_ai(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_s_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_s_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_8_di_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_addi_8_di(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addi_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_8_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_pi_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_and_8_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_and_8_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_divu_16_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_I_16();

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_i(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 144; SEQ(); }

AI void m68k_op_bset_8_s_di(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_s_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_s_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_ror_8_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint orig_shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROR_8(src, shift);

	if(orig_shift != 0)
		USE_CYCLES(orig_shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = src << (9-orig_shift);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_8_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_8_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_adda_16_ix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_IX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_eori_8_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8(DY ^= OPER_I_8());

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_8_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_lsl_32_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 32)
		{
			*r_dst = res;
			FLAG_X = FLAG_C = (src >> (32 - shift)) << 8;
			FLAG_N = NFLAG_32(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return;
		}

		*r_dst = 0;
		FLAG_X = FLAG_C = (((shift == 32) ? src & 1 : 0))<<8;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_32_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_32_r(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_al_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_al_i(S* const s, L* const l)
{
	uint res = OPER_I_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_i(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_add_16_er_a(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(AY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_add_16_er_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_add_16_er_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_PCIX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_16_er_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_add_16_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_add_16_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_add_16_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_add_16_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_add_16_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_16_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_add_32_er_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_32_er_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_add_32_er_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_add_32_er_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_PCIX_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_add_32_er_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_32();
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_add_32_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_er_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_32_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_add_32_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_re_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_add_32_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_add_32_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_re_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_add_32_re_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_add_32_re_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_re_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_add_32_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_add_32_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_re_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_add_32_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_add_32_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_32_re_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_add_8_er_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_add_8_er_al(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AL_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_add_8_er_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_add_8_er_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_8_er_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_PCIX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_8_er_pd(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_pd(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_add_8_er_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_add_8_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_add_8_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_add_8_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_add_8_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_add_8_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_add_8_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_add_8_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_re_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_add_8_re_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_add_8_re_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_re_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_add_8_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_add_8_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_add_8_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_adda_16_a(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + MAKE_INT_16(AY));
}
static PN int O_adda_16_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_adda_16_ai(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_AI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_adda_16_al(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AL_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_adda_16_i(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_I_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_adda_16_pcix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_PCIX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_adda_16_pi(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_PI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_adda_32_a(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + AY);
}
static PN int O_adda_32_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_adda_32_ai(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_AI_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_adda_32_ix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_IX_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_adda_32_pcix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_PCIX_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_adda_32_pi(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_PI_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + src);
}
static PN int O_adda_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_adda_32_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_addi_16_ai(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addi_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_16_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_addi_16_al(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addi_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_16_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_addi_16_pi(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addi_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_16_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_addi_32_ai(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addi_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_32_ai(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_addi_32_al(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addi_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_32_al(s, l); l->cy -= 36; SEQ(); }

AI void m68k_op_addi_32_aw(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addi_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_32_aw(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_addi_32_ix(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addi_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_32_ix(s, l); l->cy -= 34; SEQ(); }

AI void m68k_op_addi_32_pi(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addi_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_32_pi(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_addi_8_ai(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addi_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_8_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_addi_8_al(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addi_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_8_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_addi_8_ix(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addi_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_8_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_addi_8_pd7(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addi_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_8_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_addi_8_pi(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addi_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addi_8_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_addq_16_a(S* const s, L* const l)
{
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst + (((REG_IR >> 9) - 1) & 7) + 1);
}
static PN int O_addq_16_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_16_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_addq_16_ai(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addq_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_addq_16_al(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addq_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_addq_16_pi(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_addq_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_addq_32_ai(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addq_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_addq_32_al(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addq_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_addq_32_aw(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addq_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_addq_32_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = *r_dst;
	uint res = src + dst;

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_addq_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_addq_32_ix(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addq_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_addq_32_pi(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = src + dst;


	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_addq_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_addq_8_ai(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addq_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_addq_8_al(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addq_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_addq_8_ix(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addq_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_addq_8_pd7(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst;

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_addq_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addq_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_addx_16_rr(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_V = VFLAG_ADD_16(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_16(res);

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
}
static PN int O_addx_16_rr(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addx_16_rr(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_addx_32_rr(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_ADD_32(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_ADD_32(src, dst, res);

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	*r_dst = res;
}
static PN int O_addx_32_rr(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addx_32_rr(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_addx_8_mm_ax7(S* const s, L* const l)
{
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = src + dst + XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_V = VFLAG_ADD_8(src, dst, res);
	FLAG_X = FLAG_C = CFLAG_8(res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_addx_8_mm_ax7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_addx_8_mm_ax7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_and_16_er_ai(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_AI_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_and_16_er_al(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AL_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_and_16_er_d(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (DY | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_and_16_er_di(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_DI_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_and_16_er_i(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_I_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_and_16_er_ix(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_IX_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_and_16_er_pcix(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_PCIX_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_and_16_er_pi(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_16(DX &= (OPER_AY_PI_16() | 0xffff0000));

	FLAG_N = NFLAG_16(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_16_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_and_16_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_and_16_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_and_16_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_and_16_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_and_16_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_and_16_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_re_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_and_16_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint res = DX & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_and_16_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_16_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_and_32_er_ai(S* const s, L* const l)
{
	FLAG_Z = DX &= OPER_AY_AI_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_32_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_er_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_and_32_er_d(S* const s, L* const l)
{
	FLAG_Z = DX &= DY;

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_32_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_er_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_and_32_er_di(S* const s, L* const l)
{
	FLAG_Z = DX &= OPER_AY_DI_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_32_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_er_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_and_32_er_i(S* const s, L* const l)
{
	FLAG_Z = DX &= OPER_I_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_32_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_er_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_and_32_er_ix(S* const s, L* const l)
{
	FLAG_Z = DX &= OPER_AY_IX_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_32_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_er_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_and_32_er_pcix(S* const s, L* const l)
{
	FLAG_Z = DX &= OPER_PCIX_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_32_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_er_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_and_32_er_pi(S* const s, L* const l)
{
	FLAG_Z = DX &= OPER_AY_PI_32();

	FLAG_N = NFLAG_32(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_32_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_er_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_and_32_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_and_32_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_re_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_and_32_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_and_32_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_re_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_and_32_re_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_and_32_re_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_re_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_and_32_re_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_and_32_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_re_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_and_32_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_and_32_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_re_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_and_32_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_32();
	uint res = DX & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_and_32_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_32_re_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_and_8_er_al(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AL_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_and_8_er_i(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_I_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_and_8_er_ix(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_IX_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_and_8_er_pcix(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_PCIX_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_and_8_er_pd(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_PD_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_pd(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_and_8_er_pi(S* const s, L* const l)
{
	FLAG_Z = MASK_OUT_ABOVE_8(DX &= (OPER_AY_PI_8() | 0xffffff00));

	FLAG_N = NFLAG_8(FLAG_Z);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_and_8_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_er_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_and_8_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_and_8_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_and_8_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_and_8_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_and_8_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_and_8_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_re_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_and_8_re_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_and_8_re_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_re_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_and_8_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint res = DX & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_and_8_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_and_8_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_andi_16_ai(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
}
static PN int O_andi_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_16_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_andi_16_al(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint res = src & m68ki_read_16(ea);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_16(ea, res);
}
static PN int O_andi_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_16_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_andi_32_ai(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_andi_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_32_ai(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_andi_32_al(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_andi_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_32_al(s, l); l->cy -= 36; SEQ(); }

AI void m68k_op_andi_32_aw(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_andi_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_32_aw(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_andi_32_di(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_andi_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_32_di(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_andi_32_ix(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_andi_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_32_ix(s, l); l->cy -= 34; SEQ(); }

AI void m68k_op_andi_32_pi(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint res = src & m68ki_read_32(ea);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_32(ea, res);
}
static PN int O_andi_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_32_pi(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_andi_8_ai(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
}
static PN int O_andi_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_8_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_andi_8_al(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
}
static PN int O_andi_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_8_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_andi_8_ix(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
}
static PN int O_andi_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_8_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_andi_8_pd7(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
}
static PN int O_andi_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_8_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_andi_8_pi(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint res = src & m68ki_read_8(ea);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;

	m68ki_write_8(ea, res);
}
static PN int O_andi_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_andi_8_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_asl_16_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 16)
		{
			*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
			FLAG_X = FLAG_C = (src << shift) >> 8;
			FLAG_N = NFLAG_16(res);
			FLAG_Z = res;
			src &= m68ki_shift_16_table[shift + 1];
			FLAG_V = (!(src == 0 || src == m68ki_shift_16_table[shift + 1]))<<7;
			return;
		}

		*r_dst &= 0xffff0000;
		FLAG_X = FLAG_C = (((shift == 16) ? src & 1 : 0))<<8;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = (!(src == 0))<<7;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_asl_16_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_asl_16_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_asl_16_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = MASK_OUT_ABOVE_16(src << shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (8-shift);
	src &= m68ki_shift_16_table[shift + 1];
	FLAG_V = (!(src == 0 || src == m68ki_shift_16_table[shift + 1]))<<7;
}
static PN int O_asl_16_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_asl_16_s(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_asl_32_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 32)
		{
			*r_dst = res;
			FLAG_X = FLAG_C = (src >> (32 - shift)) << 8;
			FLAG_N = NFLAG_32(res);
			FLAG_Z = res;
			src &= m68ki_shift_32_table[shift + 1];
			FLAG_V = (!(src == 0 || src == m68ki_shift_32_table[shift + 1]))<<7;
			return;
		}

		*r_dst = 0;
		FLAG_X = FLAG_C = (((shift == 32) ? src & 1 : 0))<<8;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = (!(src == 0))<<7;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_asl_32_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_asl_32_r(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_asl_32_s(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = (((REG_IR >> 9) - 1) & 7) + 1;
	uint src = *r_dst;
	uint res = MASK_OUT_ABOVE_32(src << shift);

	if(shift != 0)
		USE_CYCLES(shift<<CYC_SHIFT);

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> (24-shift);
	src &= m68ki_shift_32_table[shift + 1];
	FLAG_V = (!(src == 0 || src == m68ki_shift_32_table[shift + 1]))<<7;
}
static PN int O_asl_32_s(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_asl_32_s(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bchg_32_r_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint mask = 1 << (DX & 0x1f);

	FLAG_Z = *r_dst & mask;
	*r_dst ^= mask;
}
static PN int O_bchg_32_r_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_32_r_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_bchg_8_r_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_r_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_r_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bchg_8_r_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_r_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_r_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_bchg_8_r_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_r_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_r_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bchg_8_r_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_r_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_r_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_bchg_8_r_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_r_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_r_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_bchg_8_r_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_r_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_r_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bchg_8_s_ai(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_s_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_s_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bchg_8_s_al(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_s_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_s_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_bchg_8_s_ix(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_s_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_s_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_bchg_8_s_pd7(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_s_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_s_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_bchg_8_s_pi(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src ^ mask);
}
static PN int O_bchg_8_s_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bchg_8_s_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bclr_32_r_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint mask = 1 << (DX & 0x1f);

	FLAG_Z = *r_dst & mask;
	*r_dst &= ~mask;
}
static PN int O_bclr_32_r_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_32_r_d(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_bclr_8_r_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_r_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_r_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bclr_8_r_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_r_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_r_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_bclr_8_r_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_r_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_r_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_bclr_8_r_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_r_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_r_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_bclr_8_r_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_r_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_r_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bclr_8_s_al(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_s_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_s_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_bclr_8_s_ix(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_s_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_s_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_bclr_8_s_pd7(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_s_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_s_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_bclr_8_s_pi(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src & ~mask);
}
static PN int O_bclr_8_s_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bclr_8_s_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bset_32_s_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint mask = ((uint)1 << (OPER_I_8() & 0x1f));

	FLAG_Z = *r_dst & mask;
	*r_dst |= mask;
}
static PN int O_bset_32_s_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_32_s_d(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bset_8_r_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_r_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_r_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_bset_8_r_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_r_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_r_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bset_8_r_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_r_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_r_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_bset_8_r_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint mask = 1 << (DX & 7);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_r_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_r_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bset_8_s_ai(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_s_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_s_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_bset_8_s_al(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_s_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_s_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_bset_8_s_ix(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_s_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_s_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_bset_8_s_pd7(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_s_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_s_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_bset_8_s_pi(S* const s, L* const l)
{
	uint mask = 1 << (OPER_I_8() & 7);
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);

	FLAG_Z = src & mask;
	m68ki_write_8(ea, src | mask);
}
static PN int O_bset_8_s_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bset_8_s_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_btst_8_r_al(S* const s, L* const l)
{
	FLAG_Z = OPER_AL_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_btst_8_r_i(S* const s, L* const l)
{
	FLAG_Z = OPER_I_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_btst_8_r_ix(S* const s, L* const l)
{
	FLAG_Z = OPER_AY_IX_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_btst_8_r_pcix(S* const s, L* const l)
{
	FLAG_Z = OPER_PCIX_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_btst_8_r_pd(S* const s, L* const l)
{
	FLAG_Z = OPER_AY_PD_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_pd(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_btst_8_r_pi(S* const s, L* const l)
{
	FLAG_Z = OPER_AY_PI_8() & (1 << (DX & 7));
}
static PN int O_btst_8_r_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_r_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_btst_8_s_ix(S* const s, L* const l)
{
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_IX_8() & (1 << bit);
}
static PN int O_btst_8_s_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_s_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_btst_8_s_pcix(S* const s, L* const l)
{
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_PCIX_8() & (1 << bit);
}
static PN int O_btst_8_s_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_s_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_btst_8_s_pd(S* const s, L* const l)
{
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_PD_8() & (1 << bit);
}
static PN int O_btst_8_s_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_s_pd(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_btst_8_s_pi(S* const s, L* const l)
{
	uint bit = OPER_I_8() & 7;

	FLAG_Z = OPER_AY_PI_8() & (1 << bit);
}
static PN int O_btst_8_s_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_btst_8_s_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_bvc_16(S* const s, L* const l)
{
	if(COND_VC())
	{
		uint offset = OPER_I_16();
		REG_PC -= 2;
		m68ki_trace_t0();			   /* auto-disable (see m68kcpu.h) */
		m68ki_branch_16(offset);
		return;
	}
	REG_PC += 2;
	USE_CYCLES(CYC_BCC_NOTAKE_W);
}
static PN int O_bvc_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_bvc_16(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_clr_16_al(S* const s, L* const l)
{
	m68ki_write_16(EA_AL_16(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_clr_32_al(S* const s, L* const l)
{
	m68ki_write_32(EA_AL_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_32_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_clr_32_aw(S* const s, L* const l)
{
	m68ki_write_32(EA_AW_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_32_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_clr_32_ix(S* const s, L* const l)
{
	m68ki_write_32(EA_AY_IX_32(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_clr_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_clr_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_clr_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_clr_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), 0);

	FLAG_N = NFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
	FLAG_Z = ZFLAG_SET;
}
static PN int O_clr_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_clr_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_cmp_16_a(S* const s, L* const l)
{
	uint src = MASK_OUT_ABOVE_16(AY);
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_cmp_16_ai(S* const s, L* const l)
{
	uint src = OPER_AY_AI_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmp_16_i(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmp_16_ix(S* const s, L* const l)
{
	uint src = OPER_AY_IX_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_16_pcix(S* const s, L* const l)
{
	uint src = OPER_PCIX_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_16_pi(S* const s, L* const l)
{
	uint src = OPER_AY_PI_16();
	uint dst = MASK_OUT_ABOVE_16(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmp_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_16_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmp_32_a(S* const s, L* const l)
{
	uint src = AY;
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_a(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_cmp_32_ai(S* const s, L* const l)
{
	uint src = OPER_AY_AI_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_32_i(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_i(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_32_ix(S* const s, L* const l)
{
	uint src = OPER_AY_IX_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_cmp_32_pcix(S* const s, L* const l)
{
	uint src = OPER_PCIX_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_cmp_32_pi(S* const s, L* const l)
{
	uint src = OPER_AY_PI_32();
	uint dst = DX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmp_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_32_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_8_al(S* const s, L* const l)
{
	uint src = OPER_AL_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_cmp_8_i(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmp_8_ix(S* const s, L* const l)
{
	uint src = OPER_AY_IX_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_8_pcix(S* const s, L* const l)
{
	uint src = OPER_PCIX_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmp_8_pd(S* const s, L* const l)
{
	uint src = OPER_AY_PD_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_pd(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_cmp_8_pi(S* const s, L* const l)
{
	uint src = OPER_AY_PI_8();
	uint dst = MASK_OUT_ABOVE_8(DX);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmp_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmp_8_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_cmpa_16_a(S* const s, L* const l)
{
	uint src = MAKE_INT_16(AY);
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_a(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_cmpa_16_ai(S* const s, L* const l)
{
	uint src = MAKE_INT_16(OPER_AY_AI_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_ai(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_cmpa_16_al(S* const s, L* const l)
{
	uint src = MAKE_INT_16(OPER_AL_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_al(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_cmpa_16_d(S* const s, L* const l)
{
	uint src = MAKE_INT_16(DY);
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_cmpa_16_di(S* const s, L* const l)
{
	uint src = MAKE_INT_16(OPER_AY_DI_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_di(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmpa_16_i(S* const s, L* const l)
{
	uint src = MAKE_INT_16(OPER_I_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_i(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_cmpa_16_ix(S* const s, L* const l)
{
	uint src = MAKE_INT_16(OPER_AY_IX_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_ix(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_cmpa_16_pcix(S* const s, L* const l)
{
	uint src = MAKE_INT_16(OPER_PCIX_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_pcix(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_cmpa_16_pi(S* const s, L* const l)
{
	uint src = MAKE_INT_16(OPER_AY_PI_16());
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_16_pi(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_cmpa_32_a(S* const s, L* const l)
{
	uint src = AY;
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_a(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_cmpa_32_ai(S* const s, L* const l)
{
	uint src = OPER_AY_AI_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmpa_32_d(S* const s, L* const l)
{
	uint src = DY;
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_cmpa_32_di(S* const s, L* const l)
{
	uint src = OPER_AY_DI_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_cmpa_32_ix(S* const s, L* const l)
{
	uint src = OPER_AY_IX_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_cmpa_32_pcix(S* const s, L* const l)
{
	uint src = OPER_PCIX_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_cmpa_32_pi(S* const s, L* const l)
{
	uint src = OPER_AY_PI_32();
	uint dst = AX;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpa_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpa_32_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmpi_16_al(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint dst = OPER_AL_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmpi_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_cmpi_16_ix(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint dst = OPER_AY_IX_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmpi_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_16_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_cmpi_16_pi(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint dst = OPER_AY_PI_16();
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_C = CFLAG_16(res);
}
static PN int O_cmpi_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_cmpi_32_ix(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint dst = OPER_AY_IX_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpi_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_cmpi_32_pi(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint dst = OPER_AY_PI_32();
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_C = CFLAG_SUB_32(src, dst, res);
}
static PN int O_cmpi_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_cmpi_8_ix(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = OPER_AY_IX_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmpi_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_cmpi_8_pd(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = OPER_AY_PD_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmpi_8_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_8_pd(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_cmpi_8_pi(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint dst = OPER_AY_PI_8();
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_C = CFLAG_8(res);
}
static PN int O_cmpi_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_cmpi_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_dbt_16(S* const s, L* const l)
{
	REG_PC += 2;
}
static PN int O_dbt_16(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_dbt_16(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_divu_16_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_16();

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_ai(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 144; SEQ(); }

AI void m68k_op_divu_16_al(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AL_16();

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_al(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 152; SEQ(); }

AI void m68k_op_divu_16_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_DI_16();

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_di(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 148; SEQ(); }

AI void m68k_op_divu_16_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_16();

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_ix(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 150; SEQ(); }

AI void m68k_op_divu_16_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_PCIX_16();

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_pcix(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 150; SEQ(); }

AI void m68k_op_divu_16_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PI_16();

	if(src != 0)
	{
		uint quotient = *r_dst / src;
		uint remainder = *r_dst % src;

		if(quotient < 0x10000)
		{
			FLAG_Z = quotient;
			FLAG_N = NFLAG_16(quotient);
			FLAG_V = VFLAG_CLEAR;
			FLAG_C = CFLAG_CLEAR;
			*r_dst = MASK_OUT_ABOVE_32(MASK_OUT_ABOVE_16(quotient) | (remainder << 16));
			return;
		}
		FLAG_V = VFLAG_SET;
		return;
	}
	m68ki_exception_trap(EXCEPTION_ZERO_DIVIDE);
}
static PN int O_divu_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_divu_16_pi(s, l); if (unlikely(s->trap)) { s->trap = 0; TAIL leave(s, k, ram, cb, pc - 2, 0, cy); } l->cy -= 144; SEQ(); }

AI void m68k_op_eor_16_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_eor_16_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_eor_16_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_eor_16_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(DX ^ m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_eor_32_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_eor_32_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_32_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_eor_32_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_32_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_eor_32_d(S* const s, L* const l)
{
	uint res = DY ^= DX;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_32_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_eor_32_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_eor_32_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_eor_32_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_32();
	uint res = DX ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_eor_8_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_eor_8_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_eor_8_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_eor_8_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_eor_8_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_eor_8_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(DX ^ m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eor_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eor_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_eori_16_ai(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_16_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_eori_16_al(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_16_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_eori_16_d(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(DY ^= OPER_I_16());

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_eori_16_di(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_16_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_eori_16_pi(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint res = src ^ m68ki_read_16(ea);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_16_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_eori_32_ai(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_32_ai(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_eori_32_al(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_32_al(s, l); l->cy -= 36; SEQ(); }

AI void m68k_op_eori_32_aw(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_32_aw(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_eori_32_d(S* const s, L* const l)
{
	uint res = DY ^= OPER_I_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_32_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_eori_32_di(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_32_di(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_eori_32_ix(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_32_ix(s, l); l->cy -= 34; SEQ(); }

AI void m68k_op_eori_32_pi(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint res = src ^ m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_32_pi(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_eori_8_ai(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_8_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_eori_8_al(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_8_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_eori_8_ix(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_8_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_eori_8_pd7(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_8_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_eori_8_pi(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint res = src ^ m68ki_read_8(ea);

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_eori_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_eori_8_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_jmp_32_di(S* const s, L* const l)
{
	m68ki_jump(EA_AY_DI_32());
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_jmp_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jmp_32_di(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_jmp_32_ix(S* const s, L* const l)
{
	m68ki_jump(EA_AY_IX_32());
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_jmp_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jmp_32_ix(s, l); l->cy -= 14; JUMP(); }

AI void m68k_op_jmp_32_pcdi(S* const s, L* const l)
{
	m68ki_jump(EA_PCDI_32());
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	if(REG_PC == REG_PPC && GET_CYCLES() > 0)
		USE_ALL_CYCLES();
}
static PN int O_jmp_32_pcdi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jmp_32_pcdi(s, l); l->cy -= 10; JUMP(); }

AI void m68k_op_jsr_32_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
}
static PN int O_jsr_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jsr_32_di(s, l); l->cy -= 18; JUMP(); }

AI void m68k_op_jsr_32_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
}
static PN int O_jsr_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jsr_32_ix(s, l); l->cy -= 22; JUMP(); }

AI void m68k_op_jsr_32_pcix(S* const s, L* const l)
{
	uint ea = EA_PCIX_32();
	m68ki_trace_t0();				   /* auto-disable (see m68kcpu.h) */
	m68ki_push_32(REG_PC);
	m68ki_jump(ea);
}
static PN int O_jsr_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_jsr_32_pcix(s, l); l->cy -= 22; JUMP(); }

AI void m68k_op_lea_32_aw(S* const s, L* const l)
{
	AX = EA_AW_32();
}
static PN int O_lea_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lea_32_aw(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_lea_32_pcix(S* const s, L* const l)
{
	AX = EA_PCIX_32();
}
static PN int O_lea_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lea_32_pcix(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_lsl_16_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_lsl_16_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_lsl_16_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_lsl_16_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = MASK_OUT_ABOVE_16(src << 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_X = FLAG_C = src >> 7;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_lsl_8_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = MASK_OUT_ABOVE_8(src << shift);

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 8)
		{
			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
			FLAG_X = FLAG_C = src << shift;
			FLAG_N = NFLAG_8(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return;
		}

		*r_dst &= 0xffffff00;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsl_8_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsl_8_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_lsr_16_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_lsr_16_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_lsr_16_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_lsr_16_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = src >> 1;

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_CLEAR;
	FLAG_Z = res;
	FLAG_C = FLAG_X = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_lsr_32_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = *r_dst;
	uint res = src >> shift;

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift < 32)
		{
			*r_dst = res;
			FLAG_C = FLAG_X = (src >> (shift - 1))<<8;
			FLAG_N = NFLAG_CLEAR;
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return;
		}

		*r_dst = 0;
		FLAG_X = FLAG_C = ((shift == 32) ? GET_MSB_32(src)>>23 : 0);
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_32(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_32_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_32_r(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_lsr_8_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint shift = DX & 0x3f;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = src >> shift;

	if(shift != 0)
	{
		USE_CYCLES(shift<<CYC_SHIFT);

		if(shift <= 8)
		{
			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
			FLAG_X = FLAG_C = src << (9-shift);
			FLAG_N = NFLAG_CLEAR;
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return;
		}

		*r_dst &= 0xffffff00;
		FLAG_X = XFLAG_CLEAR;
		FLAG_C = CFLAG_CLEAR;
		FLAG_N = NFLAG_CLEAR;
		FLAG_Z = ZFLAG_SET;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_lsr_8_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_lsr_8_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_move_16_ai_a(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_ai_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_16_ai_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_16_ai_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_ai_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_AI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ai_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ai_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_al_a(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_a(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_al_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_move_16_al_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_16_al_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_pcix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_16_al_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();
	uint ea = EA_AL_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_al_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_al_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_16_d_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();
	uint* r_dst = &DX;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_d_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_d_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_di_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_16_di_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_DI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_di_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_di_pcix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_move_16_ix_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_ai(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_ix_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_al(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_16_ix_i(S* const s, L* const l)
{
	uint res = OPER_I_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_i(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_ix_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_ix(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_16_ix_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_pcix(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_16_ix_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_IX_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_ix_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_ix_pi(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_pd_a(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_pd_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_16_pd_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_16_pd_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_16_pd_i(S* const s, L* const l)
{
	uint res = OPER_I_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_16_pd_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_pd_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_16_pd_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_16();
	uint ea = EA_AX_PD_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pd_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pd_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_16_pi_a(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16(AY);
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_move_16_pi_al(S* const s, L* const l)
{
	uint res = OPER_AL_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_16_pi_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_16();
	uint ea = EA_AX_PI_16();

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_16_pi_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_16_pi_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_32_ai_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_32_ai_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_pcix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_32_ai_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_AI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_ai_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_ai_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_al_a(S* const s, L* const l)
{
	uint res = AY;
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_a(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_al_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_ai(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_move_32_al_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_di(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_move_32_al_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_ix(s, l); l->cy -= 34; SEQ(); }

AI void m68k_op_move_32_al_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_pcix(s, l); l->cy -= 34; SEQ(); }

AI void m68k_op_move_32_al_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();
	uint ea = EA_AL_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_al_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_al_pi(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_move_32_aw_a(S* const s, L* const l)
{
	uint res = AY;
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_a(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_32_aw_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_ai(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_32_aw_d(S* const s, L* const l)
{
	uint res = DY;
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_32_aw_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_di(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_move_32_aw_i(S* const s, L* const l)
{
	uint res = OPER_I_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_i(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_32_aw_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_ix(s, l); l->cy -= 30; SEQ(); }

AI void m68k_op_move_32_aw_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_pcix(s, l); l->cy -= 30; SEQ(); }

AI void m68k_op_move_32_aw_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();
	uint ea = EA_AW_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_aw_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_aw_pi(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_32_d_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_32_d_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_32();
	uint* r_dst = &DX;

	*r_dst = res;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_d_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_d_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_32_pd_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_pd_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_32_pd_i(S* const s, L* const l)
{
	uint res = OPER_I_32();
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_i(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_pd_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_32_pd_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_pcix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_32_pd_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();
	uint ea = EA_AX_PD_32();

	m68ki_write_16(ea+2, res & 0xFFFF );
	m68ki_write_16(ea, (res >> 16) & 0xFFFF );

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pd_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pd_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_pi_a(S* const s, L* const l)
{
	uint res = AY;
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_a(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_32_pi_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_32_pi_i(S* const s, L* const l)
{
	uint res = OPER_I_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_i(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_32_pi_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_32();
	uint ea = EA_AX_PI_32();

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_32_pi_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_32_pi_pcix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_8_ai_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_ai_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_ai_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_ai_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_pd(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_move_8_ai_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_AI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ai_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ai_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_al_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_al_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_move_8_al_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_8_al_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_8_al_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_pcix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_8_al_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_pd(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_move_8_al_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();
	uint ea = EA_AL_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_al_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_al_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_di_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_8_di_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_DI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_di_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_di_pd(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_ix_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_ai(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_ix_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_al(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_move_8_ix_i(S* const s, L* const l)
{
	uint res = OPER_I_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_i(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_ix_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_pcix(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_move_8_ix_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_pd(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_ix_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();
	uint ea = EA_AX_IX_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_ix_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_ix_pi(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_pd7_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_pd7_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_pd7_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_8_pd7_i(S* const s, L* const l)
{
	uint res = OPER_I_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_pd7_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_pd7_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_pd7_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_pd(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_move_8_pd7_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_8();
	uint ea = EA_A7_PD_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pd7_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pd7_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_pi_al(S* const s, L* const l)
{
	uint res = OPER_AL_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_move_8_pi_di(S* const s, L* const l)
{
	uint res = OPER_AY_DI_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_move_8_pi_i(S* const s, L* const l)
{
	uint res = OPER_I_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_move_8_pi_pcix(S* const s, L* const l)
{
	uint res = OPER_PCIX_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_move_8_pi_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();
	uint ea = EA_AX_PI_8();

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_move_8_pi_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_move_8_pi_pd(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_movea_16_a(S* const s, L* const l)
{
	AX = MAKE_INT_16(AY);
}
static PN int O_movea_16_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_movea_16_ai(S* const s, L* const l)
{
	AX = MAKE_INT_16(OPER_AY_AI_16());
}
static PN int O_movea_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_movea_16_al(S* const s, L* const l)
{
	AX = MAKE_INT_16(OPER_AL_16());
}
static PN int O_movea_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_movea_16_d(S* const s, L* const l)
{
	AX = MAKE_INT_16(DY);
}
static PN int O_movea_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_movea_16_di(S* const s, L* const l)
{
	AX = MAKE_INT_16(OPER_AY_DI_16());
}
static PN int O_movea_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movea_16_i(S* const s, L* const l)
{
	AX = MAKE_INT_16(OPER_I_16());
}
static PN int O_movea_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_movea_16_pcix(S* const s, L* const l)
{
	AX = MAKE_INT_16(OPER_PCIX_16());
}
static PN int O_movea_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_movea_16_pi(S* const s, L* const l)
{
	AX = MAKE_INT_16(OPER_AY_PI_16());
}
static PN int O_movea_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movea_16_pi(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_movem_16_er_ai(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_er_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movem_16_er_al(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_er_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_movem_16_er_di(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = MAKE_INT_16(MASK_OUT_ABOVE_16(m68ki_read_16(ea)));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_er_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_movem_16_re_ai(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_re_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_movem_16_re_al(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_re_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_movem_16_re_di(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_16(ea, MASK_OUT_ABOVE_16(REG_DA[i]));
			ea += 2;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_W);
}
static PN int O_movem_16_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_16_re_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movem_32_er_ai(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_er_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movem_32_er_al(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_er_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_movem_32_er_aw(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AW_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_er_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_er_aw(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_movem_32_er_di(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_er_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_movem_32_er_ix(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_IX_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			REG_DA[i] = m68ki_read_32(ea);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_er_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_movem_32_re_ai(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_AI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_re_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_movem_32_re_al(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AL_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_re_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_movem_32_re_aw(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AW_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_re_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_re_aw(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movem_32_re_di(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_DI_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_re_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_re_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_movem_32_re_ix(S* const s, L* const l)
{
	uint i = 0;
	uint register_list = OPER_I_16();
	uint ea = EA_AY_IX_32();
	uint count = 0;

	for(; i < 16; i++)
		if(register_list & (1 << i))
		{
			m68ki_write_32(ea, REG_DA[i]);
			ea += 4;
			count++;
		}

	USE_CYCLES(count<<CYC_MOVEM_L);
}
static PN int O_movem_32_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_movem_32_re_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_muls_16_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(OPER_AY_AI_16()) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_ai(s, l); l->cy -= 58; SEQ(); }

AI void m68k_op_muls_16_al(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(OPER_AL_16()) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_al(s, l); l->cy -= 66; SEQ(); }

AI void m68k_op_muls_16_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(DY) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_d(s, l); l->cy -= 54; SEQ(); }

AI void m68k_op_muls_16_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(OPER_AY_DI_16()) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_di(s, l); l->cy -= 62; SEQ(); }

AI void m68k_op_muls_16_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(OPER_I_16()) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_i(s, l); l->cy -= 58; SEQ(); }

AI void m68k_op_muls_16_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(OPER_AY_IX_16()) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_ix(s, l); l->cy -= 64; SEQ(); }

AI void m68k_op_muls_16_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(OPER_PCIX_16()) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_pcix(s, l); l->cy -= 64; SEQ(); }

AI void m68k_op_muls_16_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = MASK_OUT_ABOVE_32(MAKE_INT_16(OPER_AY_PI_16()) * MAKE_INT_16(MASK_OUT_ABOVE_16(*r_dst)));

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_muls_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_muls_16_pi(s, l); l->cy -= 58; SEQ(); }

AI void m68k_op_mulu_16_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = OPER_AY_AI_16() * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_ai(s, l); l->cy -= 58; SEQ(); }

AI void m68k_op_mulu_16_al(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = OPER_AL_16() * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_al(s, l); l->cy -= 66; SEQ(); }

AI void m68k_op_mulu_16_di(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = OPER_AY_DI_16() * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_di(s, l); l->cy -= 62; SEQ(); }

AI void m68k_op_mulu_16_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = OPER_AY_IX_16() * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_ix(s, l); l->cy -= 64; SEQ(); }

AI void m68k_op_mulu_16_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = OPER_PCIX_16() * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_pcix(s, l); l->cy -= 64; SEQ(); }

AI void m68k_op_mulu_16_pi(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint res = OPER_AY_PI_16() * MASK_OUT_ABOVE_16(*r_dst);

	*r_dst = res;

	FLAG_Z = res;
	FLAG_N = NFLAG_32(res);
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_mulu_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_mulu_16_pi(s, l); l->cy -= 58; SEQ(); }

AI void m68k_op_neg_16_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_neg_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_neg_16_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_neg_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_neg_16_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_16(res);
	FLAG_C = FLAG_X = CFLAG_16(res);
	FLAG_V = (src & res)>>8;
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_neg_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_neg_32_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_neg_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_neg_32_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_neg_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_32_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_neg_32_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_neg_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_32_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_neg_32_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_neg_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_neg_32_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_32(res);
	FLAG_C = FLAG_X = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_neg_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_neg_8_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_neg_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_neg_8_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_neg_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_neg_8_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_neg_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_neg_8_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_neg_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_neg_8_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_neg_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_neg_8_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src;

	FLAG_N = NFLAG_8(res);
	FLAG_C = FLAG_X = CFLAG_8(res);
	FLAG_V = src & res;
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_neg_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_neg_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_negx_16_ai(S* const s, L* const l)
{
	uint ea  = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
}
static PN int O_negx_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_negx_16_al(S* const s, L* const l)
{
	uint ea  = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
}
static PN int O_negx_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_negx_16_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_16(*r_dst) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (*r_dst & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
}
static PN int O_negx_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_negx_16_di(S* const s, L* const l)
{
	uint ea  = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
}
static PN int O_negx_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_negx_16_pi(S* const s, L* const l)
{
	uint ea  = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = 0 - MASK_OUT_ABOVE_16(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = (src & res)>>8;

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	m68ki_write_16(ea, res);
}
static PN int O_negx_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_negx_32_ai(S* const s, L* const l)
{
	uint ea  = EA_AY_AI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
}
static PN int O_negx_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_negx_32_al(S* const s, L* const l)
{
	uint ea  = EA_AL_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
}
static PN int O_negx_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_32_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_negx_32_aw(S* const s, L* const l)
{
	uint ea  = EA_AW_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
}
static PN int O_negx_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_32_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_negx_32_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_32(*r_dst) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(*r_dst, 0, res);
	FLAG_V = (*r_dst & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	*r_dst = res;
}
static PN int O_negx_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_32_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_negx_32_di(S* const s, L* const l)
{
	uint ea  = EA_AY_DI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
}
static PN int O_negx_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_negx_32_ix(S* const s, L* const l)
{
	uint ea  = EA_AY_IX_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
}
static PN int O_negx_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_negx_32_pi(S* const s, L* const l)
{
	uint ea  = EA_AY_PI_32();
	uint src = m68ki_read_32(ea);
	uint res = 0 - MASK_OUT_ABOVE_32(src) - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, 0, res);
	FLAG_V = (src & res)>>24;

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	m68ki_write_32(ea, res);
}
static PN int O_negx_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_negx_8_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_negx_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_negx_8_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_negx_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_negx_8_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = 0 - MASK_OUT_ABOVE_8(*r_dst) - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = *r_dst & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
}
static PN int O_negx_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_negx_8_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_negx_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_negx_8_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_negx_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_negx_8_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_negx_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_negx_8_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint src = m68ki_read_8(ea);
	uint res = 0 - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = src & res;

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_negx_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_negx_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_not_16_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_not_16_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_not_16_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = MASK_OUT_ABOVE_16(~*r_dst);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_16_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_not_16_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_not_16_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(~m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_not_32_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_not_32_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_32_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_not_32_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_32_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_not_32_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint res = *r_dst = MASK_OUT_ABOVE_32(~*r_dst);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_32_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_not_32_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_32_di(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_not_32_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_not_32_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_32();
	uint res = MASK_OUT_ABOVE_32(~m68ki_read_32(ea));

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_not_8_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_not_8_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_not_8_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_not_8_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_not_8_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_not_8_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(~m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_not_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_not_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_or_16_er_ai(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_AI_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_or_16_er_al(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AL_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_or_16_er_di(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_DI_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_di(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_or_16_er_i(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_I_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_or_16_er_ix(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_16((DX |= OPER_AY_IX_16()));

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_or_16_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_or_16_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_or_16_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(DX | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_16_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_16_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_or_32_er_ai(S* const s, L* const l)
{
	uint res = DX |= OPER_AY_AI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_er_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_or_32_er_di(S* const s, L* const l)
{
	uint res = DX |= OPER_AY_DI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_er_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_er_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_or_32_er_i(S* const s, L* const l)
{
	uint res = DX |= OPER_I_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_er_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_or_32_er_ix(S* const s, L* const l)
{
	uint res = DX |= OPER_AY_IX_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_er_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_or_32_er_pcix(S* const s, L* const l)
{
	uint res = DX |= OPER_PCIX_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_er_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_or_32_er_pi(S* const s, L* const l)
{
	uint res = DX |= OPER_AY_PI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_er_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_er_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_or_32_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_re_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_or_32_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_re_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_or_32_re_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_re_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_re_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_or_32_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_re_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_or_32_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_32();
	uint res = DX | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_32_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_32_re_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_or_8_er_ai(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_AI_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_or_8_er_al(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AL_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_or_8_er_i(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_I_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_or_8_er_pcix(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_PCIX_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_or_8_er_pd(S* const s, L* const l)
{
	uint res = MASK_OUT_ABOVE_8((DX |= OPER_AY_PD_8()));

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_er_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_er_pd(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_or_8_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_or_8_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_or_8_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_re_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_or_8_re_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_re_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_re_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_or_8_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(DX | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_or_8_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_or_8_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_ori_16_ai(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_16_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_ori_16_al(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_16_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_ori_16_di(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_DI_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_16_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_ori_16_pi(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint res = MASK_OUT_ABOVE_16(src | m68ki_read_16(ea));

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_16_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_ori_32_ai(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_32_ai(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_ori_32_al(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_32_al(s, l); l->cy -= 36; SEQ(); }

AI void m68k_op_ori_32_aw(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_32_aw(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_ori_32_d(S* const s, L* const l)
{
	uint res = DY |= OPER_I_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_32_d(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_ori_32_di(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_DI_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_32_di(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_ori_32_ix(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_32_ix(s, l); l->cy -= 34; SEQ(); }

AI void m68k_op_ori_32_pi(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint res = src | m68ki_read_32(ea);

	m68ki_write_32(ea, res);

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_32_pi(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_ori_8_ai(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_8_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_ori_8_al(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_8_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_ori_8_ix(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_8_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_ori_8_pd7(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_8_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_ori_8_pi(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint res = MASK_OUT_ABOVE_8(src | m68ki_read_8(ea));

	m68ki_write_8(ea, res);

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_C = CFLAG_CLEAR;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ori_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ori_8_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_pea_32_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();

	m68ki_push_32(ea);
}
static PN int O_pea_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_pea_32_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_pea_32_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();

	m68ki_push_32(ea);
}
static PN int O_pea_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_pea_32_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_pea_32_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();

	m68ki_push_32(ea);
}
static PN int O_pea_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_pea_32_aw(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_pea_32_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_32();

	m68ki_push_32(ea);
}
static PN int O_pea_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_pea_32_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_pea_32_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();

	m68ki_push_32(ea);
}
static PN int O_pea_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_pea_32_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_pea_32_pcdi(S* const s, L* const l)
{
	uint ea = EA_PCDI_32();

	m68ki_push_32(ea);
}
static PN int O_pea_32_pcdi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_pea_32_pcdi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_pea_32_pcix(S* const s, L* const l)
{
	uint ea = EA_PCIX_32();

	m68ki_push_32(ea);
}
static PN int O_pea_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_pea_32_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_rol_8_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROL_8(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		if(shift != 0)
		{
			*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
			FLAG_C = src << shift;
			FLAG_N = NFLAG_8(res);
			FLAG_Z = res;
			FLAG_V = VFLAG_CLEAR;
			return;
		}
		FLAG_C = (src & 1)<<8;
		FLAG_N = NFLAG_8(src);
		FLAG_Z = src;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_rol_8_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_rol_8_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_ror_16_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_ror_16_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_ror_16_di(S* const s, L* const l)
{
	uint ea = EA_AY_DI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_ror_16_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint src = m68ki_read_16(ea);
	uint res = ROR_16(src, 1);

	m68ki_write_16(ea, res);

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_C = src << 8;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_ror_16_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 15;
	uint src = MASK_OUT_ABOVE_16(*r_dst);
	uint res = ROR_16(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
		FLAG_C = (src >> ((shift - 1) & 15)) << 8;
		FLAG_N = NFLAG_16(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_16(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_16_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_16_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_ror_8_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;
	uint shift = orig_shift & 7;
	uint src = MASK_OUT_ABOVE_8(*r_dst);
	uint res = ROR_8(src, shift);

	if(orig_shift != 0)
	{
		USE_CYCLES(orig_shift<<CYC_SHIFT);

		*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
		FLAG_C = src << (8-((shift-1)&7));
		FLAG_N = NFLAG_8(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = CFLAG_CLEAR;
	FLAG_N = NFLAG_8(src);
	FLAG_Z = src;
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_ror_8_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_ror_8_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_roxl_8_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;


	if(orig_shift != 0)
	{
		uint shift = orig_shift % 9;
		uint src   = MASK_OUT_ABOVE_8(*r_dst);
		uint res   = ROL_9(src | (XFLAG_AS_1() << 8), shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res;
		res = MASK_OUT_ABOVE_8(res);

		*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
		FLAG_N = NFLAG_8(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_8(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_8(*r_dst);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_roxl_8_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_roxl_8_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_roxr_8_r(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint orig_shift = DX & 0x3f;

	if(orig_shift != 0)
	{
		uint shift = orig_shift % 9;
		uint src   = MASK_OUT_ABOVE_8(*r_dst);
		uint res   = ROR_9(src | (XFLAG_AS_1() << 8), shift);

		USE_CYCLES(orig_shift<<CYC_SHIFT);

		FLAG_C = FLAG_X = res;
		res = MASK_OUT_ABOVE_8(res);

		*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
		FLAG_N = NFLAG_8(res);
		FLAG_Z = res;
		FLAG_V = VFLAG_CLEAR;
		return;
	}

	FLAG_C = FLAG_X;
	FLAG_N = NFLAG_8(*r_dst);
	FLAG_Z = MASK_OUT_ABOVE_8(*r_dst);
	FLAG_V = VFLAG_CLEAR;
}
static PN int O_roxr_8_r(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_roxr_8_r(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_scc_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_CC() ? 0xff : 0);
}
static PN int O_scc_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scc_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_scc_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_CC() ? 0xff : 0);
}
static PN int O_scc_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scc_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_scc_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_CC() ? 0xff : 0);
}
static PN int O_scc_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scc_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_scc_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_CC() ? 0xff : 0);
}
static PN int O_scc_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scc_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_scc_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_CC() ? 0xff : 0);
}
static PN int O_scc_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scc_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_scc_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_CC() ? 0xff : 0);
}
static PN int O_scc_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scc_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_scs_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_CS() ? 0xff : 0);
}
static PN int O_scs_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scs_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_scs_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_CS() ? 0xff : 0);
}
static PN int O_scs_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scs_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_scs_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_CS() ? 0xff : 0);
}
static PN int O_scs_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scs_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_scs_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_CS() ? 0xff : 0);
}
static PN int O_scs_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scs_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_scs_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_CS() ? 0xff : 0);
}
static PN int O_scs_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scs_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_scs_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_CS() ? 0xff : 0);
}
static PN int O_scs_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_scs_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_seq_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_EQ() ? 0xff : 0);
}
static PN int O_seq_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_seq_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_seq_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_EQ() ? 0xff : 0);
}
static PN int O_seq_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_seq_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_seq_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_EQ() ? 0xff : 0);
}
static PN int O_seq_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_seq_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_seq_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_EQ() ? 0xff : 0);
}
static PN int O_seq_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_seq_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_seq_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_EQ() ? 0xff : 0);
}
static PN int O_seq_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_seq_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_seq_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_EQ() ? 0xff : 0);
}
static PN int O_seq_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_seq_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sf_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), 0);
}
static PN int O_sf_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sf_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sf_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), 0);
}
static PN int O_sf_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sf_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sf_8_d(S* const s, L* const l)
{
	DY &= 0xffffff00;
}
static PN int O_sf_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sf_8_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_sf_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), 0);
}
static PN int O_sf_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sf_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sf_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), 0);
}
static PN int O_sf_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sf_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_sf_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), 0);
}
static PN int O_sf_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sf_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sf_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), 0);
}
static PN int O_sf_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sf_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sge_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_GE() ? 0xff : 0);
}
static PN int O_sge_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sge_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sge_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_GE() ? 0xff : 0);
}
static PN int O_sge_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sge_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sge_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_GE() ? 0xff : 0);
}
static PN int O_sge_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sge_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sge_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_GE() ? 0xff : 0);
}
static PN int O_sge_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sge_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_sge_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_GE() ? 0xff : 0);
}
static PN int O_sge_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sge_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sge_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_GE() ? 0xff : 0);
}
static PN int O_sge_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sge_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sgt_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_GT() ? 0xff : 0);
}
static PN int O_sgt_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sgt_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sgt_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_GT() ? 0xff : 0);
}
static PN int O_sgt_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sgt_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sgt_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_GT() ? 0xff : 0);
}
static PN int O_sgt_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sgt_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sgt_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_GT() ? 0xff : 0);
}
static PN int O_sgt_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sgt_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_sgt_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_GT() ? 0xff : 0);
}
static PN int O_sgt_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sgt_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sgt_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_GT() ? 0xff : 0);
}
static PN int O_sgt_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sgt_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_shi_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_HI() ? 0xff : 0);
}
static PN int O_shi_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_shi_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_shi_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_HI() ? 0xff : 0);
}
static PN int O_shi_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_shi_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_shi_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_HI() ? 0xff : 0);
}
static PN int O_shi_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_shi_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_shi_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_HI() ? 0xff : 0);
}
static PN int O_shi_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_shi_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_shi_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_HI() ? 0xff : 0);
}
static PN int O_shi_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_shi_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_shi_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_HI() ? 0xff : 0);
}
static PN int O_shi_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_shi_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sle_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_LE() ? 0xff : 0);
}
static PN int O_sle_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sle_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sle_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_LE() ? 0xff : 0);
}
static PN int O_sle_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sle_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sle_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_LE() ? 0xff : 0);
}
static PN int O_sle_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sle_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sle_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_LE() ? 0xff : 0);
}
static PN int O_sle_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sle_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_sle_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_LE() ? 0xff : 0);
}
static PN int O_sle_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sle_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sle_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_LE() ? 0xff : 0);
}
static PN int O_sle_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sle_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sls_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_LS() ? 0xff : 0);
}
static PN int O_sls_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sls_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sls_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_LS() ? 0xff : 0);
}
static PN int O_sls_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sls_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sls_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_LS() ? 0xff : 0);
}
static PN int O_sls_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sls_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sls_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_LS() ? 0xff : 0);
}
static PN int O_sls_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sls_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_sls_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_LS() ? 0xff : 0);
}
static PN int O_sls_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sls_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sls_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_LS() ? 0xff : 0);
}
static PN int O_sls_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sls_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_slt_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_LT() ? 0xff : 0);
}
static PN int O_slt_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_slt_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_slt_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_LT() ? 0xff : 0);
}
static PN int O_slt_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_slt_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_slt_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_LT() ? 0xff : 0);
}
static PN int O_slt_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_slt_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_slt_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_LT() ? 0xff : 0);
}
static PN int O_slt_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_slt_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_slt_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_LT() ? 0xff : 0);
}
static PN int O_slt_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_slt_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_slt_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_LT() ? 0xff : 0);
}
static PN int O_slt_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_slt_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_smi_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_MI() ? 0xff : 0);
}
static PN int O_smi_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_smi_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_smi_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_MI() ? 0xff : 0);
}
static PN int O_smi_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_smi_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_smi_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_MI() ? 0xff : 0);
}
static PN int O_smi_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_smi_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_smi_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_MI() ? 0xff : 0);
}
static PN int O_smi_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_smi_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_smi_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_MI() ? 0xff : 0);
}
static PN int O_smi_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_smi_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_smi_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_MI() ? 0xff : 0);
}
static PN int O_smi_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_smi_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sne_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_NE() ? 0xff : 0);
}
static PN int O_sne_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sne_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sne_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_NE() ? 0xff : 0);
}
static PN int O_sne_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sne_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sne_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_NE() ? 0xff : 0);
}
static PN int O_sne_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sne_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sne_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_NE() ? 0xff : 0);
}
static PN int O_sne_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sne_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_sne_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_NE() ? 0xff : 0);
}
static PN int O_sne_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sne_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sne_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_NE() ? 0xff : 0);
}
static PN int O_sne_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sne_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_spl_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_PL() ? 0xff : 0);
}
static PN int O_spl_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_spl_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_spl_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_PL() ? 0xff : 0);
}
static PN int O_spl_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_spl_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_spl_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_PL() ? 0xff : 0);
}
static PN int O_spl_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_spl_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_spl_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_PL() ? 0xff : 0);
}
static PN int O_spl_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_spl_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_spl_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_PL() ? 0xff : 0);
}
static PN int O_spl_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_spl_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_spl_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_PL() ? 0xff : 0);
}
static PN int O_spl_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_spl_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_st_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), 0xff);
}
static PN int O_st_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_st_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_st_8_d(S* const s, L* const l)
{
	DY |= 0xff;
}
static PN int O_st_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_st_8_d(s, l); l->cy -= 6; SEQ(); }

AI void m68k_op_st_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), 0xff);
}
static PN int O_st_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_st_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_st_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), 0xff);
}
static PN int O_st_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_st_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_st_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), 0xff);
}
static PN int O_st_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_st_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sub_16_er_a(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(AY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_a(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_sub_16_er_al(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AL_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sub_16_er_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_I_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_sub_16_er_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sub_16_er_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_PCIX_16();
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | FLAG_Z;
}
static PN int O_sub_16_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sub_16_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_sub_16_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sub_16_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_sub_16_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sub_16_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_16();
	uint src = MASK_OUT_ABOVE_16(DX);
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_sub_16_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_16_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sub_32_er_a(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = AY;
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_sub_32_er_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sub_32_er_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_I_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sub_32_er_ix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_IX_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sub_32_er_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_PCIX_32();
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);

	*r_dst = FLAG_Z;
}
static PN int O_sub_32_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_er_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sub_32_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_sub_32_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_re_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sub_32_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_sub_32_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_re_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_sub_32_re_aw(S* const s, L* const l)
{
	uint ea = EA_AW_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_sub_32_re_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_re_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_sub_32_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_sub_32_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_re_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_sub_32_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_32();
	uint src = DX;
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_sub_32_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_32_re_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sub_8_er_ai(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_AI_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_ai(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_sub_8_er_al(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AL_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_al(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_sub_8_er_d(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_d(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_sub_8_er_i(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_i(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_sub_8_er_pcix(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_PCIX_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_pcix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sub_8_er_pd(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = OPER_AY_PD_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_sub_8_er_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_er_pd(s, l); l->cy -= 10; SEQ(); }

AI void m68k_op_sub_8_re_ai(S* const s, L* const l)
{
	uint ea = EA_AY_AI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_sub_8_re_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_re_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_sub_8_re_al(S* const s, L* const l)
{
	uint ea = EA_AL_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_sub_8_re_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_re_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_sub_8_re_ix(S* const s, L* const l)
{
	uint ea = EA_AY_IX_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_sub_8_re_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_re_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_sub_8_re_pd7(S* const s, L* const l)
{
	uint ea = EA_A7_PD_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_sub_8_re_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_re_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_sub_8_re_pi(S* const s, L* const l)
{
	uint ea = EA_AY_PI_8();
	uint src = MASK_OUT_ABOVE_8(DX);
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_sub_8_re_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_sub_8_re_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_suba_16_a(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - MAKE_INT_16(AY));
}
static PN int O_suba_16_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_suba_16_ai(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_AI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_suba_16_al(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AL_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_suba_16_d(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - MAKE_INT_16(DY));
}
static PN int O_suba_16_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_suba_16_di(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_DI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_16_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_suba_16_i(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_I_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_16_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_i(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_suba_16_ix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_IX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_suba_16_pcix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_PCIX_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_16_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_pcix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_suba_16_pi(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = MAKE_INT_16(OPER_AY_PI_16());

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_suba_32_a(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - AY);
}
static PN int O_suba_32_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_suba_32_ai(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_AI_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_ai(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_suba_32_d(S* const s, L* const l)
{
	uint* r_dst = &AX;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - DY);
}
static PN int O_suba_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_suba_32_di(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_DI_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_32_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_di(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_suba_32_i(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_I_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_32_i(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_i(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_suba_32_ix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_IX_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_ix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_suba_32_pcix(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_PCIX_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_32_pcix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_pcix(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_suba_32_pi(S* const s, L* const l)
{
	uint* r_dst = &AX;
	uint src = OPER_AY_PI_32();

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - src);
}
static PN int O_suba_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_suba_32_pi(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_subi_16_ai(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subi_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_16_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_subi_16_al(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subi_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_16_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_subi_16_pi(S* const s, L* const l)
{
	uint src = OPER_I_16();
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subi_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_16_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_subi_32_ai(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subi_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_32_ai(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_subi_32_al(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subi_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_32_al(s, l); l->cy -= 36; SEQ(); }

AI void m68k_op_subi_32_aw(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subi_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_32_aw(s, l); l->cy -= 32; SEQ(); }

AI void m68k_op_subi_32_ix(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subi_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_32_ix(s, l); l->cy -= 34; SEQ(); }

AI void m68k_op_subi_32_pi(S* const s, L* const l)
{
	uint src = OPER_I_32();
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subi_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_32_pi(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_subi_8_ai(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subi_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_8_ai(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_subi_8_al(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subi_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_8_al(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_subi_8_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = OPER_I_8();
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | FLAG_Z;
}
static PN int O_subi_8_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_8_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_subi_8_di(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_DI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subi_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_8_di(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_subi_8_ix(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_IX_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subi_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_8_ix(s, l); l->cy -= 22; SEQ(); }

AI void m68k_op_subi_8_pd7(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subi_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_8_pd7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_subi_8_pi(S* const s, L* const l)
{
	uint src = OPER_I_8();
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subi_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subi_8_pi(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_subq_16_a(S* const s, L* const l)
{
	uint* r_dst = &AY;

	*r_dst = MASK_OUT_ABOVE_32(*r_dst - ((((REG_IR >> 9) - 1) & 7) + 1));
}
static PN int O_subq_16_a(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_16_a(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_subq_16_ai(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subq_16_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_16_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subq_16_al(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subq_16_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_16_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_subq_16_pi(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_16();
	uint dst = m68ki_read_16(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_16(res);
	FLAG_Z = MASK_OUT_ABOVE_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	m68ki_write_16(ea, FLAG_Z);
}
static PN int O_subq_16_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_16_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subq_32_ai(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subq_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_ai(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_subq_32_al(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subq_32_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_al(s, l); l->cy -= 28; SEQ(); }

AI void m68k_op_subq_32_aw(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AW_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subq_32_aw(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_aw(s, l); l->cy -= 24; SEQ(); }

AI void m68k_op_subq_32_d(S* const s, L* const l)
{
	uint* r_dst = &DY;
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint dst = *r_dst;
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	*r_dst = FLAG_Z;
}
static PN int O_subq_32_d(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_d(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_subq_32_ix(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_IX_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subq_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_ix(s, l); l->cy -= 26; SEQ(); }

AI void m68k_op_subq_32_pi(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_32();
	uint dst = m68ki_read_32(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_32(res);
	FLAG_Z = MASK_OUT_ABOVE_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	m68ki_write_32(ea, FLAG_Z);
}
static PN int O_subq_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_32_pi(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_subq_8_ai(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_AI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subq_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subq_8_al(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AL_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subq_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_subq_8_pd7(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subq_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_subq_8_pi(S* const s, L* const l)
{
	uint src = (((REG_IR >> 9) - 1) & 7) + 1;
	uint ea = EA_AY_PI_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src;

	FLAG_N = NFLAG_8(res);
	FLAG_Z = MASK_OUT_ABOVE_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	m68ki_write_8(ea, FLAG_Z);
}
static PN int O_subq_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subq_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_subx_16_rr(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_16(DY);
	uint dst = MASK_OUT_ABOVE_16(*r_dst);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_16(res);
	FLAG_X = FLAG_C = CFLAG_16(res);
	FLAG_V = VFLAG_SUB_16(src, dst, res);

	res = MASK_OUT_ABOVE_16(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_16(*r_dst) | res;
}
static PN int O_subx_16_rr(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subx_16_rr(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_subx_32_rr(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = DY;
	uint dst = *r_dst;
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_32(res);
	FLAG_X = FLAG_C = CFLAG_SUB_32(src, dst, res);
	FLAG_V = VFLAG_SUB_32(src, dst, res);

	res = MASK_OUT_ABOVE_32(res);
	FLAG_Z |= res;

	*r_dst = res;
}
static PN int O_subx_32_rr(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subx_32_rr(s, l); l->cy -= 8; SEQ(); }

AI void m68k_op_subx_8_mm_ax7(S* const s, L* const l)
{
	uint src = OPER_AY_PD_8();
	uint ea  = EA_A7_PD_8();
	uint dst = m68ki_read_8(ea);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	m68ki_write_8(ea, res);
}
static PN int O_subx_8_mm_ax7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subx_8_mm_ax7(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_subx_8_rr(S* const s, L* const l)
{
	uint* r_dst = &DX;
	uint src = MASK_OUT_ABOVE_8(DY);
	uint dst = MASK_OUT_ABOVE_8(*r_dst);
	uint res = dst - src - XFLAG_AS_1();

	FLAG_N = NFLAG_8(res);
	FLAG_X = FLAG_C = CFLAG_8(res);
	FLAG_V = VFLAG_SUB_8(src, dst, res);

	res = MASK_OUT_ABOVE_8(res);
	FLAG_Z |= res;

	*r_dst = MASK_OUT_BELOW_8(*r_dst) | res;
}
static PN int O_subx_8_rr(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_subx_8_rr(s, l); l->cy -= 4; SEQ(); }

AI void m68k_op_svc_8_ai(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_AI_8(), COND_VC() ? 0xff : 0);
}
static PN int O_svc_8_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_svc_8_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_svc_8_al(S* const s, L* const l)
{
	m68ki_write_8(EA_AL_8(), COND_VC() ? 0xff : 0);
}
static PN int O_svc_8_al(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_svc_8_al(s, l); l->cy -= 20; SEQ(); }

AI void m68k_op_svc_8_di(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_DI_8(), COND_VC() ? 0xff : 0);
}
static PN int O_svc_8_di(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_svc_8_di(s, l); l->cy -= 16; SEQ(); }

AI void m68k_op_svc_8_ix(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_IX_8(), COND_VC() ? 0xff : 0);
}
static PN int O_svc_8_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_svc_8_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_svc_8_pd7(S* const s, L* const l)
{
	m68ki_write_8(EA_A7_PD_8(), COND_VC() ? 0xff : 0);
}
static PN int O_svc_8_pd7(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_svc_8_pd7(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_svc_8_pi(S* const s, L* const l)
{
	m68ki_write_8(EA_AY_PI_8(), COND_VC() ? 0xff : 0);
}
static PN int O_svc_8_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_svc_8_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_tst_16_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_16();

	FLAG_N = NFLAG_16(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_16_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_16_ix(s, l); l->cy -= 14; SEQ(); }

AI void m68k_op_tst_32_ai(S* const s, L* const l)
{
	uint res = OPER_AY_AI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_32_ai(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_32_ai(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_tst_32_ix(S* const s, L* const l)
{
	uint res = OPER_AY_IX_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_32_ix(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_32_ix(s, l); l->cy -= 18; SEQ(); }

AI void m68k_op_tst_32_pi(S* const s, L* const l)
{
	uint res = OPER_AY_PI_32();

	FLAG_N = NFLAG_32(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_32_pi(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_32_pi(s, l); l->cy -= 12; SEQ(); }

AI void m68k_op_tst_8_pd(S* const s, L* const l)
{
	uint res = OPER_AY_PD_8();

	FLAG_N = NFLAG_8(res);
	FLAG_Z = res;
	FLAG_V = VFLAG_CLEAR;
	FLAG_C = CFLAG_CLEAR;
}
static PN int O_tst_8_pd(S* s, m68ki_cpu_core* k, unsigned char* ram, const unsigned char* cb, uint pc, uint ir, int cy) { L L_ = { k, ram, cb, pc, ir, cy, pc - 2 }, *const l = &L_; m68k_op_tst_8_pd(s, l); l->cy -= 10; SEQ(); }

#undef F
static const op_t F[] = { O_old, O_beq_8, O_dbf_16, O_move_16_d_pi, O_move_16_di_d, O_move_16_d_di, O_addi_16_d, O_move_16_d_d, O_rts_32, O_moveq_32, O_move_16_pi_d, O_add_16_er_d, O_move_16_ai_pi, O_bcc_8, O_move_8_d_di, O_cmpi_16_d, O_beq_16, O_tst_8_di, O_btst_8_s_di, O_bne_8, O_bhi_8, O_add_16_er_ai, O_bpl_8, O_add_8_er_d, O_addq_16_di, O_lea_32_di, O_move_16_di_di, O_move_16_ai_d, O_move_8_d_pi, O_move_16_ai_i, O_addq_32_a, O_swap_32, O_move_32_pi_d, O_addi_16_di, O_bne_16, O_add_16_re_pi, O_bcs_8, O_move_8_pi_pi, O_move_16_di_pi, O_bsr_16, O_lsl_16_s, O_bra_8, O_movea_32_d, O_move_16_ai_di, O_andi_16_d, O_cmpi_16_di, O_andi_8_d, O_cmp_16_di, O_nop, O_move_8_di_d, O_subq_16_d, O_movea_32_di, O_bra_16, O_jmp_32_ai, O_clr_16_d, O_add_16_er_di, O_move_32_d_a, O_bmi_16, O_adda_16_d, O_move_8_d_ai, O_movea_32_pcix, O_addq_16_d, O_neg_16_d, O_move_16_d_i, O_bmi_8, O_sub_16_er_di, O_cmp_8_di, O_clr_8_di, O_move_8_d_d, O_sub_16_er_d, O_tst_16_di, O_move_8_d_pd, O_clr_16_di, O_lea_32_al, O_move_32_di_d, O_or_16_er_d, O_cmpi_8_di, O_add_16_re_di, O_subq_16_di, O_move_16_ix_d, O_add_32_er_d, O_jsr_32_pcdi, O_lsr_16_s, O_clr_8_d, O_move_8_pd7_d, O_jsr_32_al, O_move_8_di_pi, O_lea_32_pcdi, O_cmp_16_d, O_move_32_al_d, O_and_8_er_d, O_sub_8_er_di, O_bgt_16, O_ori_8_d, O_sub_8_er_pi, O_bls_8, O_jsr_32_ai, O_move_8_di_di, O_movea_32_ix, O_addi_32_d, O_ble_16, O_move_32_d_di, O_move_16_pi_i, O_move_32_d_i, O_movea_32_ai, O_move_32_d_pi, O_subq_8_di, O_addq_8_pi, O_rol_8_s, O_ext_16, O_move_32_pd_a, O_movea_32_pi, O_move_32_d_d, O_ori_8_di, O_eor_8_d, O_mulu_16_d, O_andi_8_di, O_tst_16_d, O_or_8_er_d, O_move_32_di_pi, O_move_32_pi_pi, O_movea_32_a, O_cmpi_32_d, O_jmp_32_al, O_bpl_16, O_move_32_di_di, O_btst_32_s_d, O_cmpi_8_d, O_move_8_di_ai, O_tst_16_ai, O_move_8_d_al, O_move_16_d_a, O_move_16_d_ai, O_bvc_8, O_jmp_32_pcix, O_move_16_di_i, O_neg_32_d, O_addq_8_d, O_subi_16_d, O_move_16_pd_d, O_move_16_di_ai, O_sub_16_er_ai, O_move_16_al_d, O_and_8_er_di, O_not_8_d, O_cmp_16_al, O_btst_8_r_di, O_jsr_32_aw, O_cmp_8_d, O_move_16_d_ix, O_bge_8, O_sub_16_er_pi, O_move_16_pi_di, O_move_16_pi_pi, O_move_8_al_d, O_move_32_di_a, O_bclr_8_s_di, O_cmpi_8_ai, O_lsl_8_s, O_tst_32_d, O_add_32_re_di, O_tst_8_al, O_or_8_er_di, O_tst_8_d, O_move_8_d_i, O_bcs_16, O_move_32_di_i, O_clr_32_di, O_sub_32_er_d, O_lea_32_ix, O_movea_32_i, O_move_16_pi_ix, O_tst_32_di, O_bge_16, O_tst_8_ix, O_addq_8_di, O_bhi_16, O_move_16_ix_a, O_add_32_er_di, O_tst_8_ai, O_move_8_di_i, O_addx_8_rr, O_move_8_al_i, O_lea_32_ai, O_cmpi_8_al, O_movem_32_er_pi, O_movem_32_re_pd, O_andi_32_d, O_subq_32_a, O_move_32_pi_ai, O_move_32_pi_ix, O_or_8_re_di, O_move_8_ai_di, O_move_16_al_i, O_exg_32_dd, O_adda_16_di, O_move_32_di_ix, O_mulu_16_i, O_move_8_ai_d, O_cmp_32_di, O_eori_8_di, O_addq_32_di, O_move_8_d_pcix, O_bsr_8, O_move_8_ai_i, O_move_32_ai_ai, O_tst_16_al, O_tst_16_pi, O_sub_32_er_pi, O_sub_8_er_ix, O_subq_32_di, O_ror_16_s, O_or_8_er_ix, O_cmp_8_ai, O_move_8_ai_ai, O_move_8_pi_ai, O_andi_16_di, O_addi_8_d, O_or_8_er_pi, O_adda_32_d, O_move_8_pi_d, O_clr_16_pi, O_asr_32_s, O_exg_32_da, O_ble_8, O_move_8_d_ix, O_lsr_8_s, O_jmp_32_aw, O_lsl_32_s, O_bchg_32_s_d, O_divu_16_d, O_move_16_al_di, O_btst_8_s_al, O_adda_32_di, O_bgt_8, O_andi_16_pi, O_or_16_re_di, O_move_32_d_ai, O_neg_8_d, O_blt_8, O_btst_32_r_d, O_bchg_8_s_di, O_bclr_32_s_d, O_or_16_er_pi, O_btst_8_s_ai, O_move_32_ai_i, O_move_16_pi_ai, O_sub_32_re_di, O_sub_8_re_di, O_bset_8_r_ai, O_btst_8_r_ai, O_bls_16, O_move_32_ai_d, O_move_32_di_ai, O_neg_32_di, O_cmp_32_d, O_subi_32_di, O_addi_32_di, O_move_8_ix_ix, O_sub_32_er_di, O_move_16_di_a, O_ext_32, O_asr_16_s, O_move_16_di_ix, O_or_32_re_di, O_cmpa_32_i, O_st_8_ai, O_ori_16_d, O_bset_8_r_ix, O_move_8_ix_di, O_bcc_16, O_move_32_pd_d, O_subi_16_di, O_move_16_ix_di, O_lsl_16_r, O_sub_16_re_di, O_subq_8_d, O_clr_16_ai, O_add_16_er_al, O_lsr_32_s, O_roxl_8_s, O_move_32_ai_di, O_or_32_er_d, O_move_8_ix_d, O_cmpi_32_di, O_move_32_ai_a, O_adda_32_i, O_movea_16_ix, O_cmpi_16_ai, O_add_8_er_di, O_subi_32_d, O_or_16_er_pcix, O_add_32_er_a, O_add_8_re_di, O_clr_32_pi, O_move_8_di_pcix, O_move_16_d_pcix, O_roxr_8_s, O_eor_16_d, O_movem_16_er_pi, O_movem_16_re_pd, O_lsr_16_r, O_move_32_di_pcix, O_bclr_8_r_di, O_clr_8_ai, O_subq_8_ix, O_and_8_er_ai, O_cmpi_32_ai, O_neg_16_di, O_exg_32_aa, O_blt_16, O_add_16_er_ix, O_tst_8_pi, O_clr_32_ai, O_bset_32_r_d, O_clr_32_d, O_st_8_di, O_bclr_8_s_ai, O_move_8_di_ix, O_addi_8_di, O_move_8_pi_ix, O_and_8_re_di, O_divu_16_i, O_bset_8_s_di, O_ror_8_s, O_adda_16_ix, O_eori_8_d, O_lsl_32_r, O_move_16_al_ai, O_move_32_al_i, O_add_16_er_a, O_add_16_er_i, O_add_16_er_pcix, O_add_16_er_pi, O_add_16_re_ai, O_add_16_re_al, O_add_32_er_ai, O_add_32_er_i, O_add_32_er_ix, O_add_32_er_pcix, O_add_32_er_pi, O_add_32_re_ai, O_add_32_re_al, O_add_32_re_aw, O_add_32_re_ix, O_add_32_re_pi, O_add_8_er_ai, O_add_8_er_al, O_add_8_er_i, O_add_8_er_ix, O_add_8_er_pcix, O_add_8_er_pd, O_add_8_er_pi, O_add_8_re_ai, O_add_8_re_al, O_add_8_re_ix, O_add_8_re_pd7, O_add_8_re_pi, O_adda_16_a, O_adda_16_ai, O_adda_16_al, O_adda_16_i, O_adda_16_pcix, O_adda_16_pi, O_adda_32_a, O_adda_32_ai, O_adda_32_ix, O_adda_32_pcix, O_adda_32_pi, O_addi_16_ai, O_addi_16_al, O_addi_16_pi, O_addi_32_ai, O_addi_32_al, O_addi_32_aw, O_addi_32_ix, O_addi_32_pi, O_addi_8_ai, O_addi_8_al, O_addi_8_ix, O_addi_8_pd7, O_addi_8_pi, O_addq_16_a, O_addq_16_ai, O_addq_16_al, O_addq_16_pi, O_addq_32_ai, O_addq_32_al, O_addq_32_aw, O_addq_32_d, O_addq_32_ix, O_addq_32_pi, O_addq_8_ai, O_addq_8_al, O_addq_8_ix, O_addq_8_pd7, O_addx_16_rr, O_addx_32_rr, O_addx_8_mm_ax7, O_and_16_er_ai, O_and_16_er_al, O_and_16_er_d, O_and_16_er_di, O_and_16_er_i, O_and_16_er_ix, O_and_16_er_pcix, O_and_16_er_pi, O_and_16_re_ai, O_and_16_re_al, O_and_16_re_di, O_and_16_re_pi, O_and_32_er_ai, O_and_32_er_d, O_and_32_er_di, O_and_32_er_i, O_and_32_er_ix, O_and_32_er_pcix, O_and_32_er_pi, O_and_32_re_ai, O_and_32_re_al, O_and_32_re_aw, O_and_32_re_di, O_and_32_re_ix, O_and_32_re_pi, O_and_8_er_al, O_and_8_er_i, O_and_8_er_ix, O_and_8_er_pcix, O_and_8_er_pd, O_and_8_er_pi, O_and_8_re_ai, O_and_8_re_al, O_and_8_re_ix, O_and_8_re_pd7, O_and_8_re_pi, O_andi_16_ai, O_andi_16_al, O_andi_32_ai, O_andi_32_al, O_andi_32_aw, O_andi_32_di, O_andi_32_ix, O_andi_32_pi, O_andi_8_ai, O_andi_8_al, O_andi_8_ix, O_andi_8_pd7, O_andi_8_pi, O_asl_16_r, O_asl_16_s, O_asl_32_r, O_asl_32_s, O_bchg_32_r_d, O_bchg_8_r_ai, O_bchg_8_r_al, O_bchg_8_r_di, O_bchg_8_r_ix, O_bchg_8_r_pd7, O_bchg_8_r_pi, O_bchg_8_s_ai, O_bchg_8_s_al, O_bchg_8_s_ix, O_bchg_8_s_pd7, O_bchg_8_s_pi, O_bclr_32_r_d, O_bclr_8_r_ai, O_bclr_8_r_al, O_bclr_8_r_ix, O_bclr_8_r_pd7, O_bclr_8_r_pi, O_bclr_8_s_al, O_bclr_8_s_ix, O_bclr_8_s_pd7, O_bclr_8_s_pi, O_bset_32_s_d, O_bset_8_r_al, O_bset_8_r_di, O_bset_8_r_pd7, O_bset_8_r_pi, O_bset_8_s_ai, O_bset_8_s_al, O_bset_8_s_ix, O_bset_8_s_pd7, O_bset_8_s_pi, O_btst_8_r_al, O_btst_8_r_i, O_btst_8_r_ix, O_btst_8_r_pcix, O_btst_8_r_pd, O_btst_8_r_pi, O_btst_8_s_ix, O_btst_8_s_pcix, O_btst_8_s_pd, O_btst_8_s_pi, O_bvc_16, O_clr_16_al, O_clr_32_al, O_clr_32_aw, O_clr_32_ix, O_clr_8_al, O_clr_8_ix, O_clr_8_pd7, O_clr_8_pi, O_cmp_16_a, O_cmp_16_ai, O_cmp_16_i, O_cmp_16_ix, O_cmp_16_pcix, O_cmp_16_pi, O_cmp_32_a, O_cmp_32_ai, O_cmp_32_i, O_cmp_32_ix, O_cmp_32_pcix, O_cmp_32_pi, O_cmp_8_al, O_cmp_8_i, O_cmp_8_ix, O_cmp_8_pcix, O_cmp_8_pd, O_cmp_8_pi, O_cmpa_16_a, O_cmpa_16_ai, O_cmpa_16_al, O_cmpa_16_d, O_cmpa_16_di, O_cmpa_16_i, O_cmpa_16_ix, O_cmpa_16_pcix, O_cmpa_16_pi, O_cmpa_32_a, O_cmpa_32_ai, O_cmpa_32_d, O_cmpa_32_di, O_cmpa_32_ix, O_cmpa_32_pcix, O_cmpa_32_pi, O_cmpi_16_al, O_cmpi_16_ix, O_cmpi_16_pi, O_cmpi_32_ix, O_cmpi_32_pi, O_cmpi_8_ix, O_cmpi_8_pd, O_cmpi_8_pi, O_dbt_16, O_divu_16_ai, O_divu_16_al, O_divu_16_di, O_divu_16_ix, O_divu_16_pcix, O_divu_16_pi, O_eor_16_ai, O_eor_16_al, O_eor_16_di, O_eor_16_pi, O_eor_32_ai, O_eor_32_al, O_eor_32_aw, O_eor_32_d, O_eor_32_di, O_eor_32_ix, O_eor_32_pi, O_eor_8_ai, O_eor_8_al, O_eor_8_di, O_eor_8_ix, O_eor_8_pd7, O_eor_8_pi, O_eori_16_ai, O_eori_16_al, O_eori_16_d, O_eori_16_di, O_eori_16_pi, O_eori_32_ai, O_eori_32_al, O_eori_32_aw, O_eori_32_d, O_eori_32_di, O_eori_32_ix, O_eori_32_pi, O_eori_8_ai, O_eori_8_al, O_eori_8_ix, O_eori_8_pd7, O_eori_8_pi, O_jmp_32_di, O_jmp_32_ix, O_jmp_32_pcdi, O_jsr_32_di, O_jsr_32_ix, O_jsr_32_pcix, O_lea_32_aw, O_lea_32_pcix, O_lsl_16_ai, O_lsl_16_al, O_lsl_16_di, O_lsl_16_pi, O_lsl_8_r, O_lsr_16_ai, O_lsr_16_al, O_lsr_16_di, O_lsr_16_pi, O_lsr_32_r, O_lsr_8_r, O_move_16_ai_a, O_move_16_ai_ai, O_move_16_ai_al, O_move_16_ai_ix, O_move_16_ai_pcix, O_move_16_al_a, O_move_16_al_al, O_move_16_al_ix, O_move_16_al_pcix, O_move_16_al_pi, O_move_16_d_al, O_move_16_di_al, O_move_16_di_pcix, O_move_16_ix_ai, O_move_16_ix_al, O_move_16_ix_i, O_move_16_ix_ix, O_move_16_ix_pcix, O_move_16_ix_pi, O_move_16_pd_a, O_move_16_pd_ai, O_move_16_pd_al, O_move_16_pd_di, O_move_16_pd_i, O_move_16_pd_ix, O_move_16_pd_pcix, O_move_16_pd_pi, O_move_16_pi_a, O_move_16_pi_al, O_move_16_pi_pcix, O_move_32_ai_ix, O_move_32_ai_pcix, O_move_32_ai_pi, O_move_32_al_a, O_move_32_al_ai, O_move_32_al_di, O_move_32_al_ix, O_move_32_al_pcix, O_move_32_al_pi, O_move_32_aw_a, O_move_32_aw_ai, O_move_32_aw_d, O_move_32_aw_di, O_move_32_aw_i, O_move_32_aw_ix, O_move_32_aw_pcix, O_move_32_aw_pi, O_move_32_d_ix, O_move_32_d_pcix, O_move_32_pd_ai, O_move_32_pd_di, O_move_32_pd_i, O_move_32_pd_ix, O_move_32_pd_pcix, O_move_32_pd_pi, O_move_32_pi_a, O_move_32_pi_di, O_move_32_pi_i, O_move_32_pi_pcix, O_move_8_ai_al, O_move_8_ai_ix, O_move_8_ai_pcix, O_move_8_ai_pd, O_move_8_ai_pi, O_move_8_al_ai, O_move_8_al_al, O_move_8_al_di, O_move_8_al_ix, O_move_8_al_pcix, O_move_8_al_pd, O_move_8_al_pi, O_move_8_di_al, O_move_8_di_pd, O_move_8_ix_ai, O_move_8_ix_al, O_move_8_ix_i, O_move_8_ix_pcix, O_move_8_ix_pd, O_move_8_ix_pi, O_move_8_pd7_ai, O_move_8_pd7_al, O_move_8_pd7_di, O_move_8_pd7_i, O_move_8_pd7_ix, O_move_8_pd7_pcix, O_move_8_pd7_pd, O_move_8_pd7_pi, O_move_8_pi_al, O_move_8_pi_di, O_move_8_pi_i, O_move_8_pi_pcix, O_move_8_pi_pd, O_movea_16_a, O_movea_16_ai, O_movea_16_al, O_movea_16_d, O_movea_16_di, O_movea_16_i, O_movea_16_pcix, O_movea_16_pi, O_movem_16_er_ai, O_movem_16_er_al, O_movem_16_er_di, O_movem_16_re_ai, O_movem_16_re_al, O_movem_16_re_di, O_movem_32_er_ai, O_movem_32_er_al, O_movem_32_er_aw, O_movem_32_er_di, O_movem_32_er_ix, O_movem_32_re_ai, O_movem_32_re_al, O_movem_32_re_aw, O_movem_32_re_di, O_movem_32_re_ix, O_muls_16_ai, O_muls_16_al, O_muls_16_d, O_muls_16_di, O_muls_16_i, O_muls_16_ix, O_muls_16_pcix, O_muls_16_pi, O_mulu_16_ai, O_mulu_16_al, O_mulu_16_di, O_mulu_16_ix, O_mulu_16_pcix, O_mulu_16_pi, O_neg_16_ai, O_neg_16_al, O_neg_16_pi, O_neg_32_ai, O_neg_32_al, O_neg_32_aw, O_neg_32_ix, O_neg_32_pi, O_neg_8_ai, O_neg_8_al, O_neg_8_di, O_neg_8_ix, O_neg_8_pd7, O_neg_8_pi, O_negx_16_ai, O_negx_16_al, O_negx_16_d, O_negx_16_di, O_negx_16_pi, O_negx_32_ai, O_negx_32_al, O_negx_32_aw, O_negx_32_d, O_negx_32_di, O_negx_32_ix, O_negx_32_pi, O_negx_8_ai, O_negx_8_al, O_negx_8_d, O_negx_8_di, O_negx_8_ix, O_negx_8_pd7, O_negx_8_pi, O_not_16_ai, O_not_16_al, O_not_16_d, O_not_16_di, O_not_16_pi, O_not_32_ai, O_not_32_al, O_not_32_aw, O_not_32_d, O_not_32_di, O_not_32_ix, O_not_32_pi, O_not_8_ai, O_not_8_al, O_not_8_di, O_not_8_ix, O_not_8_pd7, O_not_8_pi, O_or_16_er_ai, O_or_16_er_al, O_or_16_er_di, O_or_16_er_i, O_or_16_er_ix, O_or_16_re_ai, O_or_16_re_al, O_or_16_re_pi, O_or_32_er_ai, O_or_32_er_di, O_or_32_er_i, O_or_32_er_ix, O_or_32_er_pcix, O_or_32_er_pi, O_or_32_re_ai, O_or_32_re_al, O_or_32_re_aw, O_or_32_re_ix, O_or_32_re_pi, O_or_8_er_ai, O_or_8_er_al, O_or_8_er_i, O_or_8_er_pcix, O_or_8_er_pd, O_or_8_re_ai, O_or_8_re_al, O_or_8_re_ix, O_or_8_re_pd7, O_or_8_re_pi, O_ori_16_ai, O_ori_16_al, O_ori_16_di, O_ori_16_pi, O_ori_32_ai, O_ori_32_al, O_ori_32_aw, O_ori_32_d, O_ori_32_di, O_ori_32_ix, O_ori_32_pi, O_ori_8_ai, O_ori_8_al, O_ori_8_ix, O_ori_8_pd7, O_ori_8_pi, O_pea_32_ai, O_pea_32_al, O_pea_32_aw, O_pea_32_di, O_pea_32_ix, O_pea_32_pcdi, O_pea_32_pcix, O_rol_8_r, O_ror_16_ai, O_ror_16_al, O_ror_16_di, O_ror_16_pi, O_ror_16_r, O_ror_8_r, O_roxl_8_r, O_roxr_8_r, O_scc_8_ai, O_scc_8_al, O_scc_8_di, O_scc_8_ix, O_scc_8_pd7, O_scc_8_pi, O_scs_8_ai, O_scs_8_al, O_scs_8_di, O_scs_8_ix, O_scs_8_pd7, O_scs_8_pi, O_seq_8_ai, O_seq_8_al, O_seq_8_di, O_seq_8_ix, O_seq_8_pd7, O_seq_8_pi, O_sf_8_ai, O_sf_8_al, O_sf_8_d, O_sf_8_di, O_sf_8_ix, O_sf_8_pd7, O_sf_8_pi, O_sge_8_ai, O_sge_8_al, O_sge_8_di, O_sge_8_ix, O_sge_8_pd7, O_sge_8_pi, O_sgt_8_ai, O_sgt_8_al, O_sgt_8_di, O_sgt_8_ix, O_sgt_8_pd7, O_sgt_8_pi, O_shi_8_ai, O_shi_8_al, O_shi_8_di, O_shi_8_ix, O_shi_8_pd7, O_shi_8_pi, O_sle_8_ai, O_sle_8_al, O_sle_8_di, O_sle_8_ix, O_sle_8_pd7, O_sle_8_pi, O_sls_8_ai, O_sls_8_al, O_sls_8_di, O_sls_8_ix, O_sls_8_pd7, O_sls_8_pi, O_slt_8_ai, O_slt_8_al, O_slt_8_di, O_slt_8_ix, O_slt_8_pd7, O_slt_8_pi, O_smi_8_ai, O_smi_8_al, O_smi_8_di, O_smi_8_ix, O_smi_8_pd7, O_smi_8_pi, O_sne_8_ai, O_sne_8_al, O_sne_8_di, O_sne_8_ix, O_sne_8_pd7, O_sne_8_pi, O_spl_8_ai, O_spl_8_al, O_spl_8_di, O_spl_8_ix, O_spl_8_pd7, O_spl_8_pi, O_st_8_al, O_st_8_d, O_st_8_ix, O_st_8_pd7, O_st_8_pi, O_sub_16_er_a, O_sub_16_er_al, O_sub_16_er_i, O_sub_16_er_ix, O_sub_16_er_pcix, O_sub_16_re_ai, O_sub_16_re_al, O_sub_16_re_pi, O_sub_32_er_a, O_sub_32_er_ai, O_sub_32_er_i, O_sub_32_er_ix, O_sub_32_er_pcix, O_sub_32_re_ai, O_sub_32_re_al, O_sub_32_re_aw, O_sub_32_re_ix, O_sub_32_re_pi, O_sub_8_er_ai, O_sub_8_er_al, O_sub_8_er_d, O_sub_8_er_i, O_sub_8_er_pcix, O_sub_8_er_pd, O_sub_8_re_ai, O_sub_8_re_al, O_sub_8_re_ix, O_sub_8_re_pd7, O_sub_8_re_pi, O_suba_16_a, O_suba_16_ai, O_suba_16_al, O_suba_16_d, O_suba_16_di, O_suba_16_i, O_suba_16_ix, O_suba_16_pcix, O_suba_16_pi, O_suba_32_a, O_suba_32_ai, O_suba_32_d, O_suba_32_di, O_suba_32_i, O_suba_32_ix, O_suba_32_pcix, O_suba_32_pi, O_subi_16_ai, O_subi_16_al, O_subi_16_pi, O_subi_32_ai, O_subi_32_al, O_subi_32_aw, O_subi_32_ix, O_subi_32_pi, O_subi_8_ai, O_subi_8_al, O_subi_8_d, O_subi_8_di, O_subi_8_ix, O_subi_8_pd7, O_subi_8_pi, O_subq_16_a, O_subq_16_ai, O_subq_16_al, O_subq_16_pi, O_subq_32_ai, O_subq_32_al, O_subq_32_aw, O_subq_32_d, O_subq_32_ix, O_subq_32_pi, O_subq_8_ai, O_subq_8_al, O_subq_8_pd7, O_subq_8_pi, O_subx_16_rr, O_subx_32_rr, O_subx_8_mm_ax7, O_subx_8_rr, O_svc_8_ai, O_svc_8_al, O_svc_8_di, O_svc_8_ix, O_svc_8_pd7, O_svc_8_pi, O_tst_16_ix, O_tst_32_ai, O_tst_32_ix, O_tst_32_pi, O_tst_8_pd };
static const unsigned short N[65536] = { 93,93,93,93,93,93,93,93,0,0,0,0,0,0,0,0,826,826,826,826,826,826,826,826,830,830,830,830,830,830,830,0,0,0,0,0,0,0,0,829,113,113,113,113,113,113,113,113,828,828,828,828,828,828,828,828,0,827,0,0,0,0,0,0,267,267,267,267,267,267,267,267,0,0,0,0,0,0,0,0,815,815,815,815,815,815,815,815,818,818,818,818,818,818,818,818,0,0,0,0,0,0,0,0,817,817,817,817,817,817,817,817,0,0,0,0,0,0,0,0,0,816,0,0,0,0,0,0,822,822,822,822,822,822,822,822,0,0,0,0,0,0,0,0,819,819,819,819,819,819,819,819,825,825,825,825,825,825,825,825,0,0,0,0,0,0,0,0,823,823,823,823,823,823,823,823,824,824,824,824,824,824,824,824,821,820,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,46,46,46,46,46,46,46,46,0,0,0,0,0,0,0,0,443,443,443,443,443,443,443,443,447,447,447,447,447,447,447,0,0,0,0,0,0,0,0,446,116,116,116,116,116,116,116,116,445,445,445,445,445,445,445,445,0,444,0,0,0,0,0,0,44,44,44,44,44,44,44,44,0,0,0,0,0,0,0,0,435,435,435,435,435,435,435,435,235,235,235,235,235,235,235,235,0,0,0,0,0,0,0,0,216,216,216,216,216,216,216,216,0,0,0,0,0,0,0,0,0,436,0,0,0,0,0,0,187,187,187,187,187,187,187,187,0,0,0,0,0,0,0,0,437,437,437,437,437,437,437,437,442,442,442,442,442,442,442,442,0,0,0,0,0,0,0,0,440,440,440,440,440,440,440,440,441,441,441,441,441,441,441,441,439,438,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,987,987,987,987,987,987,987,987,0,0,0,0,0,0,0,0,985,985,985,985,985,985,985,985,991,991,991,991,991,991,991,0,0,0,0,0,0,0,0,990,988,988,988,988,988,988,988,988,989,989,989,989,989,989,989,989,0,986,0,0,0,0,0,0,138,138,138,138,138,138,138,138,0,0,0,0,0,0,0,0,977,977,977,977,977,977,977,977,979,979,979,979,979,979,979,979,0,0,0,0,0,0,0,0,272,272,272,272,272,272,272,272,0,0,0,0,0,0,0,0,0,978,0,0,0,0,0,0,290,290,290,290,290,290,290,290,0,0,0,0,0,0,0,0,980,980,980,980,980,980,980,980,984,984,984,984,984,984,984,984,0,0,0,0,0,0,0,0,256,256,256,256,256,256,256,256,983,983,983,983,983,983,983,983,982,981,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,217,217,217,217,217,217,217,217,0,0,0,0,0,0,0,0,377,377,377,377,377,377,377,377,381,381,381,381,381,381,381,0,0,0,0,0,0,0,0,380,319,319,319,319,319,319,319,319,379,379,379,379,379,379,379,379,0,378,0,0,0,0,0,0,6,6,6,6,6,6,6,6,0,0,0,0,0,0,0,0,369,369,369,369,369,369,369,369,371,371,371,371,371,371,371,371,0,0,0,0,0,0,0,0,33,33,33,33,33,33,33,33,0,0,0,0,0,0,0,0,0,370,0,0,0,0,0,0,99,99,99,99,99,99,99,99,0,0,0,0,0,0,0,0,372,372,372,372,372,372,372,372,376,376,376,376,376,376,376,376,0,0,0,0,0,0,0,0,257,257,257,257,257,257,257,257,375,375,375,375,375,375,375,375,374,373,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,126,126,126,126,126,126,126,126,0,0,0,0,0,0,0,0,244,244,244,244,244,244,244,244,493,493,493,493,493,493,493,0,492,492,492,492,492,492,492,0,18,18,18,18,18,18,18,18,490,490,490,490,490,490,490,490,0,232,0,491,0,0,0,0,229,229,229,229,229,229,229,229,0,0,0,0,0,0,0,0,459,459,459,459,459,459,459,459,463,463,463,463,463,463,463,0,0,0,0,0,0,0,0,462,241,241,241,241,241,241,241,241,461,461,461,461,461,461,461,461,0,460,0,0,0,0,0,0,242,242,242,242,242,242,242,242,0,0,0,0,0,0,0,0,317,317,317,317,317,317,317,317,473,473,473,473,473,473,473,0,0,0,0,0,0,0,0,472,156,156,156,156,156,156,156,156,471,471,471,471,471,471,471,471,0,470,0,0,0,0,0,0,474,474,474,474,474,474,474,474,0,0,0,0,0,0,0,0,479,479,479,479,479,479,479,479,483,483,483,483,483,483,483,0,0,0,0,0,0,0,0,482,323,323,323,323,323,323,323,323,481,481,481,481,481,481,481,481,0,480,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,326,326,326,326,326,326,326,326,0,0,0,0,0,0,0,0,581,581,581,581,581,581,581,581,585,585,585,585,585,585,585,0,0,0,0,0,0,0,0,584,200,200,200,200,200,200,200,200,583,583,583,583,583,583,583,583,0,582,0,0,0,0,0,0,571,571,571,571,571,571,571,571,0,0,0,0,0,0,0,0,569,569,569,569,569,569,569,569,573,573,573,573,573,573,573,573,0,0,0,0,0,0,0,0,572,572,572,572,572,572,572,572,0,0,0,0,0,0,0,0,0,570,0,0,0,0,0,0,577,577,577,577,577,577,577,577,0,0,0,0,0,0,0,0,574,574,574,574,574,574,574,574,580,580,580,580,580,580,580,580,0,0,0,0,0,0,0,0,578,578,578,578,578,578,578,578,579,579,579,579,579,579,579,579,576,575,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,127,127,127,127,127,127,127,127,0,0,0,0,0,0,0,0,157,157,157,157,157,157,157,157,544,544,544,544,544,544,544,0,543,543,543,543,543,543,543,0,76,76,76,76,76,76,76,76,542,542,542,542,542,542,542,542,0,184,0,0,0,0,0,0,15,15,15,15,15,15,15,15,0,0,0,0,0,0,0,0,288,288,288,288,288,288,288,288,539,539,539,539,539,539,539,539,0,0,0,0,0,0,0,0,45,45,45,45,45,45,45,45,538,538,538,538,538,538,538,538,0,537,0,0,0,0,0,0,122,122,122,122,122,122,122,122,0,0,0,0,0,0,0,0,307,307,307,307,307,307,307,307,541,541,541,541,541,541,541,541,0,0,0,0,0,0,0,0,284,284,284,284,284,284,284,284,540,540,540,540,540,540,540,540,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,240,240,240,240,240,240,240,240,0,0,0,0,0,0,0,0,250,250,250,250,250,250,250,250,489,489,489,489,489,489,489,0,488,488,488,488,488,488,488,0,146,146,146,146,146,146,146,146,486,486,486,486,486,486,486,486,0,484,0,487,485,0,0,0,452,452,452,452,452,452,452,452,0,0,0,0,0,0,0,0,453,453,453,453,453,453,453,453,458,458,458,458,458,458,458,0,0,0,0,0,0,0,0,457,455,455,455,455,455,455,455,455,456,456,456,456,456,456,456,456,0,454,0,0,0,0,0,0,464,464,464,464,464,464,464,464,0,0,0,0,0,0,0,0,465,465,465,465,465,465,465,465,469,469,469,469,469,469,469,0,0,0,0,0,0,0,0,468,303,303,303,303,303,303,303,303,467,467,467,467,467,467,467,467,0,466,0,0,0,0,0,0,314,314,314,314,314,314,314,314,0,0,0,0,0,0,0,0,249,249,249,249,249,249,249,249,478,478,478,478,478,478,478,0,0,0,0,0,0,0,0,477,476,476,476,476,476,476,476,476,268,268,268,268,268,268,268,268,0,475,0,0,0,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,220,220,220,220,220,220,220,220,0,0,0,0,0,0,0,0,215,215,215,215,215,215,215,215,37,37,37,37,37,37,37,0,696,696,696,696,696,696,696,0,693,693,693,693,693,693,693,693,320,320,320,320,320,320,320,320,0,692,0,695,694,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,220,220,220,220,220,220,220,220,0,0,0,0,0,0,0,0,215,215,215,215,215,215,215,215,37,37,37,37,37,37,37,0,696,696,696,696,696,696,696,0,693,693,693,693,693,693,693,693,320,320,320,320,320,320,320,320,0,692,0,695,694,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,154,154,154,154,154,154,154,154,0,0,0,0,0,0,0,0,669,669,669,669,669,669,669,669,675,675,675,675,675,675,675,0,674,674,674,674,674,674,674,0,671,671,671,671,671,671,671,671,672,672,672,672,672,672,672,672,0,670,0,673,182,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,220,220,220,220,220,220,220,220,0,0,0,0,0,0,0,0,215,215,215,215,215,215,215,215,37,37,37,37,37,37,37,0,696,696,696,696,696,696,696,0,693,693,693,693,693,693,693,693,320,320,320,320,320,320,320,320,0,692,0,695,694,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,220,220,220,220,220,220,220,220,0,0,0,0,0,0,0,0,215,215,215,215,215,215,215,215,37,37,37,37,37,37,37,0,696,696,696,696,696,696,696,0,693,693,693,693,693,693,693,693,320,320,320,320,320,320,320,320,0,692,0,695,694,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,220,220,220,220,220,220,220,220,0,0,0,0,0,0,0,0,215,215,215,215,215,215,215,215,37,37,37,37,37,37,37,0,696,696,696,696,696,696,696,0,693,693,693,693,693,693,693,693,320,320,320,320,320,320,320,320,0,692,0,695,694,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,220,220,220,220,220,220,220,220,0,0,0,0,0,0,0,0,215,215,215,215,215,215,215,215,37,37,37,37,37,37,37,0,696,696,696,696,696,696,696,0,693,693,693,693,693,693,693,693,320,320,320,320,320,320,320,320,0,692,0,695,694,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,220,220,220,220,220,220,220,220,0,0,0,0,0,0,0,0,215,215,215,215,215,215,215,215,37,37,37,37,37,37,37,0,696,696,696,696,696,696,696,0,693,693,693,693,693,693,693,693,320,320,320,320,320,320,320,320,0,692,0,695,694,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,68,68,68,68,68,68,68,68,0,0,0,0,0,0,0,0,59,59,59,59,59,59,59,59,28,28,28,28,28,28,28,0,71,71,71,71,71,71,71,0,14,14,14,14,14,14,14,14,225,225,225,225,225,225,225,225,0,130,0,202,164,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,198,198,198,198,198,198,198,198,0,0,0,0,0,0,0,0,214,214,214,214,214,214,214,214,668,668,668,668,668,668,668,0,667,667,667,667,667,667,667,0,192,192,192,192,192,192,192,192,665,665,665,665,665,665,665,665,0,664,0,666,204,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,84,84,84,84,84,84,84,84,0,0,0,0,0,0,0,0,684,684,684,684,684,684,684,684,691,691,691,691,691,691,691,0,690,690,690,690,690,690,690,0,686,686,686,686,686,686,686,686,688,688,688,688,688,688,688,688,0,685,0,689,687,0,0,0,49,49,49,49,49,49,49,49,0,0,0,0,0,0,0,0,128,128,128,128,128,128,128,128,86,86,86,86,86,86,86,0,677,677,677,677,677,677,677,0,97,97,97,97,97,97,97,97,318,318,318,318,318,318,318,318,0,676,0,295,180,0,0,0,283,283,283,283,283,283,283,283,0,0,0,0,0,0,0,0,678,678,678,678,678,678,678,678,683,683,683,683,683,683,683,0,682,682,682,682,682,682,682,0,269,269,269,269,269,269,269,269,258,258,258,258,258,258,258,258,0,679,0,681,680,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,646,646,646,646,646,646,646,646,644,644,644,644,644,644,644,644,645,645,645,645,645,645,645,645,651,651,651,651,651,651,651,651,0,0,0,0,0,0,0,0,647,647,647,647,647,647,647,647,649,649,649,649,649,649,649,649,0,0,0,650,648,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,89,89,89,89,89,89,89,89,638,638,638,638,638,638,638,638,639,639,639,639,639,639,639,639,643,643,643,643,643,643,643,643,0,0,0,0,0,0,0,0,640,640,640,640,640,640,640,640,641,641,641,641,641,641,641,641,0,0,0,642,329,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,112,112,112,112,112,112,112,112,56,56,56,56,56,56,56,56,237,237,237,237,237,237,237,237,105,105,105,105,105,105,105,105,0,0,0,0,0,0,0,0,101,101,101,101,101,101,101,101,652,652,652,652,652,652,652,652,0,0,0,653,103,0,0,0,42,42,42,42,42,42,42,42,121,121,121,121,121,121,121,121,104,104,104,104,104,104,104,104,111,111,111,111,111,111,111,111,0,0,0,0,0,0,0,0,51,51,51,51,51,51,51,51,98,98,98,98,98,98,98,98,0,0,0,60,170,0,0,0,252,252,252,252,252,252,252,252,285,285,285,285,285,285,285,285,205,205,205,205,205,205,205,205,637,637,637,637,637,637,637,637,0,0,0,0,0,0,0,0,281,281,281,281,281,281,281,281,635,635,635,635,635,635,635,635,0,0,0,636,245,0,0,0,32,32,32,32,32,32,32,32,660,660,660,660,660,660,660,660,189,189,189,189,189,189,189,189,120,120,120,120,120,120,120,120,0,0,0,0,0,0,0,0,661,661,661,661,661,661,661,661,190,190,190,190,190,190,190,190,0,0,0,663,662,0,0,0,271,271,271,271,271,271,271,271,110,110,110,110,110,110,110,110,654,654,654,654,654,654,654,654,659,659,659,659,659,659,659,659,0,0,0,0,0,0,0,0,655,655,655,655,655,655,655,655,657,657,657,657,657,657,657,657,0,0,0,658,656,0,0,0,74,74,74,74,74,74,74,74,155,155,155,155,155,155,155,155,253,253,253,253,253,253,253,253,119,119,119,119,119,119,119,119,0,0,0,0,0,0,0,0,125,125,125,125,125,125,125,125,196,196,196,196,196,196,196,196,0,0,0,302,166,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,142,142,142,142,142,142,142,142,610,610,610,610,610,610,610,610,328,328,328,328,328,328,328,328,614,614,614,614,614,614,614,614,0,0,0,0,0,0,0,0,231,231,231,231,231,231,231,231,612,612,612,612,612,612,612,612,0,611,0,613,193,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,131,131,131,131,131,131,131,131,132,132,132,132,132,132,132,132,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,5,5,5,5,5,5,5,5,149,149,149,149,149,149,149,149,0,615,0,296,63,0,0,0,700,700,700,700,700,700,700,700,697,697,697,697,697,697,697,697,698,698,698,698,698,698,698,698,704,704,704,704,704,704,704,704,0,0,0,0,0,0,0,0,701,701,701,701,701,701,701,701,287,287,287,287,287,287,287,287,0,699,0,703,702,0,0,0,27,27,27,27,27,27,27,27,605,605,605,605,605,605,605,605,606,606,606,606,606,606,606,606,12,12,12,12,12,12,12,12,0,0,0,0,0,0,0,0,43,43,43,43,43,43,43,43,608,608,608,608,608,608,608,608,0,607,0,609,29,0,0,0,10,10,10,10,10,10,10,10,632,632,632,632,632,632,632,632,246,246,246,246,246,246,246,246,153,153,153,153,153,153,153,153,0,0,0,0,0,0,0,0,152,152,152,152,152,152,152,152,171,171,171,171,171,171,171,171,0,633,0,634,102,0,0,0,139,139,139,139,139,139,139,139,624,624,624,624,624,624,624,624,625,625,625,625,625,625,625,625,631,631,631,631,631,631,631,631,0,0,0,0,0,0,0,0,627,627,627,627,627,627,627,627,629,629,629,629,629,629,629,629,0,626,0,630,628,0,0,0,4,4,4,4,4,4,4,4,260,260,260,260,260,260,260,260,140,140,140,140,140,140,140,140,38,38,38,38,38,38,38,38,0,0,0,0,0,0,0,0,26,26,26,26,26,26,26,26,263,263,263,263,263,263,263,263,0,616,0,617,135,0,0,0,79,79,79,79,79,79,79,79,177,177,177,177,177,177,177,177,618,618,618,618,618,618,618,618,623,623,623,623,623,623,623,623,0,0,0,0,0,0,0,0,273,273,273,273,273,273,273,273,621,621,621,621,621,621,621,621,0,619,0,622,620,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,763,763,763,763,763,763,763,763,0,0,0,0,0,0,0,0,761,761,761,761,761,761,761,761,767,767,767,767,767,767,767,0,0,0,0,0,0,0,0,766,764,764,764,764,764,764,764,764,765,765,765,765,765,765,765,765,0,762,0,0,0,0,0,0,751,751,751,751,751,751,751,751,0,0,0,0,0,0,0,0,749,749,749,749,749,749,749,749,753,753,753,753,753,753,753,753,0,0,0,0,0,0,0,0,752,752,752,752,752,752,752,752,0,0,0,0,0,0,0,0,0,750,0,0,0,0,0,0,757,757,757,757,757,757,757,757,0,0,0,0,0,0,0,0,754,754,754,754,754,754,754,754,760,760,760,760,760,760,760,760,0,0,0,0,0,0,0,0,758,758,758,758,758,758,758,758,759,759,759,759,759,759,759,759,756,755,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,83,83,83,83,83,83,83,83,0,0,0,0,0,0,0,0,304,304,304,304,304,304,304,304,502,502,502,502,502,502,502,0,0,0,0,0,0,0,0,501,67,67,67,67,67,67,67,67,500,500,500,500,500,500,500,500,0,499,0,0,0,0,0,0,54,54,54,54,54,54,54,54,0,0,0,0,0,0,0,0,277,277,277,277,277,277,277,277,221,221,221,221,221,221,221,221,0,0,0,0,0,0,0,0,72,72,72,72,72,72,72,72,0,0,0,0,0,0,0,0,0,495,0,0,0,0,0,0,315,315,315,315,315,315,315,315,0,0,0,0,0,0,0,0,313,313,313,313,313,313,313,313,294,294,294,294,294,294,294,294,0,0,0,0,0,0,0,0,167,167,167,167,167,167,167,167,498,498,498,498,498,498,498,498,497,496,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,238,238,238,238,238,238,238,238,0,0,0,0,0,0,0,0,743,743,743,743,743,743,743,743,748,748,748,748,748,748,748,0,0,0,0,0,0,0,0,747,745,745,745,745,745,745,745,745,746,746,746,746,746,746,746,746,0,744,0,0,0,0,0,0,62,62,62,62,62,62,62,62,0,0,0,0,0,0,0,0,735,735,735,735,735,735,735,735,737,737,737,737,737,737,737,737,0,0,0,0,0,0,0,0,308,308,308,308,308,308,308,308,0,0,0,0,0,0,0,0,0,736,0,0,0,0,0,0,136,136,136,136,136,136,136,136,0,0,0,0,0,0,0,0,738,738,738,738,738,738,738,738,742,742,742,742,742,742,742,742,0,0,0,0,0,0,0,0,254,254,254,254,254,254,254,254,741,741,741,741,741,741,741,741,740,739,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,144,144,144,144,144,144,144,144,0,0,0,0,0,0,0,0,780,780,780,780,780,780,780,780,785,785,785,785,785,785,785,0,0,0,0,0,0,0,0,784,782,782,782,782,782,782,782,782,783,783,783,783,783,783,783,783,0,781,0,0,0,0,0,0,770,770,770,770,770,770,770,770,0,0,0,0,0,0,0,0,768,768,768,768,768,768,768,768,772,772,772,772,772,772,772,772,0,0,0,0,0,0,0,0,771,771,771,771,771,771,771,771,0,0,0,0,0,0,0,0,0,769,0,0,0,0,0,0,776,776,776,776,776,776,776,776,0,0,0,0,0,0,0,0,773,773,773,773,773,773,773,773,779,779,779,779,779,779,779,779,0,0,0,0,0,0,0,0,777,777,777,777,777,777,777,777,778,778,778,778,778,778,778,778,775,774,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,31,31,31,31,31,31,31,31,0,0,0,0,0,0,0,0,831,831,831,831,831,831,831,831,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,834,834,834,834,834,834,834,834,835,835,835,835,835,835,835,835,833,832,836,837,0,0,0,0,109,109,109,109,109,109,109,109,0,0,0,0,0,0,0,0,708,708,708,708,708,708,708,708,0,0,0,0,0,0,0,0,300,300,300,300,300,300,300,300,710,710,710,710,710,710,710,710,0,0,0,0,0,0,0,0,0,709,0,0,0,0,0,0,261,261,261,261,261,261,261,261,0,0,0,0,0,0,0,0,716,716,716,716,716,716,716,716,0,0,0,0,0,0,0,0,186,186,186,186,186,186,186,186,719,719,719,719,719,719,719,719,720,720,720,720,720,720,720,720,718,717,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,163,163,163,163,163,163,163,163,0,0,0,0,0,0,0,0,179,179,179,179,179,179,179,179,312,312,312,312,312,312,312,0,1020,1020,1020,1020,1020,1020,1020,0,17,17,17,17,17,17,17,17,174,174,174,174,174,174,174,174,0,161,0,0,0,0,0,0,117,117,117,117,117,117,117,117,0,0,0,0,0,0,0,0,129,129,129,129,129,129,129,129,207,207,207,207,207,207,207,207,0,0,0,0,0,0,0,0,70,70,70,70,70,70,70,70,1016,1016,1016,1016,1016,1016,1016,1016,0,206,0,0,0,0,0,0,159,159,159,159,159,159,159,159,0,0,0,0,0,0,0,0,1017,1017,1017,1017,1017,1017,1017,1017,1019,1019,1019,1019,1019,1019,1019,1019,0,0,0,0,0,0,0,0,172,172,172,172,172,172,172,172,1018,1018,1018,1018,1018,1018,1018,1018,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,705,705,705,705,705,705,705,705,299,299,299,299,299,299,299,299,0,0,0,0,0,0,0,0,707,707,707,707,707,707,707,707,0,0,0,0,0,0,0,0,0,706,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,711,711,711,711,711,711,711,711,185,185,185,185,185,185,185,185,0,0,0,0,0,0,0,0,714,714,714,714,714,714,714,714,715,715,715,715,715,715,715,715,713,712,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,48,0,0,0,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,96,96,96,96,96,96,96,96,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,589,589,589,589,589,589,589,589,590,590,590,590,590,590,590,590,147,85,81,591,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,53,53,53,53,53,53,53,53,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,586,586,586,586,586,586,586,586,587,587,587,587,587,587,587,587,227,123,588,134,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,183,183,183,183,183,183,183,183,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,25,25,25,25,25,25,25,25,169,169,169,169,169,169,169,169,592,73,87,593,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,927,927,927,927,927,927,927,927,545,545,545,545,545,545,545,545,266,266,266,266,266,266,266,266,930,930,930,930,930,930,930,0,0,0,0,0,0,0,0,929,316,316,316,316,316,316,316,316,928,928,928,928,928,928,928,928,0,926,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,867,867,867,867,867,867,867,867,2,2,2,2,2,2,2,2,865,865,865,865,865,865,865,865,871,871,871,871,871,871,871,0,0,0,0,0,0,0,0,870,868,868,868,868,868,868,868,868,869,869,869,869,869,869,869,869,0,866,0,0,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,884,884,884,884,884,884,884,884,889,889,889,889,889,889,889,0,0,0,0,0,0,0,0,888,886,886,886,886,886,886,886,886,887,887,887,887,887,887,887,887,0,885,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,896,896,896,896,896,896,896,896,901,901,901,901,901,901,901,0,0,0,0,0,0,0,0,900,898,898,898,898,898,898,898,898,899,899,899,899,899,899,899,899,0,897,0,0,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,847,847,847,847,847,847,847,847,852,852,852,852,852,852,852,0,0,0,0,0,0,0,0,851,849,849,849,849,849,849,849,849,850,850,850,850,850,850,850,850,0,848,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,853,853,853,853,853,853,853,853,858,858,858,858,858,858,858,0,0,0,0,0,0,0,0,857,855,855,855,855,855,855,855,855,856,856,856,856,856,856,856,856,0,854,0,0,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,914,914,914,914,914,914,914,914,919,919,919,919,919,919,919,0,0,0,0,0,0,0,0,918,916,916,916,916,916,916,916,916,917,917,917,917,917,917,917,917,0,915,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,859,859,859,859,859,859,859,859,864,864,864,864,864,864,864,0,0,0,0,0,0,0,0,863,861,861,861,861,861,861,861,861,862,862,862,862,862,862,862,862,0,860,0,0,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1010,1010,1010,1010,1010,1010,1010,1010,1015,1015,1015,1015,1015,1015,1015,0,0,0,0,0,0,0,0,1014,1012,1012,1012,1012,1012,1012,1012,1012,1013,1013,1013,1013,1013,1013,1013,1013,0,1011,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,920,920,920,920,920,920,920,920,925,925,925,925,925,925,925,0,0,0,0,0,0,0,0,924,922,922,922,922,922,922,922,922,923,923,923,923,923,923,923,923,0,921,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,908,908,908,908,908,908,908,908,913,913,913,913,913,913,913,0,0,0,0,0,0,0,0,912,910,910,910,910,910,910,910,910,911,911,911,911,911,911,911,911,0,909,0,0,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,872,872,872,872,872,872,872,872,877,877,877,877,877,877,877,0,0,0,0,0,0,0,0,876,874,874,874,874,874,874,874,874,875,875,875,875,875,875,875,875,0,873,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,902,902,902,902,902,902,902,902,907,907,907,907,907,907,907,0,0,0,0,0,0,0,0,906,904,904,904,904,904,904,904,904,905,905,905,905,905,905,905,905,0,903,0,0,0,0,0,0,137,137,137,137,137,137,137,137,0,0,0,0,0,0,0,0,392,392,392,392,392,392,392,392,107,107,107,107,107,107,107,0,0,0,0,0,0,0,0,395,175,175,175,175,175,175,175,175,394,394,394,394,394,394,394,394,0,393,0,0,0,0,0,0,61,61,61,61,61,61,61,61,382,382,382,382,382,382,382,382,383,383,383,383,383,383,383,383,385,385,385,385,385,385,385,385,0,0,0,0,0,0,0,0,24,24,24,24,24,24,24,24,0,0,0,0,0,0,0,0,0,384,0,0,0,0,0,0,389,389,389,389,389,389,389,389,30,30,30,30,30,30,30,30,386,386,386,386,386,386,386,386,391,391,391,391,391,391,391,391,0,0,0,0,0,0,0,0,201,201,201,201,201,201,201,201,390,390,390,390,390,390,390,390,388,387,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,878,878,878,878,878,878,878,878,883,883,883,883,883,883,883,0,0,0,0,0,0,0,0,882,880,880,880,880,880,880,880,880,881,881,881,881,881,881,881,881,0,879,0,0,0,0,0,0,276,276,276,276,276,276,276,276,0,0,0,0,0,0,0,0,1002,1002,1002,1002,1002,1002,1002,1002,1005,1005,1005,1005,1005,1005,1005,0,0,0,0,0,0,0,0,1004,106,106,106,106,106,106,106,106,305,305,305,305,305,305,305,305,0,1003,0,0,0,0,0,0,50,50,50,50,50,50,50,50,992,992,992,992,992,992,992,992,993,993,993,993,993,993,993,993,995,995,995,995,995,995,995,995,0,0,0,0,0,0,0,0,78,78,78,78,78,78,78,78,0,0,0,0,0,0,0,0,0,994,0,0,0,0,0,0,999,999,999,999,999,999,999,999,188,188,188,188,188,188,188,188,996,996,996,996,996,996,996,996,1001,1001,1001,1001,1001,1001,1001,1001,0,0,0,0,0,0,0,0,210,210,210,210,210,210,210,210,1000,1000,1000,1000,1000,1000,1000,1000,998,997,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,890,890,890,890,890,890,890,890,895,895,895,895,895,895,895,0,0,0,0,0,0,0,0,894,892,892,892,892,892,892,892,892,893,893,893,893,893,893,893,893,0,891,0,0,0,0,0,0,52,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,41,0,39,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,203,0,176,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,0,251,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,95,0,270,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,13,0,165,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,36,0,34,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,19,0,16,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0,494,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,133,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,124,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,22,0,57,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,64,0,173,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,150,0,310,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,239,0,92,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,234,0,100,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,224,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,118,118,118,118,118,118,118,118,0,0,0,0,0,0,0,0,805,805,805,805,805,805,805,805,218,218,218,218,218,218,218,0,809,809,809,809,809,809,809,0,162,162,162,162,162,162,162,162,212,212,212,212,212,212,212,212,0,806,0,808,807,0,0,0,75,75,75,75,75,75,75,75,0,0,0,0,0,0,0,0,786,786,786,786,786,786,786,786,243,243,243,243,243,243,243,243,0,0,0,0,0,0,0,0,788,788,788,788,788,788,788,788,790,790,790,790,790,790,790,790,0,787,0,291,789,0,0,0,282,282,282,282,282,282,282,282,0,0,0,0,0,0,0,0,794,794,794,794,794,794,794,794,799,799,799,799,799,799,799,799,0,0,0,0,0,0,0,0,795,795,795,795,795,795,795,795,797,797,797,797,797,797,797,797,0,0,0,798,796,0,0,0,230,230,230,230,230,230,230,230,0,0,0,0,0,0,0,0,546,546,546,546,546,546,546,546,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,548,548,548,548,548,548,548,548,549,549,549,549,549,549,549,549,0,547,0,550,322,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,810,810,810,810,810,810,810,810,814,814,814,814,814,814,814,0,0,0,0,0,0,0,0,813,191,191,191,191,191,191,191,191,812,812,812,812,812,812,812,812,0,811,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,791,791,791,791,791,791,791,791,793,793,793,793,793,793,793,793,0,0,0,0,0,0,0,0,236,236,236,236,236,236,236,236,0,0,0,0,0,0,0,0,0,792,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,800,800,800,800,800,800,800,800,804,804,804,804,804,804,804,804,0,0,0,0,0,0,0,0,264,264,264,264,264,264,264,264,803,803,803,803,803,803,803,803,802,801,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,0,0,0,0,0,0,0,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,0,0,0,0,0,0,0,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,0,0,0,0,0,0,0,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,0,0,0,0,0,0,0,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,0,0,0,0,0,0,0,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,0,0,0,0,0,0,0,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,0,0,0,0,0,0,0,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,951,951,951,951,951,951,951,951,0,0,0,0,0,0,0,0,949,949,949,949,949,949,949,949,94,94,94,94,94,94,94,0,954,954,954,954,954,954,954,0,91,91,91,91,91,91,91,91,209,209,209,209,209,209,209,209,0,950,0,953,952,0,0,0,69,69,69,69,69,69,69,69,931,931,931,931,931,931,931,931,141,141,141,141,141,141,141,141,151,151,151,151,151,151,151,151,0,0,0,0,0,0,0,0,65,65,65,65,65,65,65,65,934,934,934,934,934,934,934,934,0,932,0,935,933,0,0,0,168,168,168,168,168,168,168,168,939,939,939,939,939,939,939,939,940,940,940,940,940,940,940,940,208,208,208,208,208,208,208,208,0,0,0,0,0,0,0,0,259,259,259,259,259,259,259,259,942,942,942,942,942,942,942,942,0,0,0,943,941,0,0,0,963,963,963,963,963,963,963,963,960,960,960,960,960,960,960,960,961,961,961,961,961,961,961,961,968,968,968,968,968,968,968,968,0,0,0,0,0,0,0,0,964,964,964,964,964,964,964,964,966,966,966,966,966,966,966,966,0,962,0,967,965,0,0,0,1009,1009,1009,1009,1009,1009,1009,1009,1008,1008,1008,1008,1008,1008,1008,0,955,955,955,955,955,955,955,955,959,959,959,959,959,959,959,0,0,0,0,0,0,0,0,958,248,248,248,248,248,248,248,248,957,957,957,957,957,957,957,957,0,956,0,0,0,0,0,0,1006,1006,1006,1006,1006,1006,1006,1006,0,0,0,0,0,0,0,0,936,936,936,936,936,936,936,936,938,938,938,938,938,938,938,938,0,0,0,0,0,0,0,0,275,275,275,275,275,275,275,275,0,0,0,0,0,0,0,0,0,937,0,0,0,0,0,0,1007,1007,1007,1007,1007,1007,1007,1007,0,0,0,0,0,0,0,0,944,944,944,944,944,944,944,944,948,948,948,948,948,948,948,948,0,0,0,0,0,0,0,0,247,247,247,247,247,247,247,247,947,947,947,947,947,947,947,947,946,945,0,0,0,0,0,0,971,971,971,971,971,971,971,971,969,969,969,969,969,969,969,969,970,970,970,970,970,970,970,970,976,976,976,976,976,976,976,976,0,0,0,0,0,0,0,0,972,972,972,972,972,972,972,972,974,974,974,974,974,974,974,974,0,0,0,975,973,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,148,148,148,148,148,148,148,148,0,0,0,0,0,0,0,0,213,213,213,213,213,213,213,213,520,520,520,520,520,520,520,0,519,519,519,519,519,519,519,0,66,66,66,66,66,66,66,66,517,517,517,517,517,517,517,517,0,515,0,518,516,0,0,0,88,88,88,88,88,88,88,88,503,503,503,503,503,503,503,503,504,504,504,504,504,504,504,504,508,508,508,508,508,508,508,508,0,0,0,0,0,0,0,0,47,47,47,47,47,47,47,47,506,506,506,506,506,506,506,506,0,145,0,507,505,0,0,0,255,255,255,255,255,255,255,255,509,509,509,509,509,509,509,509,510,510,510,510,510,510,510,510,514,514,514,514,514,514,514,514,0,0,0,0,0,0,0,0,199,199,199,199,199,199,199,199,512,512,512,512,512,512,512,512,0,0,0,513,511,0,0,0,524,524,524,524,524,524,524,524,521,521,521,521,521,521,521,521,522,522,522,522,522,522,522,522,529,529,529,529,529,529,529,529,0,0,0,0,0,0,0,0,525,525,525,525,525,525,525,525,527,527,527,527,527,527,527,527,0,523,0,528,526,0,0,0,114,114,114,114,114,114,114,114,0,0,0,0,0,0,0,0,563,563,563,563,563,563,563,563,568,568,568,568,568,568,568,0,0,0,0,0,0,0,0,567,565,565,565,565,565,565,565,565,566,566,566,566,566,566,566,566,0,564,0,0,0,0,0,0,298,298,298,298,298,298,298,298,0,0,0,0,0,0,0,0,552,552,552,552,552,552,552,552,555,555,555,555,555,555,555,555,0,0,0,0,0,0,0,0,554,554,554,554,554,554,554,554,0,0,0,0,0,0,0,0,0,553,0,0,0,0,0,0,559,559,559,559,559,559,559,559,0,0,0,0,0,0,0,0,556,556,556,556,556,556,556,556,562,562,562,562,562,562,562,562,0,0,0,0,0,0,0,0,560,560,560,560,560,560,560,560,561,561,561,561,561,561,561,561,558,557,0,0,0,0,0,0,532,532,532,532,532,532,532,532,530,530,530,530,530,530,530,530,531,531,531,531,531,531,531,531,536,536,536,536,536,536,536,536,0,0,0,0,0,0,0,0,533,533,533,533,533,533,533,533,534,534,534,534,534,534,534,534,0,0,0,535,265,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,90,90,90,90,90,90,90,90,0,0,0,0,0,0,0,0,306,306,306,306,306,306,306,306,429,429,429,429,429,429,429,0,428,428,428,428,428,428,428,0,143,143,143,143,143,143,143,143,426,426,426,426,426,426,426,426,0,424,0,427,425,0,0,0,401,401,401,401,401,401,401,401,0,0,0,0,0,0,0,0,399,399,399,399,399,399,399,399,406,406,406,406,406,406,406,406,0,0,0,0,0,0,0,0,402,402,402,402,402,402,402,402,404,404,404,404,404,404,404,404,0,400,0,405,403,0,0,0,412,412,412,412,412,412,412,412,0,0,0,0,0,0,0,0,411,411,411,411,411,411,411,411,417,417,417,417,417,417,417,417,0,0,0,0,0,0,0,0,413,413,413,413,413,413,413,413,415,415,415,415,415,415,415,415,0,0,0,416,414,0,0,0,115,115,115,115,115,115,115,115,0,0,0,0,0,0,0,0,729,729,729,729,729,729,729,729,734,734,734,734,734,734,734,734,0,0,0,0,0,0,0,0,731,731,731,731,731,731,731,731,732,732,732,732,732,732,732,732,0,730,0,733,197,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,430,430,430,430,430,430,430,430,434,434,434,434,434,434,434,0,0,0,0,0,0,0,0,433,321,321,321,321,321,321,321,321,432,432,432,432,432,432,432,432,0,431,0,0,0,0,0,0,194,194,194,194,194,194,194,194,309,309,309,309,309,309,309,309,407,407,407,407,407,407,407,407,410,410,410,410,410,410,410,410,0,0,0,0,0,0,0,0,409,409,409,409,409,409,409,409,0,0,0,0,0,0,0,0,0,408,0,0,0,0,0,0,0,0,0,0,0,0,0,0,223,223,223,223,223,223,223,223,418,418,418,418,418,418,418,418,423,423,423,423,423,423,423,423,0,0,0,0,0,0,0,0,421,421,421,421,421,421,421,421,422,422,422,422,422,422,422,422,420,419,0,0,0,0,0,0,723,723,723,723,723,723,723,723,0,0,0,0,0,0,0,0,721,721,721,721,721,721,721,721,728,728,728,728,728,728,728,728,0,0,0,0,0,0,0,0,724,724,724,724,724,724,724,724,726,726,726,726,726,726,726,726,0,722,0,727,725,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,0,0,0,0,0,0,0,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,0,0,0,0,0,0,0,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,0,0,0,0,0,0,0,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,0,0,0,0,0,0,0,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,0,0,0,0,0,0,0,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,0,0,0,0,0,0,0,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,0,0,0,0,0,0,0,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,23,23,23,23,23,23,23,23,0,0,0,0,0,0,0,0,346,346,346,346,346,346,346,346,352,352,352,352,352,352,352,0,351,351,351,351,351,351,351,0,289,289,289,289,289,289,289,289,349,349,349,349,349,349,349,349,0,347,0,350,348,0,0,0,11,11,11,11,11,11,11,11,330,330,330,330,330,330,330,330,21,21,21,21,21,21,21,21,333,333,333,333,333,333,333,333,0,0,0,0,0,0,0,0,55,55,55,55,55,55,55,55,311,311,311,311,311,311,311,311,0,278,0,332,331,0,0,0,80,80,80,80,80,80,80,80,292,292,292,292,292,292,292,292,336,336,336,336,336,336,336,336,340,340,340,340,340,340,340,340,0,0,0,0,0,0,0,0,178,178,178,178,178,178,178,178,338,338,338,338,338,338,338,338,0,0,0,339,337,0,0,0,58,58,58,58,58,58,58,58,358,358,358,358,358,358,358,358,359,359,359,359,359,359,359,359,363,363,363,363,363,363,363,363,0,0,0,0,0,0,0,0,195,195,195,195,195,195,195,195,325,325,325,325,325,325,325,325,0,360,0,362,361,0,0,0,181,181,181,181,181,181,181,181,398,398,398,398,398,398,398,0,353,353,353,353,353,353,353,353,357,357,357,357,357,357,357,0,0,0,0,0,0,0,0,356,293,293,293,293,293,293,293,293,355,355,355,355,355,355,355,355,0,354,0,0,0,0,0,0,396,396,396,396,396,396,396,396,0,0,0,0,0,0,0,0,334,334,334,334,334,334,334,334,35,35,35,35,35,35,35,35,0,0,0,0,0,0,0,0,77,77,77,77,77,77,77,77,0,0,0,0,0,0,0,0,0,335,0,0,0,0,0,0,397,397,397,397,397,397,397,397,0,0,0,0,0,0,0,0,341,341,341,341,341,341,341,341,345,345,345,345,345,345,345,345,0,0,0,0,0,0,0,0,160,160,160,160,160,160,160,160,344,344,344,344,344,344,344,344,343,342,0,0,0,0,0,0,219,219,219,219,219,219,219,219,364,364,364,364,364,364,364,364,365,365,365,365,365,365,365,365,368,368,368,368,368,368,368,368,0,0,0,0,0,0,0,0,233,233,233,233,233,233,233,233,366,366,366,366,366,366,366,366,0,0,0,367,286,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,599,599,599,599,599,599,599,599,602,602,602,602,602,602,602,602,0,0,0,0,0,0,0,0,601,601,601,601,601,601,601,601,0,0,0,0,0,0,0,0,0,600,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,594,594,594,594,594,594,594,594,597,597,597,597,597,597,597,597,0,0,0,0,0,0,0,0,596,596,596,596,596,596,596,596,0,0,0,0,0,0,0,0,0,595,0,0,0,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,839,839,839,839,839,839,839,839,842,842,842,842,842,842,842,842,0,0,0,0,0,0,0,0,841,841,841,841,841,841,841,841,0,0,0,0,0,0,0,0,0,840,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,226,226,226,226,226,226,226,226,297,297,297,297,297,297,297,297,324,324,324,324,324,324,324,324,0,0,0,0,0,0,0,0,604,604,604,604,604,604,604,604,846,846,846,846,846,846,846,846,844,844,844,844,844,844,844,844,262,262,262,262,262,262,262,262,82,82,82,82,82,82,82,82,0,0,0,0,0,0,0,0,211,211,211,211,211,211,211,211,0,0,0,0,0,0,0,0,301,301,301,301,301,301,301,301,0,0,0,0,0,0,0,0,843,843,843,843,843,843,843,843,222,222,222,222,222,222,222,222,279,279,279,279,279,279,279,279,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,603,603,603,603,603,603,603,603,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,158,158,158,158,158,158,158,158,280,280,280,280,280,280,280,280,108,108,108,108,108,108,108,108,0,0,0,0,0,0,0,0,598,598,598,598,598,598,598,598,845,845,845,845,845,845,845,845,838,838,838,838,838,838,838,838,449,449,449,449,449,449,449,449,40,40,40,40,40,40,40,40,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,448,448,448,448,448,448,448,448,274,274,274,274,274,274,274,274,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,451,451,451,451,451,451,451,451,228,228,228,228,228,228,228,228,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,450,450,450,450,450,450,450,450,327,327,327,327,327,327,327,327,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };

int kxi_run(m68ki_cpu_core* k)	/* 1 = the time is over or something happened, 0 = the old interpreter must do the instruction at pc */
{
	S S_, *s = &S_;
	s->rom = kxRom; s->bank = kxBank; s->x = k->x_flag; s->n = k->n_flag; s->z = k->not_z_flag; s->v = k->v_flag; s->c = k->c_flag; s->ev = s->trap = 0; s->i0 = kx_idle[0] ? kx_idle[0] : 0xFFFFFFF0; s->i1 = kx_idle[1] - kx_idle[0];
	L L_ = { k, kxRam, kxRom, k->pc, 0, m68k_ICount }, *l = &L_; if (l->cy <= 0) return 1;
	{ uint pc = l->pc; int cy = l->cy; if (pc - s->i0 <= s->i1) return 0; if (pc >= 0x100000) return far_(s, k, l->ram, l->cb, pc, 0, cy); uint ir = *(const unsigned short*)(s->rom + pc); return F[N[ir]](s, k, l->ram, s->rom, pc + 2, ir, cy); }
}
