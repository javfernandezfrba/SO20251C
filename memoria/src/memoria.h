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
#include <pthread.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/dictionary.h>
#include <commons/collections/list.h>
#include "utils/sockets.h"
#include <stdint.h> 
#include "utils/serialization.h"
#include <math.h>
#include <time.h> 

// Funciones
void iniciar_logger(void);
void iniciar_config(void);
void iniciar_estructuras(void);
void iniciar_servidor_memoria(void);
void recepcion_conexiones(); 
void* memoria_handshake(void* arg);
void cerrar_estructuras(void);
void cargar_proceso(int pid);
void atender_get_instruction(int socket_cpu);
void atender_get_free_space(int socket_cpu);


void atender_init_proc(t_buffer* buffer, int socket_kernel);
void atender_get_frame(t_buffer* buffer, int socket_cpu); // void atender_get_frame(int socket_cpu, t_buffer* buffer);
void atender_read(t_buffer* buffer, int socket_cpu);
void atender_write(t_buffer* buffer, int socket_cpu); 

//void atender_read(int socket_cpu, t_buffer* buffer);
//void atender_write(int socket_cpu, t_buffer* buffer);
void atender_dump_memory(int socket_cpu, t_buffer* buffer);
void atender_suspension(int socket_cpu, t_buffer* buffer);


// Estructuras
#define GET_INSTRUCTION 1
#define GET_FREE_SPACE  2
#define OP_READ  3
#define OP_WRITE 4


typedef struct {
    uint32_t pid;   // ID de proceso
    uint32_t pc;    // Program counter
} t_request_get_instruction;

typedef struct {
    t_buffer* buffer;
    int socket_cpu;
} buffer_socket;

extern void* memoria_user;   // bloque reservado
extern uint32_t TAM_MEMORIA;
extern uint32_t TAM_PAGINA;
extern uint32_t CANT_MARCOS;
extern bool* marcos_libres;
extern uint32_t CANTIDAD_NIVELES;
extern uint32_t ENTRADAS_POR_TABLA;
typedef struct {
    uint32_t* entradas;
} tabla_pagina_t;

extern tabla_pagina_t*** tablas_por_proceso;

typedef struct {
    int pid;
    t_list* marcos_asignados; 
    bool suspendido;             
} proceso_memoria_t;

typedef struct {
    uint32_t pid;
    uint32_t tamanio_bytes;
} t_request_init_proc;

typedef struct {
    uint32_t pid;
    uint32_t direccion_logica;
} t_request_get_frame;

typedef struct {
    uint32_t nro_marco;
} t_response_get_frame;

typedef struct {
    uint32_t pid;
    uint32_t direccion_logica;
} t_request_read;

typedef struct {
    uint32_t pid;
    uint32_t direccion_logica;
    uint8_t valor;
} t_request_write;

typedef struct {
    uint8_t valor;
} t_response_read;

typedef struct {
    bool exito;
} t_response_write;

#endif
