#ifndef KERNEL_H_
#define KERNEL_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>
#include "utils/sockets.h"
#include <pthread.h>
#include <string.h>
#include <commons/collections/queue.h>
#include <stdbool.h>
#include <commons/temporal.h>
#include <semaphore.h>

    typedef struct {
        int32_t socket_dispatch, socket_interrupt; // Sockets
        pthread_t hilo_cpu;
    } Cpu;

    typedef struct {
        int32_t socket_io; // Sockets
        pthread_t hilo_io;
    } Io;

    typedef enum {
        NEW,
        READY,
        EXEC,
        BLOCKED,
        SUSPENDED_READY,
        SUSPENDED_BLOCKED,
        EXIT
    } T_estado; // Estados del proceso
    typedef struct {
        int32_t pid;              
        int32_t pc;                
        int tamanio;              
        T_estado estado;          
    
        int estimado_rafaga;      
        bool inicializado;        // aceptado por Memoria 
    
        // Métricas
        uint32_t contador_new;     // Veces que estuvo en NEW
        uint32_t tiempo_new;       // Tiempo total acumulado en NEW
    
    } Pcb;
    
    typedef enum {
        IO,
        INIT_PROC,
        DUMP_MEMORY,
        EXIT_OP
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
    extern pthread_t hilo_escucha_operacion;
    extern t_list *cpu_list;
    extern t_list *io_list;
    extern sem_t hay_ios;
    extern int server_cpu_dispatch;
    extern int server_cpu_interrupt;
    extern int server_io;
    extern int contador_pid;
    extern t_list* cola_new;
    extern t_list* cola_ready;  
    extern pthread_mutex_t mutex_cola_new;
    extern sem_t hay_procesos_new;
    extern char* algoritmo_cola_new;
    extern int tiempo_suspension;
    extern sem_t hay_procesos_ready;
    extern pthread_mutex_t mutex_cola_ready;
    extern sem_t hay_cpus_disponibles;
    extern pthread_mutex_t mutex_lista_cpu;
    extern pthread_mutex_t mutex_lista_io;


    void iniciar_logger();
    void iniciar_config();
    void iniciar_servidores();
    void iniciar_hilos_de_escucha();
    void* recepcion_cpu(void*);
    void* recepcion_io(void*);
    void cerrar_estructuras();
    void conectar_memoria();
    void* escucha_operacion(void* arg);
    void* planificador_corto_plazo(void*);
    void manejar_io(int socket_cpu);
    void manejar_dump_memory(int socket_cpu);
    void manejar_exit(int socket_cpu);
    int generar_pid();
    bool comparar_tamanio_procesos(Pcb* proc1, Pcb* proc2);
    bool solicitar_espacio_memoria(Pcb* proceso);

    void iniciar_estructuras();
    void manejar_init_proc(int socket);
    void* planificador_largo_plazo(void* arg);

#endif