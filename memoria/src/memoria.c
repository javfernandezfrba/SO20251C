#include <memoria.h> 

    //globales

    t_log*    logger;
    t_config* config;
    char*     puerto_escucha;
    char*     tam_memoria;          
    int       server_memoria;
    pthread_t hilo_escucha;
    
    // prototipos de funciones

    void    iniciar_logger(void);
    void    iniciar_config(void);
    void    iniciar_servidor_memoria(void); // revisar
    void    iniciar_hilo_escucha(void); // revisar 
    void*   recepcion_conexiones(void* _); // revisar 
    void*   memoria_handshake(void* arg);
    void    cerrar_estructuras(void);

    int main(int argc, char* argv[]) {
    iniciar_logger();
    iniciar_config();
    iniciar_servidor_memoria();
    iniciar_hilo_escucha();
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
   
   // SERVIDORES?????

    void iniciar_hilo_escucha(void){
    int socket_escucha=iniciar_servidor(puerto_escucha);

    pthread hilo;
    }     // ????


    void* recepcion_conexiones(void* _) {
    while(true){
    int socket = esperar_cliente(socket_escucha);
    
    int err = pthread_create(&hilo, NULL, handshake, (void)* socket);
    }

    void* handshake(void* socket){
    int* socket = (int*) socket;

    int handshake_hilo = recibir_handshake(socket);

    log_info(logger, "handshake realizado");

    close(socket);
    }   
    }   // handshake

    void cerrar_estructuras(void) {
    log_info(logger, "Liberando recursos de Memoria");
    config_destroy(config);
    log_destroy(logger);
    }


    return 0;
}
