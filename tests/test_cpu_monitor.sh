#!/bin/bash

echo "开始CPU监控测试..."

echo "1. 查看当前CPU使用率："
dmesg | grep "CPU: util" | tail -1

echo -e "\n2. 创建CPU负载（5秒）..."
timeout 5s yes > /dev/null &
PID=$!

sleep 6

echo -e "\n3. 查看负载期间的监控数据："
dmesg | grep "CPU: util" | tail -3

echo -e "\n4. 查看是否检测到异常："
dmesg | grep "anomaly" | tail -2

echo -e "\n5. 查看监控统计："
echo "监控周期数: $(dmesg | grep -c 'Performance data collected')"
echo "分析周期数: $(dmesg | grep -c 'Analysis work executed')"

echo -e "\nCPU监控测试完成！"
