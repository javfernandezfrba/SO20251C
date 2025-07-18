#ifndef MMU_H
#define MMU_H

#include "globales.h"
#include "math.h"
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

calculo_dir_t* calcular_direccion(int32_t direccion_logica);
int32_t* calcular_entradas_por_tabla(int32_t nro_pagina);
void escribir_memoria(int32_t dir_fisica, char* contenido);
char* leer_memoria(int32_t dir_fisica, int32_t tamanio);
char* leer_cache(int32_t nro_pagina, int32_t offset ,int32_t tamanio);
char* valor_leido(char* contenido, int32_t offset ,int32_t tamanio);
void escribir_cache(int32_t nro_pagina, int32_t offset, char* contenido);
void escribir_desde(char* original, char* agregado, int32_t offset);
Entrada_cache_t* devolver_entrada(int32_t nro_pagina);
void agregar_pagina_cache(int32_t nro_pagina);
void reemplazar_entrada_cache (Entrada_cache_t* nuevo);
void actualizar_pagina(Entrada_cache_t* entrada);
char* obtener_contenido_pagina(int32_t nro_pagina);
int32_t obtener_marco(int32_t nro_pagina);
void agregar_entrada_tlb(int32_t nro_pagina, int32_t nro_frame);
void reemplazar_entrada_tlb(Entrada_tlb_t* entrada);
void *comparar_tiempo(void *entrada1_void,void * entrada2_void);
int32_t consultar_tlb(int32_t nro_pagina);

#endif