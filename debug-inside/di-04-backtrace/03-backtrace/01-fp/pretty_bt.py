import gdb

class PrettyBacktrace(gdb.Command):
    """
    Custom Hierarchical Frame Pointer Unwinder.
    Usage: pretty_bt
    """
    def __init__(self):
        # 注册一个自定义的 GDB 命令：pretty_bt
        super(PrettyBacktrace, self).__init__("pretty_bt", gdb.COMMAND_USER)

    def invoke(self, arg, from_tty):
        print("\n[Host-Side Python Unwinder] Reconstructing State Machine Hierarchy...")
        print("=" * 66)
        
        # 获取最深处的（当前崩溃的）栈帧
        frame = gdb.newest_frame()
        depth = 0
        
        while frame is not None:
            # 提取信息
            pc = frame.pc()
            func_name = frame.name() if frame.name() else "<unknown>"
            
            # 尝试读取底层的物理寄存器信息
            try:
                # 获取该帧的栈指针 (CFA) 和 FP (x29/rbp)
                sp = frame.read_register("sp")
                
                # 兼容 ARMv8 和 x86_64
                fp_reg_name = "x29" if "aarch64" in gdb.execute("show architecture", to_string=True) else "rbp"
                fp = frame.read_register(fp_reg_name)
            except:
                sp = "N/A"
                fp = "N/A"

            # 打印缩进树状结构
            indent = "  │  " * depth
            if depth > 0:
                print(indent)
                
            print(f"{indent}  ├─> [Level {depth}] \033[1;32m{func_name}\033[0m")
            print(f"{indent}  │   (PC: {hex(pc)} | FP: {fp} | SP: {sp})")
            
            # 进入上一层栈帧 (相当于 C 语言里的 fp = fp->prev_fp)
            frame = frame.older()
            depth += 1
            
        print("=" * 66 + "\n")

# 实例化命令
PrettyBacktrace()
