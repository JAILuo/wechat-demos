#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

// 1. 模拟处理器的寄存器结构体（状态机快照）
typedef struct {
    uintptr_t pc;
    uintptr_t sp;
    uintptr_t fp; // 虽然没有物理 FP 链，但寄存器本身依然存在
} registers_t;

// 2. 定义一条 CFI 规则（对应真实 DWARF 表中的一行）
// 描述在某个 PC 范围内，如何恢复上一个状态
typedef struct {
    uintptr_t pc_start;
    uintptr_t pc_end;
    
    // CFA 计算规则：CFA = 基准寄存器 + 偏移量
    // 0 代表基于 SP，1 代表基于 FP
    int cfa_base_reg; 
    int cfa_offset;
    
    // 寄存器恢复规则（相对于 CFA 的偏移量）
    int ra_offset_from_cfa; // 上一层 PC (Return Address) 的存放位置
    int fp_offset_from_cfa; // 上一层 FP 的存放位置
} cfi_row_t;

// 3. 模拟编译器为各个函数生成的 CFI 规则表
// 现实中这些数据存放在 ELF 的 .eh_frame 段
static const cfi_row_t mock_cfi_table[] = {
    // 模拟 func_c 的 PC 范围内的恢复规则（假设函数内部压栈消耗了 32 字节）
    { .pc_start = 0x1030, .pc_end = 0x10cf, .cfa_base_reg = 0, .cfa_offset = 32, .ra_offset_from_cfa = -8, .fp_offset_from_cfa = -16 },
    // 模拟 func_b 的 PC 范围内的恢复规则（假设函数内部压栈消耗了 16 字节）
    { .pc_start = 0x1010, .pc_end = 0x102f, .cfa_base_reg = 0, .cfa_offset = 16, .ra_offset_from_cfa = -8, .fp_offset_from_cfa = -16 },
    // 模拟 func_a 的 PC 范围
    { .pc_start = 0x1000, .pc_end = 0x100f, .cfa_base_reg = 0, .cfa_offset = 16, .ra_offset_from_cfa = -8, .fp_offset_from_cfa = -16 },
};
#define CFI_TABLE_SIZE (sizeof(mock_cfi_table) / sizeof(mock_cfi_table[0]))

// ================= 模拟 ELF 文件的符号表 =================
typedef struct {
    uintptr_t addr_start;
    uintptr_t addr_end;
    const char *func_name;
} symbol_t;

static const symbol_t mock_symtab[] = {
    { 0x1030, 0x10cf, "func_c" },
    { 0x1010, 0x102f, "func_b" },
    { 0x1000, 0x100f, "func_a" }
};

// 模拟 dladdr 的行为：根据 PC 查找函数名，并计算 offset
const char* resolve_symbol(uintptr_t pc, uintptr_t *offset) {
    for (size_t i = 0; i < sizeof(mock_symtab)/sizeof(mock_symtab[0]); i++) {
        if (pc >= mock_symtab[i].addr_start && pc <= mock_symtab[i].addr_end) {
            *offset = pc - mock_symtab[i].addr_start;
            return mock_symtab[i].func_name;
        }
    }
    *offset = 0;
    return "<unknown_symbol>";
}
// ===============================================================

// 4. 根据当前 PC 检索对应的 CFI 规则
const cfi_row_t* find_cfi_rule(uintptr_t pc) {
    for (size_t i = 0; i < CFI_TABLE_SIZE; i++) {
        if (pc >= mock_cfi_table[i].pc_start && pc <= mock_cfi_table[i].pc_end) {
            return &mock_cfi_table[i];
        }
    }
    return NULL;
}

// 5. 带有 ASCII 树状渲染的 DWARF Unwind 引擎
void do_dwarf_unwind(registers_t *regs) {
    printf("\n[Virtual Unwind] Initiating DWARF (CFI) State Machine Replay...\n");
    printf("==================================================================\n");
    
    int depth = 0;
    while (depth < 5 && regs->pc != 0) {
        // 解析符号与 offset
        uintptr_t offset = 0;
        const char *func_name = resolve_symbol(regs->pc, &offset);

        // 步骤 A：拿着当前状态机的 PC 去查规则手册
        const cfi_row_t *rule = find_cfi_rule(regs->pc);
        
        // 渲染树状层次结构
        for (int i = 0; i < depth; i++) printf("  │  ");
        if (depth > 0) printf("\n");
        for (int i = 0; i < depth; i++) printf("  │  ");
        
        // 打印当前帧的核心信息
        printf("  ├─> [Level %d] %s + 0x%lx\n", depth, func_name, offset);
        
        for (int i = 0; i < depth; i++) printf("  │  ");
        printf("  │   (PC: 0x%lx | SP: 0x%lx | FP: 0x%lx)\n", regs->pc, regs->sp, regs->fp);

        if (!rule) {
            for (int i = 0; i < depth + 1; i++) printf("  │  ");
            printf("\n");
            for (int i = 0; i < depth + 1; i++) printf("  │  ");
            printf("  [!] No CFI rule found for PC 0x%lx. Unwind aborted.\n", regs->pc);
            break;
        }
        
        // 步骤 B：根据规则，计算当前帧的绝对锚点 CFA
        uintptr_t cfa = (rule->cfa_base_reg == 0) ? (regs->sp + rule->cfa_offset) : (regs->fp + rule->cfa_offset);
        
        for (int i = 0; i < depth; i++) printf("  │  ");
        printf("  │   [Rule Hit] CFA = SP + %d => 0x%lx\n", rule->cfa_offset, cfa);

        // 步骤 C：依据 CFA 和规则定义的相对偏移，从内存中读取并“恢复”上一个状态机的核心寄存器
        uintptr_t next_pc = *(uintptr_t*)(cfa + rule->ra_offset_from_cfa);
        uintptr_t next_fp = *(uintptr_t*)(cfa + rule->fp_offset_from_cfa);

        // 依据 CFA 的定义，上一层的 SP 就是当前的 CFA 
        uintptr_t next_sp = cfa; 
        
        // 步骤 D：状态机回退更新
        regs->pc = next_pc;
        regs->sp = next_sp;
        regs->fp = next_fp;
        
        depth++;
    }
    printf("==================================================================\n\n");
}

// 构造崩溃现场内存
uint8_t fake_stack[256];
void setup_fake_environment(registers_t *regs) {
    // 模拟栈底在 fake_stack + 128 的位置
    uintptr_t stack_bottom = (uintptr_t)&fake_stack[128];
    
    // 1. 模拟 func_a 运行时的物理栈帧布局 (CFA = stack_bottom)
    *(uintptr_t*)(stack_bottom - 8)  = 0x0;       // func_a 的返回地址是 0 (起点)
    *(uintptr_t*)(stack_bottom - 16) = 0x9999;  // 原始的老 FP
    
    // func_a 调用 func_b，分配了 16 字节，下一层 CFA = stack_bottom - 16
    uintptr_t cfa_b = stack_bottom - 16;
    *(uintptr_t*)(cfa_b - 8)  = 0x1008; // func_b 的返回地址落在 func_a 的范围内 (0x1000~0x100f)
    *(uintptr_t*)(cfa_b - 16) = 0x8888;
    
    // func_b 调用 func_c，分配了 16 字节，下一层 CFA = cfa_b - 16
    uintptr_t cfa_c = cfa_b - 16;
    *(uintptr_t*)(cfa_c - 8)  = 0x101c; // func_c 的返回地址落在 func_b 的范围内 (0x1010~0x102f)
    *(uintptr_t*)(cfa_c - 16) = 0x7777;
    
    // 2. 当前崩溃发生在 func_c 内部的 0x1050 处
    regs->pc = 0x1050; 
    regs->sp = cfa_c - 32; // 注意这里是32
    regs->fp = 0xDEADBEEF; // 故意写入垃圾值，证明整个恢复过程完全不依赖物理 FP 指针
}

int main() {
    registers_t crashed_regs;
    setup_fake_environment(&crashed_regs);
    do_dwarf_unwind(&crashed_regs);
    return 0;
}
