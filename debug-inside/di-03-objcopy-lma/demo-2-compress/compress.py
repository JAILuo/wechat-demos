#!/usr/bin/env python3
# compress.py - 模拟 LZ4 对全零数据极高压缩率的微型算法
import sys

def compress(in_file, out_file):
    data = open(in_file, "rb").read()
    out = bytearray()
    i = 0
    while i < len(data):
        if data[i] == 0:
            # 遇到 0，统计连续 0 的个数 (最多 255)
            count = 0
            while i < len(data) and data[i] == 0 and count < 255:
                count += 1
                i += 1
            out.extend([0x00, count]) # 0x00 表示后面是零的个数
        else:
            # 遇到非 0，统计连续非 0 个数 (最多 255)
            count = 0
            start = i
            while i < len(data) and data[i] != 0 and count < 255:
                count += 1
                i += 1
            out.extend([count])       # 非 0 数字表示后面跟着几个有效字节
            out.extend(data[start:i])
            
    open(out_file, "wb").write(out)
    print(f"[Host] Compressed {len(data)} bytes to {len(out)} bytes!")

if __name__ == "__main__":
    compress(sys.argv[1], sys.argv[2])
