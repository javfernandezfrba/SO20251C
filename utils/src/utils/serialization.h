#ifndef UTILS_SERIALIZATION_H
#define UTILS_SERIALIZATION_H

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

typedef struct{
        int pid;
        int pc;
        char* path;
        long tamanio;
    } t_pcb_init;

typedef enum {
    IO,
    INIT_PROC,
    DUMP_MEMORY,
    EXIT_OP,
    CODIGO_PCB_EXEC,
    GET_INSTRUCTION,
    GET_FREE_SPACE,
    SEND_INSTRUCTION,
    CODIGO_PCB_INIT,
    CODIGO_DESALOJO,
    FINALIZAR_PROCESO,
    FINALIZACION_OK,
    FINALIZACION_FAIL,
    CODIGO_PEDIDO_SUSPENSION,
    ENVIAR_STRING,
    INFO_MEMORIA,
    SUSPENDER_PROCESO,
    DESUSPENDER_PROCESO,
    REQUEST_GET_FRAME,
    RESPONSE_GET_FRAME,
    REQUEST_READ,
    REQUEST_WRITE,
    RESPONSE_READ,
    RESPONSE_WRITE,
    REQUEST_PAGE,
    RESPONSE_PAGE,
    REQUEST_ACTUALIZAR,
    RESPONSE_ACTUALIZAR
} Cod_operacion;

typedef struct {
    int32_t pid;
} t_request_exit;
typedef struct{
    int32_t pid;
    int32_t tamanio;
}t_desuspension;

typedef struct{
    int32_t pid;
    int32_t pc;
} t_request_dump_memory;

typedef struct {
    uint32_t size; // Tamaño del payload
    uint32_t offset; // Desplazamiento dentro del payload
    void* stream; // Payload
} t_buffer;

typedef struct {
    Cod_operacion codigo_operacion;
    t_buffer* buffer;
} t_paquete;

typedef struct {
    uint32_t pid;   // ID de proceso
    uint32_t pc;    // Program counter
} t_request_get_instruction;

typedef struct {
    uint32_t pid;
    uint32_t cantidad_entradas;
    int32_t* entrada_tabla;
} t_request_get_frame;


typedef struct {
    uint32_t nro_marco;
} t_response_get_frame;

typedef struct {
    uint32_t pid;
    uint32_t dir_fisica;
    uint32_t tamanio;
} t_request_read;

typedef struct {
    uint32_t pid;
    uint32_t dir_fisica;
    char* valor;
} t_request_write;

typedef struct {
    char* valor;
} t_response_read;

typedef struct {
    bool exito;
} t_response_write;

typedef struct {
    uint32_t pid;
    uint32_t dir_fisica;
}t_request_page;

typedef struct{
    char* valor;
}t_response_page;
typedef struct {
    uint32_t pid;
    uint32_t dir_fisica;
    char* valor;
} t_request_actualizar;

typedef struct {
    bool exito;
} t_response_actualizar;

typedef struct {
    char* nombre_io;
    long tiempo_io;
    int32_t pc;
} T_pedido_io;

typedef struct{
    int32_t tamanio_pag;
    int32_t cant_entradas_pag;
    int32_t cant_niveles;
} info_memoria_t;

t_buffer* serializar_info_memoria(info_memoria_t* info);
info_memoria_t* deserializar_info_memoria(t_buffer* buffer);
void enviar_info_memoria(int32_t socket, info_memoria_t* info);
//listo

t_buffer* serializar_string(char* texto);
char* deserializar_string(t_buffer* buffer);
void enviar_string_con_codigo(int socket, char* texto);
//listo

t_paquete* recibir_paquete(int socket);
void enviar_paquete(t_paquete* paquete, int socket);
//listo

t_buffer* serializar_instruccion(t_request_get_instruction* instruccion);
t_request_get_instruction* deserializar_instruccion(t_buffer* buffer);
void enviar_pedido_instruccion(t_request_get_instruction* instruccion, int socket);
//listo

void enviar_pcb_exec(int socket, t_pcb_init* pcb);
void enviar_pcb_desalojo(int socket, t_pcb_init* pcb);
//listo

t_buffer* serializar_pcb_init(t_pcb_init* pcb_init);
t_pcb_init* deserializar_pcb_init(t_buffer* buffer);
//listo

t_buffer* serializar_pedido_suspension(int32_t pid);
void enviar_pedido_suspension(int socket, int32_t pid);
int32_t deserializar_pedido_suspension(t_buffer* buffer);
//listo

t_buffer* serializar_pedido_io(T_pedido_io* pedido);
void enviar_pedido_io(int socket, T_pedido_io* pedido);
T_pedido_io* deserializar_pedido_io(t_buffer* buffer);
//listo

t_buffer* serializar_request_get_frame(t_request_get_frame* req);
void enviar_request_get_frame(int socket, t_request_get_frame* req);
t_request_get_frame* deserializar_request_get_frame(t_buffer* buffer);
//listo

t_buffer* serializar_response_get_frame(t_response_get_frame* res);
void enviar_response_get_frame(int socket, t_response_get_frame* res);
t_response_get_frame* deserializar_response_get_frame(t_buffer* buffer);
//listo

t_buffer* serializar_request_read(t_request_read* req);
void enviar_request_read(int socket, t_request_read* req);
t_request_read* deserializar_request_read(t_buffer* buffer);
//listo
void enviar_pcb_init(int socket, t_pcb_init* pcb_init);
void destruir_paquete(t_paquete* paquete);
//listo

t_buffer* serializar_response_write(t_response_write* res);
void enviar_response_write(int socket, t_response_write* res);
t_response_write* deserializar_response_write(t_buffer* buffer);
//listo

//HACER DE ACA PARA ABAJO

t_buffer* serializar_request_write(t_request_write* req);
void enviar_request_write(int socket, t_request_write* req);
t_request_write* deserializar_request_write(t_buffer* buffer);
//listo

t_buffer* serializar_response_read(t_response_read* res);
void enviar_response_read(int socket, t_response_read* res);
t_response_read* deserializar_response_read(t_buffer* buffer);
//listo

void enviar_pedido_memory_dump(int32_t socket, int32_t pid, int32_t pc);
t_request_dump_memory* deserializar_dump_memory(t_buffer* buffer);
t_buffer* serializar_dump_memory(t_request_dump_memory* req);
//listo

t_buffer* serializar_request_actualizar(t_request_actualizar* req);
t_request_actualizar* deserializar_request_actualizar(t_buffer* buffer);
void enviar_request_actualizar(int32_t sock, t_request_actualizar* req);
//listo

t_buffer* serializar_response_actualizar(t_response_actualizar* res);
t_response_actualizar* deserializar_response_actualizar(t_buffer* buffer);
void enviar_response_actualizar(int32_t sock, t_response_actualizar* res);
//listo

t_buffer* serializar_pedido_desuspension(t_desuspension* desusp);
t_desuspension* deserializar_pedido_desuspension(t_buffer* buffer);
void enviar_pedido_desuspension(int32_t socket, t_desuspension* req);

t_buffer* serializar_request_exit(t_request_exit*);
t_request_exit* deserializar_request_exit(t_buffer*);
void enviar_pedido_exit(int32_t socket, int32_t pid, int32_t pc);

void enviar_confirmacion(int32_t socket);

void enviar_request_free_space(int32_t sock, long tamanio);
void enviar_response_free_space(int32_t sock, bool valor);

t_buffer* serializar_request_page(t_request_page* req);
void enviar_request_page(int socket, t_request_page* req);
t_request_page* deserializar_request_page(t_buffer* buffer);

#endif