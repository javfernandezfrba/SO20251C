#include <memoria.h> 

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
    void* memoria_user = NULL;
    uint32_t TAM_MEMORIA;
    uint32_t TAM_PAGINA;
    uint32_t CANT_MARCOS = 0;
    bool* marcos_libres = NULL;
    tabla_pagina_t*** tablas_por_proceso = NULL;
    t_dictionary* procesos_en_memoria;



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
        case OP_READ:
            atender_read(buffer, cliente_fd);
            break;
        case OP_WRITE:
            atender_write(buffer, cliente_fd);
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
    procesos_en_memoria = dictionary_create();

    pthread_mutex_init(&mutex_diccionario, NULL);
    sem_init(&hay_procesos_diccionario, 0, 0);
    TAM_MEMORIA   = config_get_int_value(config, "TAM_MEMORIA");
    TAM_PAGINA    = config_get_int_value(config, "TAM_PAGINA");
    ENTRADAS_POR_TABLA = config_get_int_value(config, "ENTRADAS_POR_TABLA");
    CANTIDAD_NIVELES   = config_get_int_value(config, "CANTIDAD_NIVELES");

    CANT_MARCOS = TAM_MEMORIA / TAM_PAGINA;
    log_info(logger, "Memoria principal creada: %d bytes (%d marcos de %d bytes)", TAM_MEMORIA, CANT_MARCOS, TAM_PAGINA);
    
    for (int pid = 0; pid < 100; pid++) { // cualquier numero
        tablas_por_proceso[pid] = malloc(sizeof(tabla_pagina_t*) * CANTIDAD_NIVELES);
        for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
            tablas_por_proceso[pid][nivel] = malloc(sizeof(tabla_pagina_t));
            tablas_por_proceso[pid][nivel]->entradas = calloc(ENTRADAS_POR_TABLA, sizeof(uint32_t));
        }
    }

    log_info(logger, "Tablas de páginas inicializadas: %d niveles, %d entradas por tabla", 
             CANTIDAD_NIVELES, ENTRADAS_POR_TABLA);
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

    void atender_init_proc(t_buffer* buffer, int socket_kernel) {
    t_request_init_proc* req = deserializar_init_proc(buffer);
    uint32_t pid = req->pid;
    uint32_t tamanio = req->tamanio_bytes;
    free(req);

    uint32_t paginas_necesarias = (tamanio + TAM_PAGINA - 1) / TAM_PAGINA;
    uint32_t marcos_libres_actuales = 0;

    for (int i = 0; i < CANT_MARCOS; i++) {
        if (marcos_libres[i]) marcos_libres_actuales++;
    }

    /*if (marcos_libres_actuales < paginas_necesarias) {
        log_warning(logger, "PID %d: No hay suficientes marcos (%d requeridos)", pid, paginas_necesarias);
        enviar_error(socket_kernel, "No hay memoria disponible");
        return;
    }*/

    // estructura del proceso
    proceso_memoria_t* nuevo = malloc(sizeof(proceso_memoria_t));
    nuevo->pid = pid;
    nuevo->marcos_asignados = list_create();
    nuevo->suspendido = false;

    // asignar marcos
    for (int i = 0; i < CANT_MARCOS && paginas_necesarias > 0; i++) {
        if (marcos_libres[i]) {
            marcos_libres[i] = false;
            int* marco = malloc(sizeof(int));
            *marco = i;
            list_add(nuevo->marcos_asignados, marco);
            paginas_necesarias--;
        }
    }

    int paginas_totales = list_size(nuevo->marcos_asignados);

    for (int pagina_logica = 0; pagina_logica < paginas_totales; pagina_logica++) {
    // Paso 1: obtener el marco físico asignado
    int* marco = list_get(nuevo->marcos_asignados, pagina_logica);

    // Paso 2: calcular los índices para cada nivel
    int indices[CANTIDAD_NIVELES];
    int bits_por_nivel = log2(ENTRADAS_POR_TABLA);  // con 4 entradas por tabla, cada índice tiene 2 bits

    int pagina = pagina_logica;
    for (int nivel = CANTIDAD_NIVELES - 1; nivel >= 0; nivel--) {
        indices[nivel] = pagina % ENTRADAS_POR_TABLA;
        pagina /= ENTRADAS_POR_TABLA;
    }

    // Paso 3: recorrer los niveles
    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
        if (nivel == CANTIDAD_NIVELES - 1) {
            // Último nivel: guardar el marco
            tablas_por_proceso[pid][nivel]->entradas[indices[nivel]] = *marco;
        } else {
            // Niveles intermedios: opcional si implementás estructura enlazada
            // Por ahora no necesitas guardar nada
        }
    }

    log_info(logger, "PID %d - Página lógica %d asignada a marco %d", pid, pagina_logica, *marco);
}


    // guardar en diccionario
    char* pid_str = string_itoa(pid);
    dictionary_put(procesos_en_memoria, pid_str, nuevo);

    log_info(logger, "PID %d: Proceso creado con %d marcos asignados", pid, list_size(nuevo->marcos_asignados));

    // Responder al kernel
    enviar_confirmacion(socket_kernel, "Proceso creado correctamente");
}

    void atender_get_frame(t_buffer* buffer, int socket_cpu) {
    t_request_get_frame* req = malloc(sizeof(t_request_get_frame));
    memcpy(&req->pid, buffer->stream, sizeof(uint32_t));
    memcpy(&req->direccion_logica, buffer->stream + sizeof(uint32_t), sizeof(uint32_t));

    uint32_t pid = req->pid;
    uint32_t dir_logica = req->direccion_logica;

    free(req);
    uint32_t pagina_logica = dir_logica / TAM_PAGINA;

    int indices[CANTIDAD_NIVELES];
    int bits_por_nivel = log2(ENTRADAS_POR_TABLA);
    uint32_t temp = pagina_logica;

    for (int nivel = CANTIDAD_NIVELES - 1; nivel >= 0; nivel--) {
        indices[nivel] = temp % ENTRADAS_POR_TABLA;
        temp /= ENTRADAS_POR_TABLA;
    }

    uint32_t marco;
    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
        if (nivel == CANTIDAD_NIVELES - 1) {
            marco = tablas_por_proceso[pid][nivel]->entradas[indices[nivel]];
        }
        usleep(RETARDO_MEMORIA * 1000); 
        log_info(logger, "PID %d - Acceso a tabla nivel %d - Entrada %d", pid, nivel, indices[nivel]);
    }

    log_info(logger, "PID %d - Obtener marco - Página lógica: %d - Marco: %d", pid, pagina_logica, marco);

    t_response_get_frame resp;
    resp.nro_marco = marco;

    send(socket_cpu, &resp, sizeof(resp), 0);
}

    void atender_read(t_buffer* buffer, int socket_cpu) {
    t_request_read req;
    memcpy(&req, buffer->stream, sizeof(t_request_read));

    uint32_t pid = req.pid;
    uint32_t dir_logica = req.direccion_logica;
    uint32_t pagina_logica = dir_logica / TAM_PAGINA;
    uint32_t offset = dir_logica % TAM_PAGINA;

    int indices[CANTIDAD_NIVELES];
    uint32_t temp = pagina_logica;
    for (int i = CANTIDAD_NIVELES - 1; i >= 0; i--) {
        indices[i] = temp % ENTRADAS_POR_TABLA;
        temp /= ENTRADAS_POR_TABLA;
    }

    uint32_t marco = tablas_por_proceso[pid][CANTIDAD_NIVELES - 1]->entradas[indices[CANTIDAD_NIVELES - 1]];

    usleep(RETARDO_MEMORIA * 1000);

    uint8_t* direccion_fisica = memoria_user + marco * TAM_PAGINA + offset;
    uint8_t valor = *direccion_fisica;

    log_info(logger, "READ PID %d - Lógica %u → Marco %u + Offset %u = Valor %u", pid, dir_logica, marco, offset, valor);

    t_response_read resp = { .valor = valor };
    send(socket_cpu, &resp, sizeof(resp), 0);
}

    void atender_write(t_buffer* buffer, int socket_cpu) {
    t_request_write req;
    memcpy(&req, buffer->stream, sizeof(t_request_write));

    uint32_t pid = req.pid;
    uint32_t dir_logica = req.direccion_logica;
    uint8_t valor = req.valor;

    uint32_t pagina_logica = dir_logica / TAM_PAGINA;
    uint32_t offset = dir_logica % TAM_PAGINA;

    int indices[CANTIDAD_NIVELES];
    uint32_t temp = pagina_logica;
    for (int i = CANTIDAD_NIVELES - 1; i >= 0; i--) {
        indices[i] = temp % ENTRADAS_POR_TABLA;
        temp /= ENTRADAS_POR_TABLA;
    }

    uint32_t marco = tablas_por_proceso[pid][CANTIDAD_NIVELES - 1]->entradas[indices[CANTIDAD_NIVELES - 1]];

    usleep(RETARDO_MEMORIA * 1000);

    uint8_t* direccion_fisica = memoria_user + marco * TAM_PAGINA + offset;
    *direccion_fisica = valor;

    log_info(logger, "WRITE PID %d - Lógica %u → Marco %u + Offset %u = Escrito %u", pid, dir_logica, marco, offset, valor);

    t_response_write resp = { .exito = true };
    send(socket_cpu, &resp, sizeof(resp), 0);
}

    #include <time.h>      // para time()
#include "memoria.h"

// ... otras includes ...

void atender_dump_memory(int socket_cpu, t_buffer* buffer) {
    t_request_dump_memory req;
    memcpy(&req, buffer->stream, sizeof(req));
    uint32_t pid = req.pid;

    proceso_memoria_t* proc = dictionary_get(procesos_en_memoria, string_itoa(pid));
    uint32_t num_paginas = list_size(proc->marcos_asignados);
    uint32_t bytes_totales = num_paginas * TAM_PAGINA;

    time_t now = time(NULL);
    char* filename = string_from_format("%s/%d-%ld.dmp",
                                        dump_path, pid, now);
    FILE* f = fopen(filename, "wb");
    if (!f) {
        log_error(logger, "PID %u: No se pudo crear dump %s", pid, filename);
        t_response_dump_memory resp = { .success = false };
        send(socket_cpu, &resp, sizeof(resp), 0);
        free(filename);
        return;
    }

    for (int i = 0; i < num_paginas; i++) {
        int* marco_ptr = list_get(proc->marcos_asignados, i);
        uint32_t marco = *marco_ptr;
    
        void* inicio = memoria_user + marco * TAM_PAGINA;
        fwrite(inicio, 1, TAM_PAGINA, f);
    }
    fclose(f);

    log_info(logger, "PID %u: Memory dump creado en %s", pid, filename);

    t_response_dump_memory resp = { .success = true };
    send(socket_cpu, &resp, sizeof(resp), 0);

    free(filename);
}

    void atender_suspension(int socket_cpu, t_buffer* buffer) {
    uint32_t pid;
    memcpy(&pid, buffer->stream, sizeof(uint32_t));

    char* pid_str = string_itoa(pid);
    proceso_memoria_t* proc = dictionary_get(procesos_en_memoria, pid_str);
    free(pid_str);

    off_t offset = pid * TAM_MEMORIA;
  
    ftruncate(fd_swapfile, offset + TAM_MEMORIA);

    t_list* lista = proc->marcos_asignados;
    for (int i = 0; i < list_size(lista); i++) {
        int* marco_ptr = list_get(lista, i);
        uint32_t marco = *marco_ptr;

        void* inicio = memoria_user + marco * TAM_PAGINA;

        usleep(RETARDO_SWAP * 1000);

        pwrite(fd_swapfile, inicio, TAM_PAGINA, offset + i * TAM_PAGINA);
    }

    for (int i = 0; i < list_size(lista); i++) {
        int* marco_ptr = list_get(lista, i);
        marcos_libres[*marco_ptr] = true;
        free(marco_ptr);
    }
    list_clean(lista);  // queda vacío

    proc->suspendido = true;

    log_info(logger, "PID %u: suspendido en SWAP (offset %ld)", pid, offset);

    t_response_write resp = { .exito = true }; 
    send(socket_cpu, &resp, sizeof(resp), 0);
}

void atender_desuspension(int socket_cpu, t_buffer* buffer) {
    uint32_t pid;
    memcpy(&pid, buffer->stream, sizeof(uint32_t));

    char* pid_str = string_itoa(pid);
    proceso_memoria_t* proc = dictionary_get(procesos_en_memoria, pid_str);
    free(pid_str);

    off_t offset = pid * TAM_MEMORIA;
    t_list* lista = proc->marcos_asignados;

    uint32_t num_paginas = list_size(lista); 
    for (int i = 0; i < num_paginas; i++) {
        
        for (uint32_t m = 0; m < CANT_MARCOS; m++) {
            if (marcos_libres[m]) {
                marcos_libres[m] = false;
                int* marco_ptr = malloc(sizeof(int));
                *marco_ptr = m;
                list_add(lista, marco_ptr);

                usleep(RETARDO_SWAP * 1000);
                void* destino = memoria_user + m * TAM_PAGINA;
                pread(fd_swapfile, destino, TAM_PAGINA, offset + i * TAM_PAGINA);
                break;
            }
        }
    }

    proc->suspendido = false;
    log_info(logger, "PID %u: des-suspendido, reasignados %d páginas", pid, num_paginas);

    t_response_write resp = { .exito = true };
    send(socket_cpu, &resp, sizeof(resp), 0);
}

    #include "memoria.h"

// Estructura de petición para EXIT (en memoria.h ya existe t_request_exit similar).
// typedef struct { uint32_t pid; } t_request_exit;
// typedef struct { bool success; } t_response_exit;

void atender_exit(int socket_cpu, t_buffer* buffer) {
    t_request_exit req;
    memcpy(&req, buffer->stream, sizeof(req));
    uint32_t pid = req.pid;

    char* pid_str = string_itoa(pid);
    proceso_memoria_t* proc = dictionary_get(procesos_en_memoria, pid_str);
    free(pid_str);

    t_list* marcos = proc->marcos_asignados;
    for (int i = 0; i < list_size(marcos); i++) {
        int* m = list_get(marcos, i);
        marcos_libres[*m] = true;
        free(m);
    }
    list_destroy(marcos);

    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
        free(tablas_por_proceso[pid][nivel]->entradas);
        free(tablas_por_proceso[pid][nivel]);
    }
    free(tablas_por_proceso[pid]);

    dictionary_remove_and_destroy(procesos_en_memoria, string_itoa(pid), free);

    log_info(logger,
             "## PID: %u - Proceso finalizado y recursos liberados", pid);

    t_response_exit resp = { .success = true };
    send(socket_cpu, &resp, sizeof(resp), 0);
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
