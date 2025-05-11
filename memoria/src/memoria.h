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

// Estructuras
#define GET_INSTRUCTION 1
#define GET_FREE_SPACE  2

typedef struct {
    uint32_t pid;   // ID de proceso
    uint32_t pc;    // Program counter
} t_request_get_instruction;

typedef struct {
    uint32_t length;  
} t_response_get_instruction;

typedef struct {
    int instrucciones_solicitadas;
} metricas_t;

#endif