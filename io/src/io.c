#include <io.h>
int main(int argc, char* argv[]) {
    //variables
    t_log* logger;
    t_log* config;
    char* IP_KERNEL;
    int* PUERTO_KERNEL;
    char* LOG_LEVEL;

    //logger
   logger = log_create("io.log", "io",false,LOG_LEVEL_TRACE);
   log_info(logger,"logger creado");

    //configs
   config = config_create("/home/utnso/tp-2025-1c-SMPJL2025/io/io.config");
   IP_KERNEL = config_get_string_value(config, "ip_kernel");
   PUERTO_KERNEL = config_get_string_value(config, "puerto_kernel");
   LOG_LEVEL = config_get_string_value(config, "log_level");

   //socket al modulo kernel
   int socket_kernel = crear_conexion(IP_KERNEL, PUERTO_KERNEL);
    if (socket_kernel == -1){
        log_error(logger, "error de conexion con kernel.");
        return 1;
    }
    log_info(logger, "conectado al kernel.");

    return 0;
}