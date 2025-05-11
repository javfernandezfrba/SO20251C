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


    void* handshake(void* arg){
        int socket_cpu = *((int*)arg); 
        free(arg);

        int handshake_hilo = recibir_handshake(socket_cpu);
        log_info(logger, "handshake realizado", socket_cpu);

        t_paquete paquete = recibir_codigo_operacion(socket_cpu);
        switch (paquete->codigo_operacion) {
        case GET_INSTRUCTION:
            atender_get_instruction(socket_cpu);
            break;
        case GET_FREE_SPACE:
            atender_get_free_space(socket_cpu);
            break;
        }

    close(socket_cpu);
    return NULL;
    }
 

    void recepcion_conexiones() {
        while(true){
        int socket_handshake= esperar_cliente(socket_escucha);

        pthread_t hilo;
        int err = pthread_create(&hilo, NULL, handshake, NULL);
        }
    }

    void iniciar_estructuras(void) {
    instrucciones_por_pid = dictionary_create();
    }

   
    t_request_get_instruction* instruccion_serializar(t_buffer* buffer) {
    t_request_get_instruction* instruccion = malloc(sizeof(t_request_get_instruction));
    
    void* stream = buffer->stream;

    memcpy(&(instruccion->pid), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    memcpy(&(instruccion->pc), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    return instruccion;
    }


    void atender_get_instruction(t_buffer* buffer; int socket_instruccion) {
    // int pid, pc;

    t_request_get_instruction *req = instruccion_serializar(buffer); 

    char* pid_str = string_itoa(req -> pid);

    if (!dictionary_has_key(instrucciones_por_pid, pid_str)) {
        cargar_proceso(req -> pid);      
    }

    t_list* lista = dictionary_get(instrucciones_por_pid, pid_str);
    free(pid_str);

    char* instruccion = list_get(lista, req -> pc);
    log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s", req -> pid, req -> pc, instruccion);

   t_paquete *paquete_nuevo = malloc(sizeof(t_paquete));
   paquete_nuevo->codigo_operacion = SEND_INSTRUCTION;
   paquete_nuevo->buffer = crear_buffer_string(instruccion);
   enviar_paquete(paquete_nuevo, socket_instruccion);
   free(instruccion); 
}

    void atender_get_free_space(int socket_cpu) {
    int libre = 100000; // mock int32_t libre = htonl(100000);  mock convertido a orden de red
    log_info(logger, "Solicitud de espacio %d", libre);
    send(socket_cpu, &libre, sizeof(int), 0);
    }


    void cargar_proceso(int pid, char* path) {
    FILE* archivo = fopen(path, "r");

    t_list* instrucciones = list_create(); 
    char linea[128]; // arbitrario

    while (fgets(linea, sizeof(linea), archivo)) {
    
        linea[strcspn(linea, "\n")] = '\0';

        char* instruccion = strdup(linea);
        list_add(instrucciones, instruccion);

        log_info(logger, "PID %d: Instrucción cargada -> %s", pid, instruccion);
    }
    fclose(archivo);

    list_add(procesos_en_memoria, nuevo);
    char* pid_str = string_itoa(pid);
    dictionary_put(instrucciones_por_pid, pid_str, instrucciones);

    log_info(logger,"Proceso PID %d cargado con %d instrucciones", pid, list_size(instrucciones));
    }

    void cerrar_estructuras(void) {
    log_info(logger, "liberando memoria");
    dictionary_destroy_and_destroy_elements(instrucciones_por_pid, (void*)list_destroy);
    free(metricas_por_pid);
    log_destroy(logger);
    config_destroy(config);
    close(server_memoria);
    void destruir_lista(void* lista) {
    list_destroy_and_destroy_elements(lista, free);
    }
}
