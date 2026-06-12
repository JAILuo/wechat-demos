from vm import TinyVM

# 编一段简单的机器码：
# 0x10 : MOV R0, 0     (0x10 表示 op=1, arg=0)
# 0x30 : INC R0        (0x30 表示 op=3, arg=0)
# 0x30 : INC R0        (执行两次 INC)
# 0xFF : HALT
program = [0x10, 0x30, 0x30, 0xFF]

vm = TinyVM()
vm.load_program(program)

print("=== 第一次运行 (直到暂停) ===")
vm.show()
vm.run(steps=2)      # 只执行前两条指令 (MOV + INC)
vm.show()
vm.dump_state("dump.json")

print("\n=== 创建新的虚拟机，从 dump 恢复 ===")
vm2 = TinyVM()
vm2.load_state("dump.json")
vm2.show()

print("\n=== 继续运行剩余指令 ===")
vm2.run()            # 继续执行后面的指令 (INC + HALT)
vm2.show()
