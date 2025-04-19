#ifndef KERNEL_H_
#define KERNEL_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include "utils/sockets.h"
#include <pthread.h>

    typedef struct {
        int socket_dispatch, socket_interrupt; // Sockets
        pthread_t hilo_cpu;
    } Cpu;

    typedef struct {
        int socket_io; // Sockets
        pthread_t hilo_io;
    } Io;

    extern t_log* logger;
	extern t_config* config;
    extern char* ip_memoria;
    extern char* puerto_memoria;
    extern char* puerto_escucha_dispatch;
    extern char* puerto_escucha_interrupt;
    extern char* puerto_escucha_io;
    extern pthread_t hilo_escucha_cpu;
    extern pthread_t hilo_escucha_io;
    extern t_list *cpu_list;
    extern t_list *io_list;


    void iniciar_logger();
    void iniciar_config();
    void iniciar_servidores();
    void iniciar_hilos_de_escucha();
    void* recepcion_cpu(void*);
    void* recepcion_io(void*);
    void* cpu_handshake(void* cpu);
    void* io_handshake(void* io);
    void cerrar_estructuras();
    void conectar_memoria();

#endif
