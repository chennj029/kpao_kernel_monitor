/* KPAO - Kernel Performance Adaptive Optimizer
 * 
 * 类型定义文件 - 定义了模块使用的所有数据结构
 * 
 * Author: [Your Name]
 * Date: 2024
 * License: GPL v2
 */

#ifndef _KPAO_TYPES_H
#define _KPAO_TYPES_H

#include <linux/types.h>
#include <linux/time64.h>

/* ========== 性能数据结构 ========== */

/* CPU性能数据 */
struct kpao_cpu_data {
    u64 user_time;          /* 用户态时间 */
    u64 system_time;        /* 系统态时间 */
    u64 idle_time;          /* 空闲时间 */
    u64 iowait_time;        /* I/O等待时间 */
    u64 irq_time;           /* 硬中断时间 */
    u64 softirq_time;       /* 软中断时间 */
    u64 steal_time;         /* 虚拟化steal时间 */
    u64 guest_time;         /* 客户机时间 */
    
    u32 load_avg_1min;      /* 1分钟负载平均值(千分比) */
    u32 load_avg_5min;      /* 5分钟负载平均值 */
    u32 load_avg_15min;     /* 15分钟负载平均值 */
    u32 nr_running;         /* 运行中进程数 */
    u32 nr_blocked;         /* 阻塞进程数 */
    u32 context_switches;   /* 上下文切换次数 */
    u32 interrupts;         /* 中断次数 */
    u32 utilization;        /* CPU使用率(千分比) */
    u32 avg_frequency;      /* 平均频率(MHz) */
    
    /* 每CPU统计 */
    u32 nr_cpus;            /* CPU数量 */
    u32 online_cpus;        /* 在线CPU数量 */
};

/* 内存性能数据 */
struct kpao_memory_data {
    u64 total;              /* 总内存 */
    u64 free;               /* 空闲内存 */
    u64 available;          /* 可用内存 */
    u64 buffers;            /* 缓冲区 */
    u64 cached;             /* 页面缓存 */
    u64 active;             /* 活跃内存 */
    u64 inactive;           /* 非活跃内存 */
    u64 dirty;              /* 脏页 */
    u64 writeback;          /* 回写页 */
    u32 pgfaults;           /* 页面错误 */
    u32 pgmajfaults;        /* 主页面错误 */
    u32 pgpgin;             /* 页面换入 */
    u32 pgpgout;            /* 页面换出 */
    u32 allocstall;         /* 内存分配停顿 */
    u32 oom_kills;          /* OOM杀死次数 */
};

/* I/O性能数据 */
struct kpao_io_data {
    u64 read_bytes;         /* 读取字节数 */
    u64 write_bytes;        /* 写入字节数 */
    u32 read_ops;           /* 读操作次数 */
    u32 write_ops;          /* 写操作次数 */
    u32 avg_queue_size;     /* 平均队列大小 */
    u32 avg_request_size;   /* 平均请求大小 */
    u32 avg_service_time;   /* 平均服务时间(us) */
    u32 utilization;        /* 利用率(千分比) */
};

/* 网络性能数据 */
struct kpao_network_data {
    u64 rx_bytes;           /* 接收字节数 */
    u64 tx_bytes;           /* 发送字节数 */
    u32 rx_packets;         /* 接收包数 */
    u32 tx_packets;         /* 发送包数 */
    u32 rx_errors;          /* 接收错误 */
    u32 tx_errors;          /* 发送错误 */
    u32 rx_dropped;         /* 接收丢弃 */
    u32 tx_dropped;         /* 发送丢弃 */
    u32 collisions;         /* 冲突数 */
};

/* 综合性能数据 */
struct kpao_perf_data {
    struct timespec64 timestamp;        /* 时间戳 */
    struct kpao_cpu_data cpu;          /* CPU数据 */
    struct kpao_memory_data memory;    /* 内存数据 */
    struct kpao_io_data io;            /* I/O数据 */
    struct kpao_network_data network;  /* 网络数据 */
    
    /* 衍生指标 */
    u32 cpu_utilization;    /* CPU利用率(千分比) */
    u32 memory_pressure;    /* 内存压力(千分比) */
    u32 io_pressure;        /* I/O压力(千分比) */
    u32 overall_score;      /* 总体性能评分(0-1000) */
};

/* ========== 分析结果结构 ========== */

/* 性能异常类型 */
enum kpao_anomaly_type {
    KPAO_ANOMALY_NONE = 0,
    KPAO_ANOMALY_CPU_HIGH,      /* CPU使用率过高 */
    KPAO_ANOMALY_MEM_LOW,       /* 内存不足 */
    KPAO_ANOMALY_IO_BOTTLENECK, /* I/O瓶颈 */
    KPAO_ANOMALY_LOAD_HIGH,     /* 负载过高 */
    KPAO_ANOMALY_THRASHING,     /* 内存颠簸 */
    KPAO_ANOMALY_MAX
};

/* 性能瓶颈识别 */
struct kpao_bottleneck {
    enum kpao_anomaly_type type;
    u32 severity;           /* 严重程度(0-100) */
    char description[128];  /* 描述信息 */
    u32 confidence;         /* 置信度(0-100) */
};

/* 分析结果 */
struct kpao_analysis_result {
    struct timespec64 timestamp;
    
    /* 异常检测 */
    struct kpao_bottleneck bottlenecks[8];
    u32 bottleneck_count;
    
    /* 趋势分析 */
    s32 cpu_trend;          /* CPU使用趋势(-100到100) */
    s32 memory_trend;       /* 内存使用趋势 */
    s32 io_trend;           /* I/O使用趋势 */
    
    /* 预测 */
    u32 predicted_score;    /* 预测性能评分 */
    u32 recommendation;     /* 推荐操作掩码 */
};

/* ========== 配置与调优结构 ========== */

/* 监控阈值 */
struct kpao_thresholds {
    u32 cpu_high_threshold;     /* CPU高使用率阈值 */
    u32 memory_low_threshold;   /* 内存低阈值 */
    u32 io_high_threshold;      /* I/O高使用率阈值 */
    u32 load_high_threshold;    /* 负载高阈值 */
};

/* 调优动作类型 */
enum kpao_tune_action_type {
    KPAO_TUNE_NONE = 0,
    KPAO_TUNE_VM_SWAPPINESS,    /* 调整内存交换积极性 */
    KPAO_TUNE_VM_DIRTY_RATIO,   /* 调整脏页比例 */
    KPAO_TUNE_SCHED_LATENCY,    /* 调整调度延迟 */
    KPAO_TUNE_IO_SCHEDULER,     /* 调整I/O调度器 */
    KPAO_TUNE_MAX
};

/* 调优动作记录 */
struct kpao_tune_action {
    struct timespec64 timestamp;
    enum kpao_tune_action_type type;
    u32 old_value;
    u32 new_value;
    char reason[64];
    u32 effectiveness;      /* 效果评估(0-100) */
};

/* 调优参数 */
struct kpao_tune_params {
    u32 vm_swappiness_min;      /* swappiness最小值 */
    u32 vm_swappiness_max;      /* swappiness最大值 */
    u32 vm_dirty_ratio_min;     /* 脏页比例最小值 */
    u32 vm_dirty_ratio_max;     /* 脏页比例最大值 */
    u32 tune_interval;          /* 调优间隔(秒) */
    bool conservative_mode;     /* 保守模式 */
};

/* ========== 配置结构 ========== */

/* 全局配置 */
struct kpao_config {
    u32 monitor_interval;       /* 监控间隔(ms) */
    u32 analysis_interval;      /* 分析间隔(s) */
    u32 history_size;           /* 历史数据大小 */
    
    struct kpao_thresholds thresholds;
    struct kpao_tune_params tune_params;
    
    /* 功能开关 */
    bool enable_cpu_monitor;
    bool enable_memory_monitor;
    bool enable_io_monitor;
    bool enable_network_monitor;
    bool enable_auto_tune;
    bool enable_logging;
};

/* ========== 统计信息结构 ========== */

/* 全局统计 */
struct kpao_global_stats {
    struct timespec64 start_time;   /* 模块启动时间 */
    atomic64_t monitor_cycles;      /* 监控周期数 */
    atomic64_t analysis_cycles;     /* 分析周期数 */
    atomic64_t tune_actions;        /* 调优动作数 */
    atomic64_t anomalies_detected;  /* 检测到的异常数 */
    
    /* 接口统计 */
    atomic64_t proc_reads;
    atomic64_t sysfs_reads;
    atomic64_t sysfs_writes;
    
    /* 性能统计 */
    u64 avg_monitor_time_ns;    /* 平均监控时间 */
    u64 avg_analysis_time_ns;   /* 平均分析时间 */
    u64 max_monitor_time_ns;    /* 最大监控时间 */
    u64 max_analysis_time_ns;   /* 最大分析时间 */
};

#endif /* _KPAO_TYPES_H */