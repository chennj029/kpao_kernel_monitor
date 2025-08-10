#include "../../include/kpao.h"

void kpao_analysis_work(struct work_struct *work) 
{
    kpao_debug("Analysis work executed\n");
    atomic64_inc(&kpao_stats.analysis_cycles);
}