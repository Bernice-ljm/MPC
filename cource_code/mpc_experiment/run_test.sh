#!/bin/bash

# ======================
# 参数检查
# ======================
if [ $# -ne 2 ]; then
    echo "Usage: $0 <executable_name> <party_count>"
    echo "Example: $0 net_io_channel_test 4"
    exit 1
fi

EXECUTABLE_NAME=$1  # 可执行文件名
PARTY_COUNT=$2      # 参与方总数

# ======================
# 测试脚本开始
# ======================

# 创建log目录（如果不存在）
mkdir -p log

# 清理旧的日志文件
rm -f log/party_*.log

# 动态生成日志文件名列表
log_files=""
for ((i=0; i<PARTY_COUNT; i++)); do
    if [ $i -eq 0 ]; then
        log_files="log/party_$i.log"
    else
        log_files="$log_files, log/party_$i.log"
    fi
done
echo "Logs will be saved to: $log_files"

# 启动进程数组
pids=()

# 使用循环启动所有进程
for ((i=0; i<PARTY_COUNT; i++)); do
    ./build/$EXECUTABLE_NAME $i $PARTY_COUNT > log/party_$i.log 2>&1 &
    pids[$i]=$!
done

# 显示启动的进程ID
echo "Started processes:"
for ((i=0; i<PARTY_COUNT; i++)); do
    echo "  Party $i: PID ${pids[$i]}"
done

echo "Waiting for test to complete..."
echo "If processes get stuck, use 'kill -9 <pid>' to terminate and free up ports."

# 等待所有进程完成
for ((i=0; i<PARTY_COUNT; i++)); do
    wait ${pids[$i]}
done

echo "All processes completed. Check log files for results."
echo "Test completed with $PARTY_COUNT parties"