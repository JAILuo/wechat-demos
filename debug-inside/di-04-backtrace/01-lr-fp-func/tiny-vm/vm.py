import json

class TinyVM:
    def __init__(self):
        # 内存：256 字节，初始为 0
        self.memory = bytearray(256)
        # 通用寄存器：R0, R1, R2
        self.regs = [0, 0, 0]
        # 程序计数器
        self.pc = 0
        # 一个小型指令集（用数字表示）
        self.instructions = []

    def load_program(self, program):
        """将程序（指令列表）加载到内存起始处"""
        self.instructions = program
        for i, instr in enumerate(program):
            self.memory[i] = instr

    def fetch(self):
        """从 PC 指向的内存取指令"""
        instr = self.memory[self.pc]
        self.pc += 1
        return instr

    def execute(self, instr):
        # 方式1：直接判断完整指令
        if instr == 0xFF:      # HALT
            return False

        op = instr >> 4        # 高4位为操作码
        arg = instr & 0x0F     # 低4位为立即数或寄存器索引

        if op == 0x01:         # MOV R0, imm
            self.regs[0] = arg
        elif op == 0x02:       # ADD R0, R1 → R0
            self.regs[0] += self.regs[1]
        elif op == 0x03:       # INC R0
            self.regs[0] += 1
        # 其他指令可以忽略
        return True

    def run(self, steps=None):
        """运行程序，steps=None 表示直到 HALT"""
        cnt = 0
        while True:
            if steps and cnt >= steps:
                break
            instr = self.fetch()
            if not self.execute(instr):
                break
            cnt += 1
        return cnt

    def dump_state(self, filepath):
        """导出当前状态（内存 + 寄存器 + PC）"""
        state = {
            "memory": list(self.memory),
            "regs": self.regs,
            "pc": self.pc
        }
        with open(filepath, "w") as f:
            json.dump(state, f)
        print(f"[*] Dumped state to {filepath}")

    def load_state(self, filepath):
        """从文件恢复状态"""
        with open(filepath, "r") as f:
            state = json.load(f)
        self.memory = bytearray(state["memory"])
        self.regs = state["regs"]
        self.pc = state["pc"]
        print(f"[*] Loaded state from {filepath}")

    def show(self):
        print(f"PC={self.pc}, R0={self.regs[0]}, R1={self.regs[1]}, R2={self.regs[2]}")
        print(f"Memory[0..8]: {self.memory[:10]}")
