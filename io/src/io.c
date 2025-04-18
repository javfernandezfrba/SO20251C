#include "io.h"
int main(int argc, char* argv[]){

    //nombre dispostitivo io
    /*
    if (argc < 2){
        printf("Falta el nombre del dispositivo IO.\n");
        return 1;
    }
    char* nombre_io = argv[0];
    */
    //variables
    t_log* logger;
    t_config* config;
    char* IP_KERNEL;
    char* PUERTO_KERNEL;
    char* log_level;

    //logger
    logger = log_create("interfaz.log", "io",false,LOG_LEVEL_TRACE);
    log_info(logger,"logger creado");

    //configs
    config = config_create("/home/utnso/tp-2025-1c-SMPJL2025/io/io.config");
    IP_KERNEL = config_get_string_value(config, "ip_kernel");
    PUERTO_KERNEL = config_get_string_value(config, "puerto_kernel");
    log_level = config_get_string_value(config, "log_level");

    //socket al modulo kernel
    int socket_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);
    if (socket_kernel == -1){
        log_error(logger, "error de conexion con kernel.");
        return 1;
    }
    log_info(logger, "conectado al kernel.");

    //handshake con modulo kernel
    enviarHandshake(socket_kernel);
    log_info(logger, "handshake io-kernel correcto.");

    return 0;
}
