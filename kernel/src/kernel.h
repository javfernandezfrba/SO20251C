#ifndef KERNEL_H_
#define KERNEL_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <commons/collections/queue.h>
#include "utils/sockets.h"
#include "utils/serialization.h"
#include <pthread.h>
#include <string.h>
#include <commons/collections/queue.h>
#include <commons/temporal.h>
#include <stdbool.h>
#include <commons/temporal.h>
#include <semaphore.h>

// === ESTRUCTURAS ===

typedef struct {
    int cpu_id;
    int socket_dispatch;
    int socket_interrupt;
} Cpu;

typedef struct {
    int32_t pid;              
    int32_t pc;
    int32_t cpu_id;                
    int tamanio;              
    T_estado* estado;          

    int estimado_rafaga;      
    bool inicializado;        

    // Métricas por estado (veces)
    uint32_t contador_new;
    uint32_t contador_ready;
    uint32_t contador_exec;
    uint32_t contador_blocked;
    uint32_t contador_suspended_ready;

    // Métricas por estado (tiempos acumulados)
    temporal_t* tiempo_new;
    temporal_t* tiempo_ready;
    temporal_t* tiempo_exec;
    temporal_t* tiempo_blocked;
    temporal_t* tiempo_suspended_ready;

    // Para calcular duración de cada estado
    temporal_t* tiempo_inicio_estado;

    // Info de INIT_PROC
    t_pcb_init* inicializador_pcb;

    // Protege los cambios de estado
    pthread_mutex_t mutex_estado;
    
} Pcb;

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
    int socket_io;
    t_list* cola_io;
    bool ocupada;
    extern pthread_mutex_t mutex_cola_io;  
} Io;

typedef enum {
    FIFO,
    SJF,
    SRT,
} e_plani_corto;

// === VARIABLES GLOBALES ===

extern t_log* logger;
extern t_config* config;

extern char* ip_memoria;
extern char* puerto_memoria;
extern char* puerto_escucha_dispatch;
extern char* puerto_escucha_interrupt;
extern char* puerto_escucha_io;
extern e_plani_corto tipo_plani_corto;
extern double alfa;

extern int server_cpu_dispatch;
extern int server_cpu_interrupt;
extern int server_io;

extern pthread_t hilo_escucha_cpu;
extern pthread_t hilo_escucha_io;
extern pthread_t hilo_ejecucion_io;
extern pthread_t hilo_escucha_operacion;
extern pthread_t hilo_preready;
extern pthread_t hilo_susp_ready;

extern t_list* cpu_list;
extern t_dictionary* diccionario_io;
extern t_dictionary* diccionario_cpu_exec;

extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_preready;
extern t_list* lista_exec;
extern t_list* cola_susp_ready;

extern char* algoritmo_cola_new;
extern int tiempo_suspension;
extern int contador_pid = 0;
extern int socket_memoria;


// === SINCRONIZACIÓN ===

extern pthread_mutex_t mutex_cola_new;
extern pthread_mutex_t mutex_cola_ready;
extern pthread_mutex_t mutex_cola_preready;
extern pthread_mutex_t mutex_lista_cpu;
extern pthread_mutex_t mutex_lista_io;
extern pthread_mutex_t mutex_lista_exec;
extern pthread_mutex_t mutex_diccionario_io;
extern pthread_mutex_t mutex_diccionario_cpu;
extern pthread_mutex_t mutex_cola_susp_ready;

extern sem_t hay_procesos_new;
extern sem_t hay_procesos_ready;
extern sem_t hay_procesos_susp_ready;
extern sem_t hay_procesos_preready;
extern sem_t hay_cpus_disponibles;
extern sem_t hay_ios;
extern sem_t hay_pedidos_io;
extern sem_t hay_espacio_memoria;

// === FUNCIONES ===

void iniciar_logger();
void iniciar_config();
void iniciar_estructuras();
void iniciar_servidores();
void iniciar_hilos_de_escucha();
void cerrar_estructuras();
void conectar_memoria();
bool comparar_tamanio_procesos(void* proc1, void* proc2);

#endif
