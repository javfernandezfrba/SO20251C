#include "conecciones.h"

int32_t sock_disp;
int32_t sock_int;
int32_t sock_mem;
info_memoria_t* info_memoria;

void coneccion_kernel(char* identificador){
    sock_disp = crear_conexion(ip_kernel, puerto_dispatch);
    log_debug(logger, "Conectado a DISPATCH");
    enviar_string_con_codigo(sock_disp, identificador);
    
    // 4. Conectarse a INTERRUPT y enviar handshake
    sock_int = crear_conexion(ip_kernel, puerto_interrupt);
    log_debug(logger, "Conectado a INTERRUPT");
    enviar_string_con_codigo(sock_int, identificador);
}

void coneccion_memoria(char* identificador){
    sock_mem = crear_conexion(ip_memoria, puerto_memoria);
    log_debug(logger, "Conectado a memoria");
    t_paquete* paquete = recibir_paquete(sock_mem);
    info_memoria = deserializar_info_memoria(paquete->buffer);
    destruir_paquete(paquete);
}