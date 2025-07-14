#ifndef UTILS_SERIALIZATION_H
#define UTILS_SERIALIZATION_H

typedef struct{
        int pid;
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
    INFO_MEMORIA
} Cod_operacion;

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
        int32_t pid;              
        int32_t pc;                
        int tamanio;              
        T_estado* estado;          
    
        int estimado_rafaga;      
        bool inicializado;        // aceptado por Memoria 
    
        // Métricas
        uint32_t contador_new;     // Veces que estuvo en NEW
        uint32_t tiempo_new;       // Tiempo total acumulado en NEW

        t_pcb_init* inicializador_pcb;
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

t_buffer* SERIALIZAR_string(char* texto);
char* deserializar_string(t_buffer* buffer);
void enviar_string_con_codigo(int socket, char* texto)

t_paquete* recibir_paquete(int socket);
void enviar_paquete(t_paquete* paquete, int socket);

t_buffer* serializar_instruccion(t_request_get_instruction* instruccion);
t_request_get_instruction* deserializar_instruccion(t_buffer* buffer);

t_buffer* serializar_pcb(Pcb* pcb);
Pcb* deserializar_pcb(t_buffer* buffer);

void enviar_pcb_exec(int socket, Pcb* pcb);
void enviar_pcb_desalojo(int socket, Pcb* pcb);

void enviar_pedido_instruccion(t_request_get_instruction* instruccion, int socket);

t_buffer* serializar_pcb_init(t_pcb_init* pcb_init);
t_pcb_init* deserializar_pcb_init(t_buffer* buffer);

t_buffer* serializar_pedido_suspension(int32_t pid);
void enviar_pedido_suspension(int socket, int32_t pid);
int32_t deserializar_pedido_suspension(t_buffer* buffer);

t_buffer* serializar_pedido_io(T_pedido_io* pedido);
void enviar_pedido_io(int socket, T_pedido_io* pedido);
T_pedido_io* deserializar_pedido_io(t_buffer* buffer);

void enviar_pcb_init(int socket, t_pcb_init* pcb_init);

void destruir_paquete(t_paquete* paquete);
#endif