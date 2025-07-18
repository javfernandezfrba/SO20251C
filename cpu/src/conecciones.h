#ifndef CONECCIONES_H_
#define CONECCIONES_H_

#include "cpu.h"
#include "init_cpu.h"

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

void coneccion_kernel(char* identificador);
void coneccion_memoria(char* identificador);

#endif