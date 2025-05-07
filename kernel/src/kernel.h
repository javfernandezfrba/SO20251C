#ifndef KERNEL_H_
#define KERNEL_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>
#include "utils/sockets.h"
#include <pthread.h>

    typedef struct {
        int32_t socket_dispatch, socket_interrupt; // Sockets
        pthread_t hilo_cpu;
    } Cpu;

    typedef struct {
        int32_t socket_io; // Sockets
        pthread_t hilo_io;
    } Io;

    
    typedef struct {
        int32_t pid;
        int32_t pc;
        //Metricas_Estado met_est;
        //Metricas_Tiempo met_tem;
    } Pcb;
    
    typedef enum {
        IO,
        INIT_PROC,
        DUMP_MEMORY,
        EXIT
    } Cod_operacion;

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
    void cerrar_estructuras();
    void conectar_memoria();
    void* escucha_operacion(void* arg);
    void* planificador_corto(void*);

#endif
