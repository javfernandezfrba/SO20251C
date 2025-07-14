#include "init_cpu.h"

void iniciar_configs(){
    t_config* cfg = cargar_config("cpu.cfg");
    ip_kernel        = config_get_string_value(cfg, "IP_KERNEL");
    puerto_dispatch  = config_get_int_value(cfg, "PUERTO_KERNEL_DISPATCH");
    puerto_interrupt = config_get_int_value(cfg, "PUERTO_KERNEL_INTERRUPT");
    ENTRADAS_TLB = config_get_int_value(cfg, "ENTRADAS_TLB");
    modo_tlb = parse_reemplazo_tlb(config_get_string_value(cfg, "REEMPLAZO_TLB"));
    ENTRADAS_CACHE = config_get_int_value(cfg, "ENTRADAS_CACHE");
    modo_cache = parse_reemplazo_cache(config_get_string_value(cfg, "REEMPLAZO_CACHE"));
    retardo_cache = config_get_long_value(cfg, "RETARDO_CACHE");
    ip_memoria  = config_get_string_value(cfg, "IP_MEMORIA");
    puerto_memoria = config_get_int_value(cfg, "PUERTO_MEMORIA");
    nivel_log        = parse_log_level(config_get_string_value(cfg, "LOG_LEVEL"));

}

REEMPLAZO_TLB parse_reemplazo_tlb(const char* str) {
    if (strcmp(str, "FIFO") == 0)
        return FIFO;
    else if (strcmp(str, "LRU") == 0)
        return LRU;
}

// Convierte string a enum REEMPLAZO_CACHE
REEMPLAZO_CACHE parse_reemplazo_cache(const char* str) {
    if (strcmp(str, "CLOCK") == 0)
        return CLOCK;
    else if (strcmp(str, "CLOCKM") == 0)
        return CLOCKM;
}

void iniciar_logger(){
    char* log_archivo = string_from_format("cpu%s.log", identificador);
    char* nombre_proceso = string_from_format("CPU%s", identificador);
    logger = inicializar_logger(log_archivo, nombre_proceso, true, nivel_log);
    log_info(logger, "Logger creado");
}

t_log_level parse_log_level(const char* str) {
    if (strcmp(str, "LOG_LEVEL_TRACE") == 0)
        return LOG_LEVEL_TRACE;
    else if (strcmp(str, "LOG_LEVEL_DEBUG") == 0)
        return LOG_LEVEL_DEBUG;
    else if (strcmp(str, "LOG_LEVEL_INFO") == 0)
        return LOG_LEVEL_INFO;
    else if (strcmp(str, "LOG_LEVEL_WARNING") == 0)
        return LOG_LEVEL_WARNING;
    else if (strcmp(str, "LOG_LEVEL_ERROR") == 0)
        return LOG_LEVEL_ERROR;
    else {
        fprintf(stderr, "Nivel de log inválido: %s\n", str);
        exit(EXIT_FAILURE); // O devolvé un valor por default si preferís
    }
}

void iniciar_estructuras(){

    if(ENTRADAS_TLB>0){
        TLB = list_create();
        for(int32_t i=0; i< ENTRADAS_TLB; i++){
            Entrada_tlb_t* entrada = malloc(sizeof(Entrada_tlb_t));
            list_add(TLB, entrada);
        }
    }

    if (ENTRADAS_CACHE>0){
        CACHE = list_create();
        for(int32_t i=0; i< ENTRADAS_CACHE; i++){
            Entrada_cache_t* entrada = malloc(sizeof(Entrada_cache_t));
            list_add(CACHE, entrada);
        }
    }
    
}
