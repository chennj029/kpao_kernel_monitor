# KPAO - Kernel Performance Adaptive Optimizer
# Makefile for building the kernel module
#
# Author: [Your Name]
# Date: 2024

# 模块名称
MODULE_NAME := kpao

# 内核目录 - 需要根据实际情况调整
KERNEL_DIR := /lib/modules/$(shell uname -r)/build
# 如果使用下载的内核源码，则使用：
# KERNEL_DIR := /root/linux-6.6

# 当前目录
PWD := $(shell pwd)

# 模块源文件
obj-m += $(MODULE_NAME).o

# 源文件列表
$(MODULE_NAME)-objs := src/core/kpao_main.o \
                       src/core/kpao_init.o \
                       src/monitor/cpu_monitor.o \
                       src/monitor/memory_monitor.o \
                       src/monitor/io_monitor.o \
                       src/monitor/network_monitor.o \
                       src/analysis/analyzer.o \
                       src/analysis/anomaly_detector.o \
                       src/optimizer/memory_tuner.o \
                       src/optimizer/scheduler_tuner.o \
                       src/optimizer/io_tuner.o \
                       src/interface/proc_if.o \
                       src/interface/sysfs_if.o

# 编译标志
ccflags-y := -I$(src)/include -DKPAO_DEBUG

# 默认目标
all:
	@echo "Building KPAO kernel module..."
	$(MAKE) -C $(KERNEL_DIR) M=$(PWD) modules
	@echo "Build completed successfully!"

# 清理编译文件
clean:
	@echo "Cleaning build files..."
	$(MAKE) -C $(KERNEL_DIR) M=$(PWD) clean
	rm -f modules.order Module.symvers
	find . -name "*.o" -delete
	find . -name "*.ko" -delete
	find . -name "*.mod" -delete
	find . -name "*.mod.c" -delete
	find . -name ".*.cmd" -delete
	find . -name "*.markers" -delete
	rm -rf .tmp_versions/
	@echo "Clean completed!"

# 安装模块（需要root权限）
install: all
	@echo "Installing KPAO module..."
	sudo insmod $(MODULE_NAME).ko
	@echo "Module installed successfully!"
	@echo "Check dmesg for initialization messages."

# 卸载模块（需要root权限）
uninstall:
	@echo "Uninstalling KPAO module..."
	sudo rmmod $(MODULE_NAME) || true
	@echo "Module uninstalled successfully!"

# 重新安装（先卸载再安装）
reinstall: uninstall install

# 查看模块信息
info:
	@echo "Module information:"
	@modinfo $(MODULE_NAME).ko 2>/dev/null || echo "Module not built yet"

# 查看模块是否已加载
status:
	@echo "Module status:"
	@lsmod | grep $(MODULE_NAME) || echo "Module not loaded"

# 查看内核消息
logs:
	@echo "Recent kernel messages:"
	@dmesg | tail -20 | grep -E "(KPAO|$(MODULE_NAME))" || echo "No KPAO messages found"

# 开发辅助目标
dev: clean all
	@echo "Development build completed"

# 生成tags文件（用于代码导航）
tags:
	@echo "Generating ctags..."
	@ctags -R --languages=C --exclude=.git .
	@echo "Tags generated successfully!"

# 代码格式检查
checkpatch:
	@echo "Running kernel checkpatch..."
	@if [ -f $(KERNEL_DIR)/../source/scripts/checkpatch.pl ]; then \
		$(KERNEL_DIR)/../source/scripts/checkpatch.pl --no-tree --file src/core/*.c; \
	else \
		echo "checkpatch.pl not found, skipping..."; \
	fi

# 显示帮助信息
help:
	@echo "KPAO Kernel Module Makefile"
	@echo ""
	@echo "Available targets:"
	@echo "  all          - Build the kernel module"
	@echo "  clean        - Remove build files"
	@echo "  install      - Build and install module (requires root)"
	@echo "  uninstall    - Uninstall module (requires root)"  
	@echo "  reinstall    - Uninstall and reinstall module"
	@echo "  info         - Show module information"
	@echo "  status       - Check if module is loaded"
	@echo "  logs         - Show recent kernel messages"
	@echo "  dev          - Development build (clean + build)"
	@echo "  tags         - Generate ctags file"
	@echo "  checkpatch   - Run kernel code style checker"
	@echo "  help         - Show this help"
	@echo ""
	@echo "Environment variables:"
	@echo "  KERNEL_DIR   - Path to kernel build directory"
	@echo "                 Default: /lib/modules/$(shell uname -r)/build"

.PHONY: all clean install uninstall reinstall info status logs dev tags checkpatch help