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


int main(int argc, char* argv[]) {
    

    iniciar_logger();
    
    iniciar_config();

    iniciar_estructuras();

    iniciar_servidores();

    iniciar_hilos_de_escucha();

    //conectar_memoria();

    //cerrar_estructuras();
    
    //saludar("kernel");

    pthread_join(hilo_escucha_cpu, NULL);
    pthread_join(hilo_escucha_io, NULL);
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
    int err_cpu = pthread_create(&hilo_escucha_cpu, NULL, recepcion_cpu, NULL);
    log_info(logger, "abriendo hilo io");
    int err_io = pthread_create(&hilo_escucha_io, NULL, recepcion_io, NULL);
}

void iniciar_estructuras(){
    cpu_list = list_create();
    io_list = list_create();
}

void cerrar_estructuras(){
    list_destroy(cpu_list);
    list_destroy(io_list);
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

        list_add(cpu_list, (void*) cpu);
        log_debug(logger, "Añade cpu!");
    }
}

void* recepcion_io(void*){
    while(true){
        io = malloc(sizeof(Io));
        log_info(logger, "esperando cliente io");
        io->socket_io = esperar_cliente(server_io);

        int handshake_io = recibir_handshake(io->socket_io);
        log_info(logger, "handshake de io recibido");

        list_add(io_list);
        log_info(logger, "Añade io!");
    }
}


void* escucha_operacion(void* arg){
    Cpu* cpu = (Cpu*) arg;

    while(1){
        Cod_operacion codigo_op = recibir_operacion(cpu->socket_dispatch);

        switch(codigo_op){
            case IO:
                //TODO(SEGURO HAGO UN HILO BUSCAR_IO)
                break;
            case INIT_PROC:
                //TODO(SEGURO SE HACE UNA FUNCION CREAR_NUEVO_PROC)
                break;
            case DUMP_MEMORY:
                //TODO
                break;
            case EXIT;
                //TODO
                break;
        }
    }
        
}

void* planificador_corto(void*){

    while(true){
    
    sem_wait(&hay_procesos_ready);
    sem_wait(&hay_cpus_disponibles);

    Pcb* pcb_exec = malloc(sizeof(Pcb));

    pthread_mutex_lock(&mutex_cola_ready);
    pcb_exec = queue_pop(cola_ready);
    pthread_mutex_unlock(&mutex_cola_ready);    


    Cpu* cpu_exec = malloc(sizeof(Cpu));
    pthread_mutex_lock(&mutex_lista_cpu);
    cpu_exec= list_get(&cpu_list);
    pthread_mutex_unlock(&mutex_lista_cpu);
    
    enviar_pcb_exec(cpu_exec, pcb_exec);
    pthread_create(&hilo_escucha_operacion, NULL, escucha_operacion, cpu_exec);

    free(pcb_exec);
    free(cpu_exec);

    }

}

