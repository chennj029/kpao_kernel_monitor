/* KPAO - Kernel Performance Adaptive Optimizer
 * 
 * 核心头文件定义了模块的主要数据结构和接口
 * 
 * Author: [Your Name]
 * Date: 2024
 * License: GPL v2
 */

#ifndef _KPAO_H
#define _KPAO_H

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/sysfs.h>
#include <linux/kobject.h>
#include <linux/timer.h>
#include <linux/workqueue.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>
#include <linux/sched.h>
#include <linux/mm.h>
#include <linux/vmstat.h>
#include <linux/cpufreq.h>
#include <linux/netdevice.h>

#include "kpao_types.h"

/* 模块信息 */
#define KPAO_MODULE_NAME    "kpao"
#define KPAO_VERSION        "1.0.0"
#define KPAO_DESCRIPTION    "Kernel Performance Adaptive Optimizer"
#define KPAO_AUTHOR         "[Your Name]"

/* 配置常量 */
#define KPAO_MONITOR_INTERVAL   1000    /* 监控间隔(ms) */
#define KPAO_MAX_HISTORY       100     /* 历史数据条数 */
#define KPAO_PROC_DIR_NAME     "kpao"   /* proc目录名 */
#define KPAO_SYSFS_DIR_NAME    "kpao"   /* sysfs目录名 */

/* 功能开关 */
extern bool kpao_enabled;
extern bool kpao_auto_tune;
extern bool kpao_debug;

/* 核心数据结构 */
extern struct kpao_global_stats kpao_stats;
extern struct kpao_config kpao_cfg;

/* 监控子系统 */
struct kpao_monitor {
    struct timer_list timer;
    struct work_struct work;
    atomic_t running;
    
    /* 监控数据 */
    struct kpao_perf_data *current_data;
    struct kpao_perf_data *history[KPAO_MAX_HISTORY];
    int history_idx;
    spinlock_t data_lock;
};

/* 分析引擎 */
struct kpao_analyzer {
    struct workqueue_struct *workqueue;
    struct delayed_work work;
    
    /* 分析结果 */
    struct kpao_analysis_result result;
    struct mutex result_lock;
    
    /* 异常检测阈值 */
    struct kpao_thresholds thresholds;
};

/* 优化器 */
struct kpao_optimizer {
    struct workqueue_struct *workqueue;
    struct work_struct work;
    
    /* 优化历史 */
    struct kpao_tune_action *actions[KPAO_MAX_HISTORY];
    int action_idx;
    spinlock_t action_lock;
    
    /* 调优参数 */
    struct kpao_tune_params params;
};

/* 用户接口 */
struct kpao_interface {
    /* proc接口 */
    struct proc_dir_entry *proc_dir;
    struct proc_dir_entry *proc_stats;
    struct proc_dir_entry *proc_config;
    struct proc_dir_entry *proc_history;
    
    /* sysfs接口 */
    struct kobject *sysfs_kobj;
    
    /* 统计信息 */
    atomic64_t proc_reads;
    atomic64_t sysfs_reads;
    atomic64_t sysfs_writes;
};

/* 全局KPAO实例 */
struct kpao_instance {
    struct kpao_monitor monitor;
    struct kpao_analyzer analyzer;
    struct kpao_optimizer optimizer;
    struct kpao_interface interface;
    
    /* 模块状态 */
    atomic_t initialized;
    struct mutex global_lock;
};

extern struct kpao_instance *kpao;

/* 核心函数声明 */

/* 初始化与清理 */
int kpao_init(void);
void kpao_exit(void);

/* 监控子系统 */
int kpao_monitor_init(struct kpao_monitor *monitor);
void kpao_monitor_cleanup(struct kpao_monitor *monitor);
void kpao_monitor_start(struct kpao_monitor *monitor);
void kpao_monitor_stop(struct kpao_monitor *monitor);
void kpao_collect_cpu_data(struct kpao_cpu_data *cpu_data);
void kpao_cpu_monitor_cleanup(void);
int kpao_cpu_monitor_init(void);
void kpao_analyze_cpu_performance(struct kpao_cpu_data *cpu_data, 
                                 struct kpao_analysis_result *result);

/* 分析引擎 */
int kpao_analyzer_init(struct kpao_analyzer *analyzer);
void kpao_analyzer_cleanup(struct kpao_analyzer *analyzer);
void kpao_analyzer_trigger(struct kpao_analyzer *analyzer);

/* 优化器 */
int kpao_optimizer_init(struct kpao_optimizer *optimizer);
void kpao_optimizer_cleanup(struct kpao_optimizer *optimizer);
void kpao_optimizer_trigger(struct kpao_optimizer *optimizer);

/* 用户接口 */
int kpao_interface_init(struct kpao_interface *interface);
void kpao_interface_cleanup(struct kpao_interface *interface);

/* 工具函数 */
void kpao_collect_perf_data(struct kpao_perf_data *data);
void kpao_log_action(const char *action, const char *details);
/* 工作队列函数声明 */
void kpao_timer_callback(struct timer_list *timer);
void kpao_monitor_work(struct work_struct *work);
void kpao_analysis_work(struct work_struct *work);
void kpao_optimization_work(struct work_struct *work);
/* 接口函数 */
int kpao_proc_init(struct kpao_interface *interface);
void kpao_proc_cleanup(struct kpao_interface *interface);
int kpao_sysfs_init(struct kpao_interface *interface);
void kpao_sysfs_cleanup(struct kpao_interface *interface);

/* 调试宏 */
#ifdef KPAO_DEBUG
#define kpao_debug(fmt, args...) \
    do { \
        if (kpao_debug) \
            printk(KERN_DEBUG "KPAO: " fmt, ##args); \
    } while (0)
#else
#define kpao_debug(fmt, args...) do { } while (0)
#endif

#define kpao_info(fmt, args...) \
    printk(KERN_INFO "KPAO: " fmt, ##args)

#define kpao_warn(fmt, args...) \
    printk(KERN_WARNING "KPAO: " fmt, ##args)

#define kpao_err(fmt, args...) \
    printk(KERN_ERR "KPAO: " fmt, ##args)

#endif /* _KPAO_H */