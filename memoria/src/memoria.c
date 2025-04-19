#include <memoria.h> 

    // globales

    t_log*    logger;
    t_config* config;
    char*     puerto_escucha;
    char*     tam_memoria;          
    int       server_memoria; // rev
    pthread_t hilo_escucha;

    int main(int argc, char* argv[]) {
    iniciar_logger();
    iniciar_config();
    iniciar_servidor_memoria();
    recepcion_conexiones();
    cerrar_estructuras();
    return 0;
    }
    
    // FUNCIONES 

    void iniciar_logger(void) {
    logger = log_create("memoria.log", "MEMORIA", true, LOG_LEVEL_INFO);
    if(logger == NULL) {
        fprintf(stderr, "Error al crear el log\n"); //opcional
        return 1;
    }}
    
   
    void iniciar_config(void) {
    t_config* config = config_create("memoria.config");
    if (config == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuración"); // opcional, error por si no se encuentra
        return 1;
    }
    puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    tam_memoria = config_get_string_value(config, "TAM_MEMORIA");
    log_info(logger, "Memoria iniciada en puerto %d con tamaño %d bytes", puerto_escucha, tam_memoria);
    }
   


    void iniciar_servidor_memoria(void){
        int socket_escucha=iniciar_servidor(puerto_escucha);

        pthread hilo;
        }     


    void recepcion_conexiones() {
        while(true){
        int socket = esperar_cliente(socket_escucha);

        pthread_t hilo;
        int err = pthread_create(&hilo, NULL, handshake, (void)* socket);
        free(socket);
        }}


    void* handshake(void* socket){
        int* socket = (int*) socket;
        free(socket);
        int handshake_hilo = recibir_handshake(socket);
        log_info(logger, "handshake realizado", socket);
        close(socket);
        return NULL;
        }   
       // handshake

    void cerrar_estructuras(void) {
        log_info(logger, "Liberando Memoria");
        config_destroy(config);
        log_destroy(logger);
        }


    return 0;
}
