#include "io.h"
int main(int argc, char* argv[]){

    //nombre dispostitivo io
    if (argc < 2){
        printf("Falta el nombre del dispositivo IO.\n");
        return 1;
    }
    char* nombre_io = argv[1];
    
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
    if (config == NULL) {
        printf("No se pudo leer el archivo de configuración.\n");
        return 1;
    }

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
    log_info(logger, "handshake IO-Kernel correcto.");

    void enviarNombre(int socket, char* nombre_io) {
        uint32_t tamanio = strlen(nombre_io) + 1; // +1 para el '\0'
        send(socket, &tamanio, sizeof(uint32_t), 0);     // Enviar tamaño
        send(socket, nombre_io, tamanio, 0);             // Enviar nombre
    }
    
    enviarNombre(socket_kernel, nombre_io);
    log_info(logger, "Nombre del IO enviado: %s", nombre_io);   // Bucle de atención de solicitudes de IO
   
    while (1) {
   
    t_solicitud_io solicitud;

    int bytes_pid = recv(socket_kernel, &solicitud.pid, sizeof(uint32_t), 0);
    if (bytes_pid <= 0) {
        log_warning(logger, "Error al recibir PID o desconexión.");
        break;
    }
    int bytes_tiempo = recv(socket_kernel, &solicitud.tiempo, sizeof(uint32_t), 0);
    if (bytes_tiempo <= 0) {
        log_warning(logger, "Kernel desconectado o error de recepción. Cerrando IO.");
        break;
    }

    // Loguear inicio de IO
    log_info(logger, "## PID: %d - Inicio de IO - Tiempo: %d", solicitud.pid, solicitud.tiempo);

    // Simular operación de IO
    usleep(solicitud.tiempo * 1000);

    // Enviar resultado de IO finalizada al Kernel
    int resultado = 1;
    send(socket_kernel, &resultado, sizeof(int), 0);

    // Loguear fin de IO
    log_info(logger, "## PID: %d - Fin de IO", solicitud.pid);
}

    close(socket_kernel);
    config_destroy(config);
    log_destroy(logger);
    return 0;
}
