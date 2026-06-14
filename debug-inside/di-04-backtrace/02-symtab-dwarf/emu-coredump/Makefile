# Makefile

# 1. 工具链配置
CROSS_COMPILE ?= aarch64-linux-gnu-
CC      := $(CROSS_COMPILE)gcc
STRIP   := $(CROSS_COMPILE)strip
OBJCOPY := $(CROSS_COMPILE)objcopy

# QEMU 模拟器配置
QEMU    := qemu-aarch64
SYSROOT := /usr/aarch64-linux-gnu

# 2. 目录与文件配置
SRC_DIR := src
INC_DIR := include
OBJ_DIR := obj

SRCS    := $(wildcard $(SRC_DIR)/*.c)
OBJS    := $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

# 输出产物定义
TARGET_FULL     := soc_firmware.elf          # 包含所有信息的完整未剥离版本（不下发）
TARGET_DEBUG    := soc_firmware.debug        # 纯粹的独立调试信息文件
TARGET_STRIPPED := soc_firmware_stripped     # 最终放进设备运行的版本（带 debuglink）

# 3. 编译选项 (CFLAGS)
CFLAGS  := -I$(INC_DIR) -g -O2 -Wall -Wextra -no-pie

# 4. 伪目标定义
.PHONY: all clean size run gdb check-link

.DEFAULT_GOAL := run
all: $(TARGET_FULL) $(TARGET_DEBUG) $(TARGET_STRIPPED) size

# 5. 构建规则
# [步骤 1] 链接出包含完整 DWARF 信息的 ELF 文件
$(TARGET_FULL): $(OBJS)
	@echo "[+] 1. Linking full ELF target: $@"
	$(CC) $(CFLAGS) $(OBJS) -o $@

# [步骤 2] 把完整的调试信息单独抽离出来，生成 .debug 文件
$(TARGET_DEBUG): $(TARGET_FULL)
	@echo "[+] 2. Extracting debug information to: $@"
	$(OBJCOPY) --only-keep-debug $< $@

# [步骤 3] 剥离可执行文件，并植入指向 .debug 文件的软链接和 CRC 校验
$(TARGET_STRIPPED): $(TARGET_FULL) $(TARGET_DEBUG)
	@echo "[+] 3. Simulating production release: Stripping and adding debuglink..."
	$(STRIP) -s $< -o $@
	$(OBJCOPY) --add-gnu-debuglink=$(TARGET_DEBUG) $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@echo "[+] Compiling: $< -> $@"
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR):
	@mkdir -p $(OBJ_DIR)

# 6. 验证 Debuglink
check-link: $(TARGET_STRIPPED)
	@echo "--------------------------------------------------------"
	@echo "[+] Checking .gnu_debuglink section in the stripped binary:"
	@readelf -x .gnu_debuglink $(TARGET_STRIPPED) || echo "[-] No debuglink found!"
	@echo "--------------------------------------------------------"

# 7. QEMU 运行与 Coredump 抓取
run: $(TARGET_STRIPPED)
	@echo "--------------------------------------------------------"
	@echo "[+] Running STRIPPED binary under QEMU to generate coredump..."
	@echo "--------------------------------------------------------"
	@bash -c "ulimit -c unlimited && $(QEMU) -L $(SYSROOT) ./$(TARGET_STRIPPED)" || true
	@echo "[+] Checking for generated core files:"
	@ls -lh *.core 2>/dev/null || echo "[-] No core file found."

# 8. GDB 离线验尸
# 现在只需要传入 stripped 固件，GDB 会自动顺着 debuglink 找到 .debug 文件！
debug: $(TARGET_STRIPPED)
	@CORE_FILE=$$(ls *.core 2>/dev/null | head -n 1); \
	if [ -z "$$CORE_FILE" ]; then \
		echo "[-] Error: No core dump found!"; \
	else \
		echo "[+] Launching GDB on stripped binary (GDB will auto-load $(TARGET_DEBUG))"; \
		gdb-multiarch -q ./$< -c $$CORE_FILE; \
	fi

# 9. 辅助工具
size: $(TARGET_FULL) $(TARGET_DEBUG) $(TARGET_STRIPPED)
	@echo "--------------------------------------------------------"
	@echo "[+] Build complete. Comparing file sizes:"
	@ls -lhu $(TARGET_FULL) $(TARGET_DEBUG) $(TARGET_STRIPPED)
	@echo "--------------------------------------------------------"

clean:
	@echo "[+] Cleaning old builds and core files..."
	rm -rf $(OBJ_DIR) $(TARGET_FULL) $(TARGET_DEBUG) $(TARGET_STRIPPED) core core.* *.core
