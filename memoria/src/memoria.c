#include "memoria.h"

    // globales

    t_log*    logger;
    t_config* config;
    char*     puerto_escucha;
    char*     tam_memoria;          
    int       server_memoria; 
    pthread_t hilo_escucha;
    int socket_escucha;
    int socket_handshake;
    t_dictionary* instrucciones_por_pid;
    tem_t hay_procesos_diccionario;
    pthread_mutex_t mutex_diccionario;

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
            buffer_socket* buffer_socket_atender = malloc(sizeof(buffer_socket));
            buffer_socket_atender->buffer = paquete->buffer;
            buffer_socket_atender->socket = socket_cpu;
            pthread_create(&hilo_instruccion, NULL, thread_atender_get_instruction, buffer_socket_atender);
            break;
        case GET_FREE_SPACE:
            buffer_socket* buffer_socket_space = malloc(sizeof(buffer_socket));
            buffer_socket_space->buffer = paquete->buffer;
            buffer_socket_space->socket = socket_cpu;
            pthread_create(&hilo_espacio, NULL, thread_atender_get_free_space, buffer_socket_space);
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
    pthread_mutex_init(&mutex_diccionario, NULL);
    sem_init(&hay_procesos_diccionario, 0, 0);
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

    void thread_atender_get_instruction(void* arg) {
    buffer_socket* buffer_socket_instruccion = (buffer_socket*) arg;
    t_buffer* buffer = arg->buffer;
    int socket = arg->socket_cpu;

    t_request_get_instruction *req = instruccion_serializar(buffer); 
    char* pid_str = string_itoa(req -> pid);
    sem_wait(&hay_procesos_diccionario);
    pthread_mutex_lock(&mutex_diccionario);
    t_list* lista = dictionary_get(instrucciones_por_pid, pid_str);
    pthread_mutex_unlock(&mutex_diccionario);
    free(pid_str);

    char* instruccion = list_get(lista, req -> pc);
    log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s", req -> pid, req -> pc, instruccion);

    t_paquete *paquete_nuevo = malloc(sizeof(t_paquete));
    paquete_nuevo->codigo_operacion = SEND_INSTRUCTION;
    paquete_nuevo->buffer = crear_buffer_string(instruccion);
    enviar_paquete(paquete_nuevo, socket_instruccion);
    free(instruccion); 
    free(buffer_socket_instruccion->buffer->stream);
    free(buffer_socket_instruccion->buffer);
    free(buffer_socket_instruccion);
    return NULL;
}

    void thread_atender_get_free_space(void* arg) {
    buffer_socket* buffer_socket_space = (buffer_socket*) arg;
    t_buffer* buffer = buffer_socket_space->buffer;
    int socket = buffer_socket_space->socket_cpu;

    t_pcb_init* pcb_init = deserializar_pcb_init(buffer);
    char* pid_str = string_itoa(pcb_init -> pid);
    if (!dictionary_has_key(instrucciones_por_pid, pid_str)) {
        cargar_proceso(pcb_init -> pid, pcb_init -> path);      
    }
    int libre = 100000; // mock int32_t libre = htonl(100000);  mock convertido a orden de red
    log_info(logger, "Solicitud de espacio %d", libre);
    send(socket_cpu, &libre, sizeof(int), 0);
    free(buffer_socket_space->buffer->stream);
    free(buffer_socket_space->buffer);
    free(buffer_socket_space);
    return NULL;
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
    pthread_mutex_lock(&mutex_diccionario);
    dictionary_put(instrucciones_por_pid, pid_str, instrucciones);
    pthread_mutex_unlock(&mutex_diccionario);
    sem_post(&hay_procesos_diccionario);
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
