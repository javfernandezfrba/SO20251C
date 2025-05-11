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
        int socket_cpu = *(int*) socket; // int socket_cpu = *((int*)arg); free(arg);

        int handshake_hilo = recibir_handshake(socket_cpu);
        log_info(logger, "handshake realizado", socket_cpu);

        switch (handshake_hilo) {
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
 

   /* void recepcion_conexiones() {
        while(true){
        int socket_handshake= esperar_cliente(socket_escucha);

        pthread_t hilo;
        int err = pthread_create(&hilo, NULL, handshake, NULL);
        }
    } */

    void recepcion_conexiones() {
    while (true) {
        int* socket_fd = malloc(sizeof(int));
        *socket_fd = esperar_cliente(server_memoria);

        pthread_t hilo;
        pthread_create(&hilo, NULL, handshake, socket_fd);
        pthread_detach(hilo);
    }
}



    void iniciar_estructuras(void) {
    instrucciones_por_pid = dictionary_create();
    metricas_por_pid      = calloc(1000, sizeof(metricas_t));
    log_info(logger, "Estructuras de memoria inicializadas");
    }
   

    void atender_get_instruction(int socket_cpu) {
    // int pid, pc;

    t_request_get_instruction req;
    size_t to_recv = sizeof(req), total = 0;
    char* ptr = (char*)&req;
    while (total < to_recv) {
        ssize_t n = recv(socket_cpu, ptr + total, to_recv - total, 0);
        total += n;
    }

    uint32_t pid = ntohl(req.pid);
    uint32_t pc  = ntohl(req.pc);

    char* pid_str = string_itoa(pid);

    if (!dictionary_has_key(instrucciones_por_pid, pid_str)) {
        cargar_proceso(pid);      
    }

    t_list* lista = dictionary_get(instrucciones_por_pid, pid_str);
    free(pid_str);

    char* instruccion = list_get(lista, pc);
    log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s", pid, pc, instruccion);

    uint32_t len = strlen(instruccion) + 1; 

    t_response_get_instruction resp;
    resp.length = htonl(len);

    size_t to_send = sizeof(resp), sent = 0;
    char* send_ptr = (char*)&resp;
    while (sent < to_send) {
        ssize_t n = send(socket_cpu, send_ptr + sent, to_send - sent, 0);
        sent += n; 
    }
    sent = 0;
    to_send = len;
    send_ptr = instruccion;
    while (sent < to_send) {
        ssize_t n = send(socket_cpu, send_ptr + sent, to_send - sent, 0);
        sent += n; 
    }

    metricas_por_pid[pid].instrucciones_solicitadas++;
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
