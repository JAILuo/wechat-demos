#!/bin/bash

cat /tmp/bt.txt | grep -o '0x[0-9a-fA-F]\+' | sort -u | grep -v '0x0000000000000000' | while read ADDR; do
    LINE=$(aarch64-linux-gnu-addr2line -e ./vuln -f -C $ADDR)
    
    if ! echo "$LINE" | grep -q '??'; then
        # 高效拆分（使用内置 read 避免多次管道）
        FUNC=$(echo "$LINE" | head -1)
        LOC=$(echo "$LINE" | tail -1)
        FILE=$(basename "$LOC")
        
        # 检查终端是否支持颜色（可选）
        if [ -t 1 ]; then
            # 终端环境 -> 带颜色
            echo -e "\033[1;33m$ADDR\033[0m -> \033[1;32m$FUNC\033[0m at \033[1;36m$FILE\033[0m"
        else
            # 重定向到文件或管道 -> 纯文本
            echo "$ADDR -> $FUNC (at $FILE)"
        fi
    fi
done
