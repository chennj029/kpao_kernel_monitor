#include "../../include/kpao.h"
#include <linux/sched/loadavg.h>
#include <linux/kernel_stat.h>

/* 上次采样的CPU统计 */
static u64 prev_total_time = 0;
static u64 prev_idle_time = 0;
static bool cpu_first_sample = true;

/* 获取CPU使用率 - 简化版本 */
static u32 calculate_cpu_utilization(void)
{
    u64 total_time = 0, idle_time = 0;
    u64 total_diff, idle_diff;
    u32 utilization = 0;
    int cpu;
    
    /* 遍历所有CPU获取时间统计 */
    for_each_possible_cpu(cpu) {
        struct kernel_cpustat kcpustat = kcpustat_cpu(cpu);
        
        total_time += kcpustat.cpustat[CPUTIME_USER];
        total_time += kcpustat.cpustat[CPUTIME_NICE];
        total_time += kcpustat.cpustat[CPUTIME_SYSTEM];
        total_time += kcpustat.cpustat[CPUTIME_IDLE];
        total_time += kcpustat.cpustat[CPUTIME_IOWAIT];
        total_time += kcpustat.cpustat[CPUTIME_IRQ];
        total_time += kcpustat.cpustat[CPUTIME_SOFTIRQ];
        total_time += kcpustat.cpustat[CPUTIME_STEAL];
        
        idle_time += kcpustat.cpustat[CPUTIME_IDLE];
        idle_time += kcpustat.cpustat[CPUTIME_IOWAIT];
    }
    
    /* 计算相对于上次的使用率 */
    if (!cpu_first_sample && total_time > prev_total_time) {
        total_diff = total_time - prev_total_time;
        idle_diff = idle_time - prev_idle_time;
        
        if (total_diff > 0) {
            utilization = ((total_diff - idle_diff) * 1000) / total_diff;
        }
    } else {
        cpu_first_sample = false;
    }
    
    /* 保存当前值供下次使用 */
    prev_total_time = total_time;
    prev_idle_time = idle_time;
    
    return utilization;
}

/* 获取负载平均值 */
static void get_load_averages(struct kpao_cpu_data *cpu_data)
{
    /* 使用简化的负载计算，避免get_avenrun函数 */
    cpu_data->load_avg_1min = 0;   /* 暂时设为0 */
    cpu_data->load_avg_5min = 0;
    cpu_data->load_avg_15min = 0;
    
    /* TODO: 后续可以通过读取/proc/loadavg或其他方式实现 */
    kpao_debug("Load averages temporarily disabled\n");
}

/* 主要的CPU数据收集函数 */
void kpao_collect_cpu_data(struct kpao_cpu_data *cpu_data)
{
    if (!cpu_data)
        return;
    
    kpao_debug("Collecting CPU performance data\n");
    
    /* 初始化数据 */
    memset(cpu_data, 0, sizeof(*cpu_data));
    
    /* 获取CPU使用率 */
    cpu_data->utilization = calculate_cpu_utilization();
    
    /* 获取负载平均值 */
    get_load_averages(cpu_data);
    
    /* 获取CPU数量信息 */
    cpu_data->nr_cpus = num_possible_cpus();
    cpu_data->online_cpus = num_online_cpus();
    
    /* 运行队列信息 - 简化处理 */
    cpu_data->nr_running = 0;  /* 暂时设为0，避免兼容性问题 */
    cpu_data->nr_blocked = 0;
    
    kpao_debug("CPU: util=%u.%u%%, load=%u.%03u, cpus=%u/%u\n",
               cpu_data->utilization/10, cpu_data->utilization%10,
               cpu_data->load_avg_1min/1000, cpu_data->load_avg_1min%1000,
               cpu_data->online_cpus, cpu_data->nr_cpus);
}

/* CPU监控器初始化 */
int kpao_cpu_monitor_init(void)
{
    kpao_debug("Initializing CPU monitor\n");
    
    /* 重置状态 */
    prev_total_time = 0;
    prev_idle_time = 0;
    cpu_first_sample = true;
    
    kpao_info("CPU monitor initialized\n");
    return 0;
}

/* CPU监控器清理 */
void kpao_cpu_monitor_cleanup(void)
{
    kpao_debug("Cleaning up CPU monitor\n");
    cpu_first_sample = true;
    kpao_info("CPU monitor cleaned up\n");
}

/* CPU性能分析 - 简化版本 */
void kpao_analyze_cpu_performance(struct kpao_cpu_data *cpu_data, 
                                 struct kpao_analysis_result *result)
{
    if (!cpu_data || !result)
        return;
    
    /* 检查CPU使用率异常 */
    if (cpu_data->utilization > kpao_cfg.thresholds.cpu_high_threshold) {
        if (result->bottleneck_count < 8) {
            struct kpao_bottleneck *bottleneck = 
                &result->bottlenecks[result->bottleneck_count];
            
            bottleneck->type = KPAO_ANOMALY_CPU_HIGH;
            bottleneck->severity = (cpu_data->utilization - 
                                   kpao_cfg.thresholds.cpu_high_threshold) / 2;
            bottleneck->confidence = 90;
            snprintf(bottleneck->description, sizeof(bottleneck->description),
                    "High CPU utilization: %u.%u%%", 
                    cpu_data->utilization/10, cpu_data->utilization%10);
            
            result->bottleneck_count++;
            atomic64_inc(&kpao_stats.anomalies_detected);
            
            kpao_warn("CPU utilization anomaly: %u.%u%%\n",
                      cpu_data->utilization/10, cpu_data->utilization%10);
        }
    }
    
    /* 检查负载异常 */
    if (cpu_data->load_avg_1min > kpao_cfg.thresholds.load_high_threshold) {
        if (result->bottleneck_count < 8) {
            struct kpao_bottleneck *bottleneck = 
                &result->bottlenecks[result->bottleneck_count];
            
            bottleneck->type = KPAO_ANOMALY_LOAD_HIGH;
            bottleneck->severity = (cpu_data->load_avg_1min - 
                                   kpao_cfg.thresholds.load_high_threshold) / 10;
            bottleneck->confidence = 85;
            snprintf(bottleneck->description, sizeof(bottleneck->description),
                    "High system load: %u.%03u", 
                    cpu_data->load_avg_1min/1000, cpu_data->load_avg_1min%1000);
            
            result->bottleneck_count++;
            atomic64_inc(&kpao_stats.anomalies_detected);
            
            kpao_warn("Load average anomaly: %u.%03u\n",
                      cpu_data->load_avg_1min/1000, cpu_data->load_avg_1min%1000);
        }
    }
}

/* CPU调优建议 */
u32 kpao_get_cpu_tune_recommendations(struct kpao_cpu_data *cpu_data)
{
    u32 recommendations = 0;
    
    if (!cpu_data)
        return 0;
    
    /* 高CPU使用率建议 */
    if (cpu_data->utilization > 850) {
        recommendations |= (1 << 0); /* 建议调度器调优 */
        kpao_debug("Recommending scheduler tuning for high CPU usage\n");
    }
    
    /* 高负载建议 */
    if (cpu_data->load_avg_1min > 1000) {
        recommendations |= (1 << 1); /* 建议负载平衡 */
        kpao_debug("Recommending load balancing for high load\n");
    }
    
    return recommendations;
}