#include <kernel.h>

int main(int argc, char* argv[]) {
    
    t_log* logger;
	t_config* config;
    char* ip_memoria;
    char* puerto_memoria;
    char* puerto_escucha_dispatch;
    char* puerto_escucha_interrupt;
    char* puerto_escucha_io;

    //iniciar logger
    logger = log_create("kernel.log", "KERNEL", false, LOG_LEVEL_TRACE);

    log_info(logger, "logger creado");
    //iniciar config
    config = config_create("/home/utnso/tp-2025-1c-SMPJL2025/kernel/kernel.config");

    ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");
    puerto_escucha_dispatch = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");
    puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
    log_info(logger, "configs inicializadas");

    //iniciando servidores
    int server_cpu_dispatch = iniciar_servidor(puerto_escucha_dispatch);
    int server_cpu_interrupt = iniciar_servidor(puerto_escucha_interrupt);
    int server_io = iniciar_servidor(puerto_escucha_io);

    //FALTA PONER ESPERAS ¿¿HILOS??


    //coneccion con memoria
    log_create(logger, "abriendo comunicacion con memoria");
    int coneccion_memoria = crear_conexion(ip_memoria, puerto_memoria);

    
    
    
    //saludar("kernel");
    return 0;
}
