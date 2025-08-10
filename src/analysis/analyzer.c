#include "../../include/kpao.h"

void kpao_analysis_work(struct work_struct *work) 
{
    struct kpao_analyzer *analyzer = container_of(work, struct kpao_analyzer, work.work);
    struct kpao_analysis_result *result;
    unsigned long flags;
    
    kpao_debug("Analysis work executed\n");
    
    /* 动态分配分析结果以避免栈溢出 */
    result = kzalloc(sizeof(struct kpao_analysis_result), GFP_KERNEL);
    if (!result) {
        kpao_err("Failed to allocate analysis result\n");
        goto out;
    }
    
    /* 初始化分析结果 */
    ktime_get_real_ts64(&result->timestamp);
    
    /* 分析当前CPU性能数据 */
    if (kpao && kpao->monitor.current_data) {
        spin_lock_irqsave(&kpao->monitor.data_lock, flags);
        if (kpao->monitor.current_data) {
            kpao_analyze_cpu_performance(&kpao->monitor.current_data->cpu, result);
        }
        spin_unlock_irqrestore(&kpao->monitor.data_lock, flags);
        
        /* 保存分析结果 */
        mutex_lock(&analyzer->result_lock);
        analyzer->result = *result;
        mutex_unlock(&analyzer->result_lock);
        
        /* 如果发现瓶颈且开启自动调优，触发优化器 */
        if (result->bottleneck_count > 0 && kpao_cfg.enable_auto_tune) {
            kpao_optimizer_trigger(&kpao->optimizer);
        }
    }
    
    kfree(result);
    
out:
    atomic64_inc(&kpao_stats.analysis_cycles);
}