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
    pthread hilo_escucha_cpu;
    pthread hilo_escucha_io;
    t_list *cpu_list;
    t_list *io_list;

int main(int argc, char* argv[]) {
    

    iniciar_logger();
    
    iniciar_config();

    //iniciar_estructuras();

    iniciar_servidores();

    iniciar_hilos_de_escucha();

    conectar_memoria();

    cerrar_estructuras();
    
    //saludar("kernel");
    return 0;
}


void iniciar_logger(){
    logger = log_create("kernel.log", "KERNEL", false, LOG_LEVEL_TRACE);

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
    int err_cpu = pthread_create(&hilo_escucha_cpu, NULL, recepcion_cpu, NULL);
    int err_io = pthread_create(&hilo_escucha_io, NULL, recepcion_io, NULL);
}

void iniciar_estructuras(){
    cpu_list = list_create();
    io_list = list_create();
}

void cerrar_estructuras(){
    cpu_list = list_destroy();
    io_list = list_destroy();
}

void conectar_memoria(){
    log_info(logger, "abriendo comunicacion con memoria");
    int coneccion_memoria = crear_conexion(ip_memoria, puerto_memoria);
    enviarHandshake(coneccion_memoria);
    log_info(logger, "Handshake enviado a memoria")
}

void* recepcion_cpu(void*){

    while(true){
        Cpu *cpu = malloc(sizeof(Cpu));
        cpu->socket_dispatch = esperar_cliente(server_cpu_dispatch);
        cpu->socket_interrupt = esperar_cliente(server_cpu_interrupt);

        int err = pthread_create(&cpu->hilo_io, NULL, cpu_handshake, (void *) cpu);
        //list_add(cpu_list, (void*) cpu);
        log_debug(logger, "Añade cpu!");
    }
}

void* recepcion_io(void*){
    while(true){
        Io* io = malloc(sizeof(Io));
        io->socket_io = esperar_cliente(server_io);

        int err = pthread_create(&io->hilo_io, NULL, io_handshake, (void)*io);
        log_debug(logger, "Añade io!");
    }
}

void* cpu_handshake(void* cpu){
    Cpu* cpu = (Cpu*) cpu;

    int handshake_dispatch = recibir_handshake(cpu->socket_dispatch);
    int handshake_interrupt = recibir_handshake(cpu->socket_interrupt);
    log_info(logger, "handshakes de dispatch e interrupt recibidos");

    close(cpu->socket_dispatch);
    close(cpu->socket_interrupt);
    free(cpu);
}

void io_handshake(void* io){
    Io* io = (Io*) io;

    int handshake_io = recibir_handshake(io->socket_io);
    log_info(logger, "handshake de io recibido");

    close(io->socket_io);
    free(io);
}