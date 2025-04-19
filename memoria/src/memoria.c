#include <memoria.h> 

    // globales

    t_log*    logger;
    t_config* config;
    char*     puerto_escucha;
    char*     tam_memoria;          
    int       server_memoria; // rev
    pthread_t hilo_escucha;
    int socket_escucha;
    int socket_handshake;
    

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
    }
    
   
    void iniciar_config(void) {
    t_config* config = config_create("memoria.config");
    
    puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
    tam_memoria = config_get_string_value(config, "TAM_MEMORIA");
    log_info(logger, "Memoria iniciada en puerto %s con tamaño %s bytes", puerto_escucha, tam_memoria);
    }
   


    void iniciar_servidor_memoria(void){
        int socket_escucha= iniciar_servidor(puerto_escucha);

        pthread_t hilo;
        }     


    void recepcion_conexiones() {
        while(true){
        int socket_handshake = esperar_cliente(socket_escucha);

        pthread_t hilo;
        int err = pthread_create(&hilo, NULL, handshake, NULL);
        close(socket);
        }}


    void* handshake(void*){
        int handshake_hilo = recibir_handshake(socket_handshake);
        log_info(logger, "handshake realizado %s", socket_handshake);
        close(socket_handshake);
        return NULL;
        }   
       // handshake

    void cerrar_estructuras(void) {
        log_info(logger, "Liberando Memoria");
        config_destroy(config);
        log_destroy(logger);
        }


    
