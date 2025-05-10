#include "memoria.h"

    // globales

    t_log*    logger;
    t_config* config;
    char*     puerto_escucha;
    char*     tam_memoria;          
    int       server_memoria; // rev
    pthread_t hilo_escucha;
    int socket_escucha;
    int socket_handshake;
    t_dictionary* instrucciones_por_pid;
    metricas_t*   metricas_por_pid;

    int main(int argc, char* argv[]) {
    iniciar_logger();
    iniciar_config();
    iniciar_estructuras();   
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


    void* handshake(void* socket){
        int* socket = (int*) socket;
        free(socket);
        int handshake_hilo = recibir_handshake(socket);
        log_info(logger, "handshake realizado", socket);

        switch (socket) {
            case 1 GET_INSTRUCTION:
            atender_get_instruction(socket_cpu);
            break; // revisar
        }  
         close(socket_handshake);
        return NULL;
    }   

    void recepcion_conexiones() {
        while(true){
        int socket_handshake= esperar_cliente(socket_escucha);

        pthread_t hilo;
        int err = pthread_create(&hilo, NULL, handshake, NULL);
        close(socket);
        }}


    void iniciar_estructuras(void) {
    instrucciones_por_pid = dictionary_create();
    metricas_por_pid      = calloc(1000, sizeof(metricas_t));
    log_info(logger, "Estructuras de memoria inicializadas");
    }
   

    void atender_get_instruction(int socket_cpu) {
    int pid, pc;

    recibir_request_get_instruction(socket_cpu); 

    t_list* lista = dictionary_get(instrucciones_por_pid, &pid);
    char* instruccion_str = list_get(lista, pc);

    log_info(memoria_logger,
             "## PID: %d - Obtener instrucción: %d - Instrucción: %s",
             pid, pc, instruccion_str);

    int longitud = strlen(instruccion_str) + 1;
    enviar_response_instruction(socket_cpu, instruccion);

    metricas_por_pid[pid].instrucciones_solicitadas++;
}

    void atender_get_free_space(int socket_cpu) {
    int libre = 100000; // mock
    log_info(logger, "Solicitud de espacio %d", libre);
    send(socket_cpu, &libre, sizeof(int), 0);
    }


    void cargar_proceso(int pid, char* path) {
    FILE* archivo = fopen(path, "r");

    char linea[128]; // arbitrario
    t_list* instrucciones = list_create();

    while (fgets(linea, sizeof(linea), archivo)) {
    
        linea[strcspn(linea, "\n")] = '\0';

        char* instruccion = strdup(linea);
        list_add(instrucciones, instruccion);

        log_info(logger, "PID %d: Instrucción cargada -> %s", pid, instruccion);
    }
    fclose(archivo);


    /* ProcesoMemoria* nuevo = malloc(sizeof(ProcesoMemoria));
    nuevo->pid = pid;
    nuevo->instrucciones = instrucciones; */

    list_add(procesos_en_memoria, nuevo);
    char* pid_str = string_from_format("%d", pid);
    dictionary_put(instrucciones_por_pid, pid_str, instrucciones);
   

    log_info(logger,
             "Proceso PID %d cargado con %d instrucciones",
             pid,
             list_size(instrucciones));
             }



    void cerrar_estructuras(void) {
    log_info(logger, "liberando memoria");
    dictionary_destroy_and_destroy_elements(instrucciones_por_pid, (void*)list_destroy);
    free(metricas_por_pid);
    log_destroy(logger);
    config_destroy(config);
    close(server_memoria);
}

