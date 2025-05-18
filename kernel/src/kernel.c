#include "kernel.h"

    t_log* logger;
	t_config* config;
    char* ip_memoria;
    char* puerto_memoria;
    char* puerto_escucha_dispatch;
    char* puerto_escucha_interrupt;
    char* puerto_escucha_io;
    int server_cpu_dispatch;
    int server_cpu_interrupt;
    int server_io;
    pthread_t hilo_escucha_cpu;
    pthread_t hilo_escucha_io;
    t_list *cpu_list;
    t_list *io_list;
    Cpu *cpu;
    Io *io;

    t_list* cola_new;
    t_list* cola_ready;  
    pthread_mutex_t mutex_cola_new;
    sem_t hay_procesos_new;
    sem_t hay_cpus_disponibles;
    char* algoritmo_cola_new;
    int tiempo_suspension;
    sem_t hay_procesos_ready;
    sem_t hay_ios;
    pthread_mutex_t mutex_cola_ready;
    pthread_mutex_t mutex_lista_cpu;
    pthread_mutex_t mutex_lista_io;
    pthread_t hilo_escucha_operacion;
    int contador_pid=0;

    int main(int argc, char* argv[]) {
    

        iniciar_logger();
        
        iniciar_config();
    
        iniciar_estructuras();
    
        iniciar_servidores();
    
        iniciar_hilos_de_escucha();
    
    
        log_info(logger, "Presione Enter para iniciar el Planificador de Largo Plazo...");
        getchar();
    
        conectar_memoria();
    
    
        // Iniciar hilos de planificadores
        pthread_t hilo_plp, hilo_plc;
        pthread_create(&hilo_plp, NULL, planificador_largo_plazo, NULL);
        pthread_create(&hilo_plc, NULL, planificador_corto_plazo, NULL);
    
        //saludar("kernel");
    
        pthread_join(hilo_escucha_cpu, NULL);
        pthread_join(hilo_escucha_io, NULL);
    
        pthread_join(hilo_plp, NULL);
        pthread_join(hilo_plc, NULL);
    
          //cerrar_estructuras();
        return 0;
    }
    

void iniciar_logger(){
    logger = log_create("kernel.log", "KERNEL", true, LOG_LEVEL_TRACE);

    log_info(logger, "logger creado");
}

void iniciar_config(){
    config = config_create("/home/utnso/tp-2025-1c-SMPJL2025/kernel/kernel.config");

    ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");
    puerto_escucha_dispatch = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");
    puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
    log_info(logger, "configs inicializadas");
}

void iniciar_servidores(){
    server_cpu_dispatch = iniciar_servidor(puerto_escucha_dispatch);
    server_cpu_interrupt = iniciar_servidor(puerto_escucha_interrupt);
    server_io = iniciar_servidor(puerto_escucha_io);
    log_info(logger, "abriendo servers");
    }

void iniciar_hilos_de_escucha(){
    log_info(logger, "abriendo hilo cpu");
    pthread_create(&hilo_escucha_cpu, NULL, recepcion_cpu, NULL);
    log_info(logger, "abriendo hilo io");
    pthread_create(&hilo_escucha_io, NULL, recepcion_io, NULL);
}

void iniciar_estructuras(){

    cpu_list = list_create();
    io_list = list_create();
    
    // Inicializar colas
    if (strcmp(algoritmo_cola_new, "FIFO") == 0) {
        cola_new = list_create();
    } else if (strcmp(algoritmo_cola_new, "PMCP") == 0) {
        cola_new  = list_sorted_create(comparar_tamanio_procesos);
    }
    cola_ready = list_create();
    
    // Inicializar sincronización
    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_lista_cpu, NULL);
    pthread_mutex_init(&mutex_lista_io, NULL);
    sem_init(&hay_procesos_new, 0, 0);
    sem_init(&hay_procesos_ready, 0, 0);
    sem_init(&hay_ios, 0, 0);
    sem_init(&hay_cpus_disponibles,0,0);
}

bool comparar_tamanio_procesos(void* proc1, void* proc2) {
    return ((Pcb*)proc1)->tamanio < ((Pcb*)proc2)->tamanio;
}

void cerrar_estructuras(){
    list_destroy(cpu_list);
    list_destroy(io_list);
    list_destroy(cola_new);
    list_destroy(cola_ready);
    pthread_mutex_destroy(&mutex_cola_new);
    pthread_mutex_destroy(&mutex_cola_ready);
    sem_destroy(&hay_procesos_new);
    sem_destroy(&hay_procesos_ready);
}

void conectar_memoria(){
    log_info(logger, "abriendo comunicacion con memoria");
    int coneccion_memoria = crear_conexion(ip_memoria, puerto_memoria);
    enviarHandshake(coneccion_memoria);
    log_info(logger, "Handshake enviado a memoria");
}

void* recepcion_cpu(void*){

    while(true){
        cpu = malloc(sizeof(Cpu));
        log_info(logger, "esperando cliente dispatch");
        cpu->socket_dispatch = esperar_cliente(server_cpu_dispatch);
        log_info(logger, "esperando cliente interrupt");
        cpu->socket_interrupt = esperar_cliente(server_cpu_interrupt);

        int handshake_dispatch = recibir_handshake(cpu->socket_dispatch);
        int handshake_interrupt = recibir_handshake(cpu->socket_interrupt);
        log_info(logger, "handshakes de dispatch e interrupt recibidos");

        pthread_mutex_lock(&mutex_lista_cpu);
        list_add(cpu_list, (void*) cpu);
        pthread_mutex_unlock(&mutex_lista_cpu);
        
        sem_post(&hay_cpus_disponibles);

        log_debug(logger, "Añade cpu!");
    }
}

void* recepcion_io(void*){
    while(true){
        io = malloc(sizeof(Io));
        log_info(logger, "esperando cliente io");
        io->socket_io = esperar_cliente(server_io);

        int handshake_io = recibir_handshake(io->socket_io);
        t_paquete* paquete_nombre = recibir_paquete(io->socket_io);
        io->nombre = deserializar_string(paquete_nombre->buffer);
        log_info(logger, "handshake de io recibido");

        pthread_mutex_lock(&mutex_lista_io);
        list_add(io_list, io);
        pthread_mutex_unlock(&mutex_lista_io);
        sem_post(&hay_ios);

        log_info(logger, "Añade io!");
    }
}


void* escucha_operacion(void* arg){
    Cpu* cpu = (Cpu*) arg;

    while(1){
        t_paquete* paquete = recibir_paquete(cpu->socket_dispatch);

        switch(paquete->codigo_operacion){
            case IO:
                manejar_io(paquete);
                break;
            case INIT_PROC:
                manejar_init_proc(paquete);
                break;
            case DUMP_MEMORY:
                manejar_dump_memory(paquete);
                break;
            case EXIT_OP:
                manejar_exit(paquete);
                break;
        }
        free(paquete->buffer->stream);
	    free(paquete->buffer);
	    free(paquete);
    }
        
}

void* planificador_corto_plazo(void*){

    while(true){
    
    sem_wait(&hay_procesos_ready);
    sem_wait(&hay_cpus_disponibles);

    pthread_mutex_lock(&mutex_cola_ready);
    Pcb* pcb_exec = list_get(cola_ready,0);
    pthread_mutex_unlock(&mutex_cola_ready);    

    pcb_exec->estado = EXEC;
    log_debug(logger, "## (&d) Pasa del estado READY al estado EXEC", pcb_exec->pid);

    pthread_mutex_lock(&mutex_lista_cpu);
    Cpu* cpu_exec= list_get(cpu_list,0);
    pthread_mutex_unlock(&mutex_lista_cpu);
    
    enviar_pcb_exec(cpu_exec, pcb_exec);
    pthread_create(&hilo_escucha_operacion, NULL, escucha_operacion, cpu_exec);

    free(pcb_exec);
    free(cpu_exec);

    }

}

void* planificador_largo_plazo(void* arg) {
    while (true) {
        sem_wait(&hay_procesos_new); // Esperar procesos en NEW
        
        pthread_mutex_lock(&mutex_cola_new);
        Pcb* proceso = list_remove(cola_new, 0);
        pthread_mutex_unlock(&mutex_cola_new);
        
        // Consultar a Memoria
        if (solicitar_espacio_memoria(proceso)) {
            log_info(logger, "## (%d) - Cargado en memoria - Estado: READY", proceso->pid);
            
            pthread_mutex_lock(&mutex_cola_ready);
            list_add(cola_ready, proceso);
            sem_post(&hay_procesos_ready); // Notificar a PLC
            pthread_mutex_unlock(&mutex_cola_ready);
        } else {
            log_info(logger, "## (%d) - Memoria llena, reintentando...", proceso->pid);
            pthread_mutex_lock(&mutex_cola_new);
            list_add(cola_new, proceso);
            pthread_mutex_unlock(&mutex_cola_new);
        }
    }
    return NULL;
}

void manejar_init_proc(t_paquete* paquete) {

    t_pcb_init* pcb_init = deserializar_pcb_init(paquete->buffer);
    // Recibir parametros desde la CPU
    
    Pcb* nuevo = malloc(sizeof(Pcb));
    nuevo->pid = generar_pid();
    nuevo->tamanio = pcb_init->tamanio;
    nuevo->estado = NEW;
    nuevo->inicializador_pcb= malloc(sizeof(t_pcb_init));
    nuevo->inicializador_pcb = pcb_init;

    free(pcb_init->path);
    free(pcb_init);
    
    pthread_mutex_lock(&mutex_cola_new);
    list_add(cola_new, nuevo);
    sem_post(&hay_procesos_new); // Notificar a PLP
    pthread_mutex_unlock(&mutex_cola_new);
    
    log_info(logger, "## (%d) Se crea el proceso - Estado: NEW", nuevo->pid);
}

int generar_pid() {
    return contador_pid++;
}

void manejar_io(t_paquete* paquete){
    
}

void manejar_dump_memory(t_paquete* paquete){
    //TODO
}

void manejar_exit(t_paquete* paquete){
    //TODO
}


int solicitar_espacio_memoria(Pcb* proceso){

    int coneccion_memoria = crear_conexion(ip_memoria, puerto_memoria);

    enviar_pcb_init(coneccion_memoria, proceso->inicializador_pcb);
 
    return recibir_handshake;
}
