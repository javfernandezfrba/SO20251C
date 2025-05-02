#ifndef MEMORIA_H_
#define MEMORIA_H_
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#endif 

    void    iniciar_logger(void);
    void    iniciar_config(void);
    void    iniciar_servidor_memoria(void);
    void    recepcion_conexiones(); 
    void*   memoria_handshake(void* arg);
    void    cerrar_estructuras(void);
    void    cargar_proceso(int pid, char* path);
    void    atender_get_instruction(int socket_cpu);

    typedef struct {
    int pid;
    t_list* instrucciones;
    } ProcesoMemoria;

   #define GET_INSTRUCTION 1

  // (ajustar)
    #define MAX_PID 1024

// metricas (por PID)
    typedef struct {
    int accesos_tabla;
    int instrucciones_solicitadas;
    int bajadas_swap;
    int subidas_swap;
    int lecturas_memoria;
    int escrituras_memoria;
    } metricas_t;

// Diccionario PID -> lista de instrucciones
    extern t_dictionary* instrucciones_por_pid;
// Array de métricas indexed by PID
    extern metricas_t*   metricas_por_pid;
