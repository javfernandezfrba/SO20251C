#include "init_cpu.h"

t_log* logger;
char* ip_kernel;
char* puerto_dispatch;
char* puerto_interrupt;
int32_t ENTRADAS_TLB;
REEMPLAZO_TLB modo_tlb;
uint16_t ENTRADAS_CACHE;
REEMPLAZO_CACHE modo_cache;
long retardo_cache;
char* ip_memoria ;
char* puerto_memoria;
t_log_level nivel_log;
t_log* logger;
t_tlb* TLB;
t_cache* CACHE;

void iniciar_configs(){
    t_config* cfg = config_create("cpu.config");
    ip_kernel        = config_get_string_value(cfg, "IP_KERNEL");
    puerto_dispatch  = config_get_string_value(cfg, "PUERTO_KERNEL_DISPATCH");
    puerto_interrupt = config_get_string_value(cfg, "PUERTO_KERNEL_INTERRUPT");
    ENTRADAS_TLB = config_get_int_value(cfg, "ENTRADAS_TLB");
    modo_tlb = parse_reemplazo_tlb(config_get_string_value(cfg, "REEMPLAZO_TLB"));
    ENTRADAS_CACHE = config_get_int_value(cfg, "ENTRADAS_CACHE");
    modo_cache = parse_reemplazo_cache(config_get_string_value(cfg, "REEMPLAZO_CACHE"));
    retardo_cache = config_get_long_value(cfg, "RETARDO_CACHE");
    ip_memoria  = config_get_string_value(cfg, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(cfg, "PUERTO_MEMORIA");
    nivel_log        = parse_log_level(config_get_string_value(cfg, "LOG_LEVEL"));

}

REEMPLAZO_TLB parse_reemplazo_tlb(const char* str) {
    if (strcmp(str, "FIFO") == 0)
        return FIFO;
    else
        return LRU;
}

// Convierte string a enum REEMPLAZO_CACHE
REEMPLAZO_CACHE parse_reemplazo_cache(const char* str) {
    if (strcmp(str, "CLOCK") == 0)
        return CLOCK;
    else
        return CLOCKM;
}

void iniciar_logger(char* identificador){
    char* log_archivo = string_from_format("cpu%s.log", identificador);
    char* nombre_proceso = string_from_format("CPU%s", identificador);
    logger = log_create(log_archivo, nombre_proceso, true, nivel_log);
    log_info(logger, "Logger creado");
}

t_log_level parse_log_level(const char* str) {
    if (strcmp(str, "TRACE") == 0)
        return LOG_LEVEL_TRACE;
    else if (strcmp(str, "DEBUG") == 0)
        return LOG_LEVEL_DEBUG;
    else if (strcmp(str, "INFO") == 0)
        return LOG_LEVEL_INFO;
    else if (strcmp(str, "WARNING") == 0)
        return LOG_LEVEL_WARNING;
    else if (strcmp(str, "ERROR") == 0)
        return LOG_LEVEL_ERROR;
    else {
        fprintf(stderr, "Nivel de log inválido: %s\n", str);
        exit(EXIT_FAILURE); // O devolvé un valor por default si preferís
    }
}

void iniciar_estructuras(){

    if(ENTRADAS_TLB>0){
        TLB = malloc(sizeof(t_tlb));
        TLB->tiempo_actual = 0;
        TLB->reemplazar_fifo = 0;
        TLB->entradas = list_create();
    }

    if (ENTRADAS_CACHE>0){
        CACHE = malloc(sizeof(t_cache));
        CACHE->entradas = list_create();
        CACHE->puntero = 0;
    }
    
}
