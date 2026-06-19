#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

// 1. 模拟处理器上下文
// 注意：相比 DWARF 需要维护数十个寄存器，ORC 只关心 3 个核心寄存器
typedef struct {
    uintptr_t pc;
    uintptr_t sp;
} regs_t;

// 2. ORC 表结构 (极致压缩：摒弃了 DWARF 虚拟机)
// 内核只需要知道 "SP/FP/RA 在哪里"，不需要通用表达式求值
typedef struct {
    uintptr_t pc;           // 指令地址（实际存储为 PC-relative 压缩值）
    int16_t sp_offset;      // SP 恢复：直接加法，无字节码解析
    int16_t bp_offset;      // FP 恢复：直接加法
    uint8_t sp_reg:4;       // 基址寄存器：SP/FP/PREV_SP/UNDEFINED
    uint8_t type:2;         // 0=CALL, 1=REGS（中断上下文 pt_regs）
} orc_entry_t;

// 按 PC 严格排序的 ORC 表 (编译期生成，运行时只读)
// 相比 DWARF 的 CIE/FDE 嵌套结构，这是纯扁平数组，极致缓存友好
static const orc_entry_t mock_orc_table[] = {
    // sys_read: 普通函数调用，SP 偏移 16，FP 在 CFA-16
    { .pc = 0x1000, .sp_offset = 16,  .bp_offset = -16, .sp_reg = 0, .type = 0 },
    // do_IRQ: 中断帧！type=1 表示栈上保存了 256 字节的 pt_regs
    // 这是 ORC 相比 DWARF 的关键优化：直接识别中断上下文
    // 注意是：256(pt_regs)/中断 + 32(局部栈帧) = 288
    { .pc = 0x2000, .sp_offset = 288, .bp_offset = -16, .sp_reg = 0, .type = 1 },
    // driver_bug: 底层驱动函数
    { .pc = 0x3000, .sp_offset = 32,  .bp_offset = -16, .sp_reg = 0, .type = 0 },
};
#define ORC_TABLE_SIZE (sizeof(mock_orc_table) / sizeof(mock_orc_table[0]))

// ================= 内核符号表模拟 =================
typedef struct {
    uintptr_t addr_start;
    uintptr_t addr_end;
    const char *func_name;
} symbol_t;

static const symbol_t mock_symtab[] = {
    { 0x1000, 0x1050, "sys_read" },
    { 0x2000, 0x2050, "do_IRQ" },
    { 0x3000, 0x3050, "driver_bug" }
};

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
// ===================================================

// O(log N) 极速二分查找：在不触发任何虚拟机指令的情况下定位规则
// 对比 DWARF：需要解析 CIE/FDE 头，执行 CFA 程序字节码
const orc_entry_t* orc_find_entry(uintptr_t pc) {
    int left = 0, right = ORC_TABLE_SIZE - 1;
    const orc_entry_t *found = NULL;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        // ORC 的查找逻辑：纯整数比较，无变长编码解析
        if (mock_orc_table[mid].pc <= pc) {
            found = &mock_orc_table[mid]; // 命中最后一个小于等于当前 PC 的规则
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }
    return found;
}

// 带有 ASCII 树状渲染的内核 ORC Unwinder
void do_orc_unwind(regs_t *regs) {
    printf("\n[Kernel Panic] Initiating ORC Extreme-Speed Unwinder...\n");
    printf("==================================================================\n");
    
    int depth = 0;
    while (depth < 5 && regs->pc != 0) {
        uintptr_t offset = 0;
        const char *func_name = resolve_symbol(regs->pc, &offset);
        const orc_entry_t *entry = orc_find_entry(regs->pc);

        // 渲染树状缩进
        for (int i = 0; i < depth; i++) printf("  │  ");
        if (depth > 0) printf("\n");
        for (int i = 0; i < depth; i++) printf("  │  ");
        
        // 【核心视觉高亮】：检测到中断帧！
        // ORC 的 type 字段直接区分中断上下文，无需像 DWARF 那样解析复杂的状态
        if (entry && entry->type == 1) {
            printf("  ├─> [Level %d] %s + 0x%lx  <-- [⚠️ INTERRUPT: pt_regs Detected!]\n", depth, func_name, offset);
        } else {
            printf("  ├─> [Level %d] %s + 0x%lx\n", depth, func_name, offset);
        }
        
        for (int i = 0; i < depth; i++) printf("  │  ");
        printf("  │   (PC: 0x%lx | SP: 0x%lx)\n", regs->pc, regs->sp);

        if (!entry) {
            for (int i = 0; i < depth + 1; i++) printf("  │  ");
            printf("\n");
            for (int i = 0; i < depth + 1; i++) printf("  │  ");
            printf("  [!] ORC Table miss at PC 0x%lx. System Halted.\n", regs->pc);
            break;
        }

        // ORC 极简查表算法：只有加法，没有解析器
        // 对比 DWARF 的 execute_cfa_program()：无字节码循环，无状态机维护
        uintptr_t cfa = regs->sp + entry->sp_offset;

        for (int i = 0; i < depth; i++) printf("  │  ");
        printf("  │   [ORC Hit] CFA = SP + %d => 0x%lx\n", entry->sp_offset, cfa);

        uintptr_t next_pc;
        // 【核心修复】：如果是中断帧，必须去 pt_regs 的深处把 PC 挖出来！
        if (entry->type == 1) {
            // 中断发生前，SP 位于 CFA。随后压入了 256 字节的 pt_regs。
            // 按照我们的 setup 模拟，被打断的 PC 存在 pt_regs 的底部，即 (cfa - 256 - 8)
            next_pc = *(uintptr_t*)(cfa - 256 - 8);
            for (int i = 0; i < depth; i++) printf("  │  ");
            printf("  │   [Hardware Magic] Decoding PC from pt_regs...\n");
        } else {
            // 普通函数，PC 存在 CFA - 8
            next_pc = *(uintptr_t*)(cfa - 8);
        }

        uintptr_t next_sp = cfa;
        
        // 状态机极速回退
        regs->pc = next_pc;
        regs->sp = next_sp;
        depth++;
    }
    printf("==================================================================\n\n");
}

// 模拟极其复杂的内核崩溃现场（带有硬件中断介入）
uint8_t fake_kernel_stack[1024];

void setup_kernel_environment(regs_t *regs) {
    uintptr_t stack_bottom = (uintptr_t)&fake_kernel_stack[1024];
    
    // 1. 用户态发起系统调用，进入内核态的 sys_read
    // 栈布局：RA | FP | 局部变量...
    uintptr_t cfa_sys_read = stack_bottom;
    *(uintptr_t*)(cfa_sys_read - 8) = 0x0; 

    // 2. 硬件中断突然打断了 sys_read！
    // 内核将整个 CPU 上下文 (pt_regs) 压入栈中，消耗了 256 字节。进入 do_IRQ。
    // 这是 ORC type=1（REGS）的场景：不是普通函数调用，而是中断保存
    uintptr_t cfa_irq = cfa_sys_read - 256; 
    *(uintptr_t*)(cfa_irq - 8) = 0x1024; // 被打断的地址：落在 sys_read 范围内

    // 3. do_IRQ 处理时，调用到了有 Bug 的底层驱动
    uintptr_t cfa_bug = cfa_irq - 32;
    *(uintptr_t*)(cfa_bug - 8) = 0x2018; // 返回地址：落在 do_IRQ 范围内

    // 4. 当前崩溃定格在 driver_bug 内部的 0x3010
    regs->pc = 0x3010; 
    regs->sp = cfa_bug - 32; // driver_bug 自身消耗了 32 字节
}

int main() {
    regs_t crashed_regs;
    setup_kernel_environment(&crashed_regs);
    do_orc_unwind(&crashed_regs);
    return 0;
}
