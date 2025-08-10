#include "../../include/kpao.h"

void kpao_optimization_work(struct work_struct *work) 
{
    kpao_debug("Optimization work executed\n");
    atomic64_inc(&kpao_stats.tune_actions);
}