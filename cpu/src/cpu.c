#include "cpu.h"

// Implementación de cargar_config
t_config* cargar_config(const char* path) {
    return config_create(path);
}

// Implementación de inicializar_logger
t_log* inicializar_logger(const char* log_path, const char* program_name, const char* nivel_log) {
    int lvl = (nivel_log[0] == 'D') ? LOG_LEVEL_DEBUG : LOG_LEVEL_INFO;
    return log_create(log_path, program_name, true, lvl);
}

// Punto de entrada principal
int main(int argc, char** argv) {
    /*
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <cpu_id>\n", argv[0]);
        return EXIT_FAILURE;
    }
    int32_t cpu_id = (int32_t)strtol(argv[1], NULL, 10);
    */



    // 1. Leer configuración
    t_config* cfg = cargar_config("/home/utnso/tp-2025-1c-SMPJL2025/cpu/cpu.config");
    char* nivel_log        = config_get_string_value(cfg, "LOG_LEVEL");
    
    // 2. Inicializar logger
    t_log* logger = inicializar_logger("cpu.log", "CPU", nivel_log);
    log_info(logger, "logger creado");
    
    char* ip_kernel        = config_get_string_value(cfg, "IP_KERNEL");
    log_info(logger,"ip_kernel: %s" , ip_kernel);
    char* puerto_dispatch  = config_get_string_value(cfg, "PUERTO_KERNEL_DISPATCH");
    log_info(logger,"puerto_dispatch: %s" , puerto_dispatch);
    char* puerto_interrupt = config_get_string_value(cfg, "PUERTO_KERNEL_INTERRUPT");
    log_info(logger,"puerto_interrupt: %s" , puerto_interrupt);
    char* ip_memoria  = config_get_string_value(cfg, "IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(cfg, "PUERTO_MEMORIA");
    
    config_destroy(cfg);

    // 3. Conectarse a DISPATCH y enviar handshake
    log_info(logger, "conectandose a dispatch");
    int sock_disp = crear_conexion(ip_kernel, puerto_dispatch);
    if (sock_disp == -1){
        log_error(logger, "error de conexion con kernel.");
        return 1;
    }
    log_info(logger, "conectado a dispatch");
    
    // 4. Conectarse a INTERRUPT y enviar handshake
    log_info(logger, "conectandose a interrupt");
    int sock_int = crear_conexion(ip_kernel, puerto_interrupt);
    log_info(logger, "conectado a interrupt");

    //5. Enviar Handshake al kernel
    log_info(logger, "enviando handshake a dispatch");
    enviarHandshake(sock_disp);
    log_info(logger, "enviando handshake a interrupt");
    enviarHandshake(sock_int);

    // 6. Conectarse a memoria y enviar handshake
    int sock_mem=crear_conexion(ip_memoria, puerto_memoria);
    enviarHandshake(sock_mem);

    // Checkpoint 1 cumplido

    // Limpieza final
    close(sock_disp);
    close(sock_int);
    close(sock_mem);
    log_destroy(logger);
    return EXIT_SUCCESS;
}

