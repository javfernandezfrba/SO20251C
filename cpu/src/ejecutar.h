#ifndef EJECUTAR_H_
#define EJECUTAR_H_

#include "globales.h"
#include "mmu.h"
#include "init_cpu.h"
#include "conecciones.h"

extern t_request_get_instruction* pedido_instruccion;

extern char* identificador;

extern t_cache* CACHE;
extern t_tlb* TLB;

extern bool interrupcion;
extern bool detener; 
extern info_memoria_t* info_memoria;

extern t_log* logger;
extern char* ip_kernel;
extern char* puerto_dispatch;
extern char* puerto_interrupt;
extern int32_t ENTRADAS_TLB;
extern REEMPLAZO_TLB modo_tlb;
extern uint16_t ENTRADAS_CACHE;
extern REEMPLAZO_CACHE modo_cache;
extern long retardo_cache;
extern char* ip_memoria ;
extern char* puerto_memoria;
extern t_log_level nivel_log;
extern t_log* logger;

extern int32_t sock_disp;
extern int32_t sock_int;
extern int32_t sock_mem;

void ejecutar_write(calculo_dir_t* direccion_log, char* datos, t_request_get_instruction* pedido_instruccion, info_memoria_t* info_memoria);
void ejecutar_read(calculo_dir_t* direccion_log, int32_t tamanio, t_request_get_instruction* pedido_instruccion, info_memoria_t* info_memoria);
void pedir_io(char* nombre_disp, long tiempo, int32_t program_counter);
void desalojar_estructuras();

#endif