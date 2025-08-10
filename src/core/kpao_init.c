/* KPAO - Kernel Performance Adaptive Optimizer
 * 
 * 初始化模块 - 负责各子系统的初始化和清理
 * 
 * Author: [Your Name]  
 * Date: 2024
 * License: GPL v2
 */

#include "../../include/kpao.h"

/* 监控子系统初始化 */
int kpao_monitor_init(struct kpao_monitor *monitor)
{
    int i, ret;
    
    if (!monitor)
        return -EINVAL;
    
    kpao_debug("Initializing monitor subsystem\n");
    
    /* 初始化锁 */
    spin_lock_init(&monitor->data_lock);
    atomic_set(&monitor->running, 0);
    
    /* 初始化历史数据数组 */
    for (i = 0; i < KPAO_MAX_HISTORY; i++) {
        monitor->history[i] = NULL;
    }
    monitor->history_idx = 0;
    monitor->current_data = NULL;
    
    /* 初始化CPU监控器 */
    ret = kpao_cpu_monitor_init();
    if (ret) {
        kpao_err("Failed to initialize CPU monitor: %d\n", ret);
        return ret;
    }

    /* 初始化定时器 */
    timer_setup(&monitor->timer, kpao_timer_callback, 0);
    
    /* 初始化工作队列 */
    INIT_WORK(&monitor->work, kpao_monitor_work);
    
    kpao_debug("Monitor subsystem initialized\n");
    return 0;
}

/* 监控子系统清理 */
void kpao_monitor_cleanup(struct kpao_monitor *monitor)
{
    int i;
    unsigned long flags;
    
    if (!monitor)
        return;
    
    kpao_debug("Cleaning up monitor subsystem\n");
    
    /* 停止监控 */
    kpao_monitor_stop(monitor);
    /* 清理CPU监控器 */
    kpao_cpu_monitor_cleanup();
    
    /* 清理历史数据 */
    spin_lock_irqsave(&monitor->data_lock, flags);
    for (i = 0; i < KPAO_MAX_HISTORY; i++) {
        if (monitor->history[i]) {
            kfree(monitor->history[i]);
            monitor->history[i] = NULL;
        }
    }
    monitor->current_data = NULL;
    spin_unlock_irqrestore(&monitor->data_lock, flags);
    
    kpao_debug("Monitor subsystem cleaned up\n");
}

/* 启动监控 */
void kpao_monitor_start(struct kpao_monitor *monitor)
{
    if (!monitor || atomic_read(&monitor->running))
        return;
    
    kpao_debug("Starting monitor\n");
    
    atomic_set(&monitor->running, 1);
    
    /* 启动定时器 */
    mod_timer(&monitor->timer, jiffies + msecs_to_jiffies(kpao_cfg.monitor_interval));
    
    kpao_info("Monitor started\n");
}

/* 停止监控 */
void kpao_monitor_stop(struct kpao_monitor *monitor)
{
    if (!monitor || !atomic_read(&monitor->running))
        return;
    
    kpao_debug("Stopping monitor\n");
    
    atomic_set(&monitor->running, 0);
    
    /* 停止定时器 */
    del_timer_sync(&monitor->timer);
    
    /* 等待工作队列完成 */
    flush_work(&monitor->work);
    
    kpao_info("Monitor stopped\n");
}

/* 分析引擎初始化 */
int kpao_analyzer_init(struct kpao_analyzer *analyzer)
{
    if (!analyzer)
        return -EINVAL;
    
    kpao_debug("Initializing analyzer subsystem\n");
    
    /* 初始化锁 */
    mutex_init(&analyzer->result_lock);
    
    /* 创建工作队列 */
    analyzer->workqueue = create_singlethread_workqueue("kpao_analyzer");
    if (!analyzer->workqueue) {
        kpao_err("Failed to create analyzer workqueue\n");
        return -ENOMEM;
    }
    
    /* 初始化延迟工作 */
    INIT_DELAYED_WORK(&analyzer->work, kpao_analysis_work);
    
    /* 初始化分析结果 */
    memset(&analyzer->result, 0, sizeof(analyzer->result));
    
    /* 初始化阈值 */
    analyzer->thresholds = kpao_cfg.thresholds;
    
    kpao_debug("Analyzer subsystem initialized\n");
    return 0;
}

/* 分析引擎清理 */
void kpao_analyzer_cleanup(struct kpao_analyzer *analyzer)
{
    if (!analyzer)
        return;
    
    kpao_debug("Cleaning up analyzer subsystem\n");
    
    /* 停止并等待工作完成 */
    if (analyzer->workqueue) {
        cancel_delayed_work_sync(&analyzer->work);
        destroy_workqueue(analyzer->workqueue);
        analyzer->workqueue = NULL;
    }
    
    kpao_debug("Analyzer subsystem cleaned up\n");
}

/* 触发分析引擎 */
void kpao_analyzer_trigger(struct kpao_analyzer *analyzer)
{
    if (!analyzer || !analyzer->workqueue)
        return;
    
    kpao_debug("Triggering analysis\n");
    
    /* 调度分析工作 */
    queue_delayed_work(analyzer->workqueue, &analyzer->work, 0);
}

/* 优化器初始化 */
int kpao_optimizer_init(struct kpao_optimizer *optimizer)
{
    int i;
    
    if (!optimizer)
        return -EINVAL;
    
    kpao_debug("Initializing optimizer subsystem\n");
    
    /* 初始化锁 */
    spin_lock_init(&optimizer->action_lock);
    
    /* 创建工作队列 */
    optimizer->workqueue = create_singlethread_workqueue("kpao_optimizer");
    if (!optimizer->workqueue) {
        kpao_err("Failed to create optimizer workqueue\n");
        return -ENOMEM;
    }
    
    /* 初始化工作 */
    INIT_WORK(&optimizer->work, kpao_optimization_work);
    
    /* 初始化动作历史 */
    for (i = 0; i < KPAO_MAX_HISTORY; i++) {
        optimizer->actions[i] = NULL;
    }
    optimizer->action_idx = 0;
    
    /* 初始化调优参数 */
    optimizer->params = kpao_cfg.tune_params;
    
    kpao_debug("Optimizer subsystem initialized\n");
    return 0;
}

/* 优化器清理 */
void kpao_optimizer_cleanup(struct kpao_optimizer *optimizer)
{
    int i;
    unsigned long flags;
    
    if (!optimizer)
        return;
    
    kpao_debug("Cleaning up optimizer subsystem\n");
    
    /* 停止并等待工作完成 */
    if (optimizer->workqueue) {
        flush_work(&optimizer->work);
        destroy_workqueue(optimizer->workqueue);
        optimizer->workqueue = NULL;
    }
    
    /* 清理动作历史 */
    spin_lock_irqsave(&optimizer->action_lock, flags);
    for (i = 0; i < KPAO_MAX_HISTORY; i++) {
        if (optimizer->actions[i]) {
            kfree(optimizer->actions[i]);
            optimizer->actions[i] = NULL;
        }
    }
    spin_unlock_irqrestore(&optimizer->action_lock, flags);
    
    kpao_debug("Optimizer subsystem cleaned up\n");
}

/* 触发优化器 */
void kpao_optimizer_trigger(struct kpao_optimizer *optimizer)
{
    if (!optimizer || !optimizer->workqueue || !kpao_cfg.enable_auto_tune)
        return;
    
    kpao_debug("Triggering optimization\n");
    
    /* 调度优化工作 */
    queue_work(optimizer->workqueue, &optimizer->work);
}

/* 用户接口初始化 */
int kpao_interface_init(struct kpao_interface *interface)
{
    int ret;
    
    if (!interface)
        return -EINVAL;
    
    kpao_debug("Initializing interface subsystem\n");
    
    /* 初始化统计 */
    atomic64_set(&interface->proc_reads, 0);
    atomic64_set(&interface->sysfs_reads, 0);
    atomic64_set(&interface->sysfs_writes, 0);
    
    /* 初始化proc接口 */
    ret = kpao_proc_init(interface);
    if (ret) {
        kpao_err("Failed to initialize proc interface: %d\n", ret);
        return ret;
    }
    
    /* 初始化sysfs接口 */
    ret = kpao_sysfs_init(interface);
    if (ret) {
        kpao_err("Failed to initialize sysfs interface: %d\n", ret);
        kpao_proc_cleanup(interface);
        return ret;
    }
    
    kpao_debug("Interface subsystem initialized\n");
    return 0;
}

/* 用户接口清理 */
void kpao_interface_cleanup(struct kpao_interface *interface)
{
    if (!interface)
        return;
    
    kpao_debug("Cleaning up interface subsystem\n");
    
    /* 清理sysfs接口 */
    kpao_sysfs_cleanup(interface);
    
    /* 清理proc接口 */
    kpao_proc_cleanup(interface);
    
    kpao_debug("Interface subsystem cleaned up\n");
}