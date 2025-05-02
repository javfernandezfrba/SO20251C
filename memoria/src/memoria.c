#include <memoria.h> 

    // globales

    t_log*    logger;
    t_config* config;
    char*     puerto_escucha;
    char*     tam_memoria;          
    int       server_memoria; // rev
    pthread_t hilo_escucha;
    t_dictionary* instrucciones_por_pid;
    metricas_t*   metricas_por_pid;

    int main(int argc, char* argv[]) {
    iniciar_logger();
    iniciar_config();
    iniciar_estructuras();   // NUEVO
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

        /* void* memoria_handshake(void* arg){
        int socket_cpu = *((int*)arg);
        free(arg);

        // recibo el código de operación
        int op_code;
        recv(socket_cpu, &op_code, sizeof(op_code), 0);

        switch(op_code) {
        case GET_INSTRUCTION:
            atender_get_instruction(socket_cpu);
            break;

        // aquí irían otros casos de syscalls que implementes…
        }

        close(socket_cpu);
        return NULL; 
        */



    void cargar_proceso(int pid, char* path) {
    FILE* archivo = fopen(path, "r");

    char linea[128];
    t_list* instrucciones = list_create();

    while (fgets(linea, sizeof(linea), archivo)) {
    
        linea[strcspn(linea, "\n")] = '\0';

        char* instruccion = strdup(linea);
        list_add(instrucciones, instruccion);

        log_info(logger, "PID %d: Instrucción cargada -> %s", pid, instruccion);
    }
    } fclose(archivo);

    void iniciar_estructuras(void) {
    // lista de procesos
    procesos_en_memoria = list_create();

    //diccionario y array de métricas
    instrucciones_por_pid = dictionary_create();
    metricas_por_pid       = calloc(MAX_PID, sizeof(metricas_t));
    }







    ProcesoMemoria* nuevo = malloc(sizeof(ProcesoMemoria));
    nuevo->pid = pid;
    nuevo->instrucciones = instrucciones;

    list_add(procesos_en_memoria, nuevo);
    log_info(logger, "Proceso PID %d cargado con %d instrucciones", pid, list_size(instrucciones));
}










    void cerrar_estructuras(void) {
        log_info(logger, "Liberando Memoria");
        config_destroy(config);
        log_destroy(logger);
        }


    return 0;
}
