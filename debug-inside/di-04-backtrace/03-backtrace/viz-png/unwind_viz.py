import graphviz

# 通用的节点样式配置
NODE_ATTRS = {
    'shape': 'none', 
    'fontname': 'Consolas, Courier New, monospace',
    'fontsize': '12'
}

def draw_fp_unwind():
    """绘制基于 FP 的古典回溯图 (严格适配 AAPCS64 内存布局)"""
    dot = graphviz.Digraph('FP_Unwind', format='png')
    dot.attr(rankdir='LR', nodesep='0.8', ranksep='1.0')
    dot.attr('node', **NODE_ATTRS)

    # 寄存器节点
    regs_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD BGCOLOR="#E8E8E8"><B>Registers</B></TD></TR>
        <TR><TD>PC: 0x1050</TD></TR>
        <TR><TD>SP: 0x5500</TD></TR>
        <TR><TD PORT="fp" BGCOLOR="#FFF2CC">FP: 0x5510</TD></TR>
    </TABLE>>'''
    dot.node('regs', regs_html)

    # 内存栈节点 (严格从高地址向低地址排列)
    stack_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD COLSPAN="2" BGCOLOR="#E8E8E8"><B>Stack Memory (High to Low)</B></TD></TR>
        
        <TR><TD BGCOLOR="#DAE8FC">0x5538</TD><TD>LR(PC): 0x1005</TD></TR>
        <TR><TD BGCOLOR="#DAE8FC" PORT="f2_base">0x5530</TD><TD PORT="f2_next">Prev FP: 0x5550</TD></TR>
        
        <TR><TD>...</TD><TD>func_b local vars</TD></TR>
        
        <TR><TD BGCOLOR="#D5E8D4">0x5518</TD><TD>LR(PC): 0x1018</TD></TR>
        <TR><TD BGCOLOR="#D5E8D4" PORT="f1_base">0x5510</TD><TD PORT="f1_next">Prev FP: 0x5530</TD></TR>
        
        <TR><TD>...</TD><TD>func_c local vars</TD></TR>
        <TR><TD PORT="sp">0x5500</TD><TD>Current SP</TD></TR>
    </TABLE>>'''
    dot.node('stack', stack_html)

    # 画布连线
    # 1. 当前 FP 寄存器指向 0x5510 (最低地址处的 double-word)
    dot.edge('regs:fp', 'stack:f1_base', color='red', style='bold', label=' 1. Current FP')
    
    # 2. 从 0x5510 里面读出的数据 (f1_next)，指向上一层的 0x5530
    dot.edge('stack:f1_next:e', 'stack:f2_base:w', color='blue', style='bold', label=' 2. Read [FP+0]')
    
    dot.render('unwind_fp', view=False)
    print("[+] FP_Unwind 图表已生成: unwind_fp.png")


def draw_dwarf_unwind():
    """绘制基于 DWARF CFI 的回溯图"""
    dot = graphviz.Digraph('DWARF_Unwind', format='png')
    dot.attr(rankdir='LR', nodesep='0.5', ranksep='1.2')
    dot.attr('node', **NODE_ATTRS)

    regs_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD BGCOLOR="#E8E8E8"><B>Registers</B></TD></TR>
        <TR><TD PORT="pc" BGCOLOR="#FFE6CC">PC: 0x1050</TD></TR>
        <TR><TD PORT="sp">SP: 0x2000</TD></TR>
        <TR><TD><FONT COLOR="red"><S>FP: 0xDEAD (Invalid)</S></FONT></TD></TR>
    </TABLE>>'''
    dot.node('regs', regs_html)

    cfi_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD COLSPAN="4" BGCOLOR="#E8E8E8"><B>CFI Table (.eh_frame)</B></TD></TR>
        <TR><TD><B>PC Range</B></TD><TD><B>CFA Rule</B></TD><TD><B>RA Rule</B></TD><TD><B>FP Rule</B></TD></TR>
        <TR><TD PORT="hit" BGCOLOR="#D5E8D4">1030-10CF</TD><TD PORT="cfa_rule">SP + 32</TD><TD>CFA - 8</TD><TD>CFA - 16</TD></TR>
        <TR><TD>1010-102F</TD><TD>SP + 16</TD><TD>CFA - 8</TD><TD>CFA - 16</TD></TR>
    </TABLE>>'''
    dot.node('cfi', cfi_html)

    stack_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD COLSPAN="2" BGCOLOR="#E8E8E8"><B>Stack Memory (High to Low)</B></TD></TR>
        <TR><TD PORT="cfa" BGCOLOR="#E1D5E7">0x2020</TD><TD><B>Virtual CFA</B> (Anchor)</TD></TR>
        <TR><TD PORT="ra" BGCOLOR="#D5E8D4">0x2018</TD><TD>Saved PC: 0x1018</TD></TR>
        <TR><TD PORT="fp" BGCOLOR="#D5E8D4">0x2010</TD><TD>Saved FP: 0x8888</TD></TR>
        <TR><TD>0x2000</TD><TD>Current SP</TD></TR>
    </TABLE>>'''
    dot.node('stack', stack_html)

    dot.edge('regs:pc', 'cfi:hit', color='blue', label=' 1. Lookup Rule')
    dot.edge('cfi:cfa_rule', 'stack:cfa', color='red', label=' 2. Calc CFA')
    dot.edge('stack:cfa', 'stack:ra', color='green', style='dashed', label=' 3. Offset')
    
    dot.render('unwind_dwarf', view=False)
    print("[+] DWARF_Unwind 图表已生成: unwind_dwarf.png")


def draw_orc_unwind():
    """绘制基于 ORC 的内核级回溯图"""
    dot = graphviz.Digraph('ORC_Unwind', format='png')
    dot.attr(rankdir='LR', nodesep='0.5', ranksep='1.0')
    dot.attr('node', **NODE_ATTRS)

    regs_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD BGCOLOR="#E8E8E8"><B>Registers</B></TD></TR>
        <TR><TD PORT="pc" BGCOLOR="#FFE6CC">PC: 0x2060</TD></TR>
        <TR><TD PORT="sp">SP: 0x9000</TD></TR>
    </TABLE>>'''
    dot.node('regs', regs_html)

    orc_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD COLSPAN="4" BGCOLOR="#E8E8E8"><B>ORC Table (Sorted Array)</B></TD></TR>
        <TR><TD><B>PC</B></TD><TD><B>SP_Off</B></TD><TD><B>BP_Off</B></TD><TD><B>Type</B></TD></TR>
        <TR><TD>0x2000</TD><TD>+8</TD><TD>-8</TD><TD>0</TD></TR>
        <TR><TD PORT="hit" BGCOLOR="#D5E8D4">&lt;= 0x2060</TD><TD PORT="sp_off">+256</TD><TD>0</TD><TD PORT="type"><B>1 (Intr)</B></TD></TR>
        <TR><TD>0x2080</TD><TD>+32</TD><TD>-16</TD><TD>0</TD></TR>
    </TABLE>>'''
    dot.node('orc', orc_html)

    stack_html = '''<
    <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
        <TR><TD COLSPAN="2" BGCOLOR="#E8E8E8"><B>Kernel Stack (High to Low)</B></TD></TR>
        <TR><TD PORT="cfa" BGCOLOR="#E1D5E7">0x9100</TD><TD><B>Next Frame CFA</B></TD></TR>
        <TR><TD ROWSPAN="3" PORT="pt_regs" BGCOLOR="#F8CECC">0x9000 ~ 0x90FF</TD><TD><B>pt_regs</B> struct</TD></TR>
        <TR><TD>(Full CPU Context)</TD></TR>
        <TR><TD>Saved across interrupt</TD></TR>
    </TABLE>>'''
    dot.node('stack', stack_html)

    dot.edge('regs:pc', 'orc:hit', color='blue', label=' 1. Binary Search')
    dot.edge('orc:sp_off', 'stack:cfa', color='red', label=' 2. SP + 256')
    dot.edge('orc:type', 'stack:pt_regs', color='purple', style='dashed', label=' 3. Check pt_regs')

    dot.render('unwind_orc', view=False)
    print("[+] ORC_Unwind 图表已生成: unwind_orc.png")


if __name__ == '__main__':
    draw_fp_unwind()
    draw_dwarf_unwind()
    draw_orc_unwind()
