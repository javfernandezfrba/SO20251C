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
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <cpu_id>\n", argv[0]);
        return EXIT_FAILURE;
    }
    int32_t cpu_id = (int32_t)strtol(argv[1], NULL, 10);

    // 1. Leer configuración
    t_config* cfg = cargar_config("cpu.cfg");
    char* ip_kernel        = config_get_string_value(cfg, "IP_KERNEL");
    char* puerto_dispatch  = config_get_string_value(cfg, "PUERTO_KERNEL_DISPATCH");
    char* puerto_interrupt = config_get_string_value(cfg, "PUERTO_KERNEL_INTERRUPT");
    char* ip_memoria  = config_get_string_value(cfg, "IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(cfg, "PUERTO_MEMORIA");
    char* nivel_log        = config_get_string_value(cfg, "LOG_LEVEL");
    config_destroy(cfg);

    // 2. Inicializar logger
    t_log* logger = inicializar_logger("cpu.log", "CPU", nivel_log);

    // 3. Conectarse a DISPATCH y enviar handshake
    int sock_disp = crear_conexion(ip_kernel, puerto_dispatch);
    
    // 4. Conectarse a INTERRUPT y enviar handshake
    int sock_int = crear_conexion(ip_kernel, puerto_interrupt);
    
    //5. Enviar Handshake al kernel
    enviarHandshake(sock_disp);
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

