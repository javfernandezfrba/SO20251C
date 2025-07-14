#ifndef INIT_CPU_H_
#define INIT_CPU_H_

#include "cpu.h"

void iniciar_configs();
REEMPLAZO_TLB parse_reemplazo_tlb(const char* str);
REEMPLAZO_CACHE parse_reemplazo_cache(const char* str);

#endif