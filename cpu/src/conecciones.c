#include "conecciones.h"

void coneccion_kernel(){
    sock_disp = crear_conexion(ip_kernel, puerto_dispatch);
    log_debug(logger, "Conectado a DISPATCH");
    enviar_identificador(sock_disp, identificador);
    
    // 4. Conectarse a INTERRUPT y enviar handshake
    sock_int = crear_conexion(ip_kernel, puerto_interrupt);
    log_debug(logger, "Conectado a INTERRUPT");
    enviar_identificador(sock_int, identificador);
}

void coneccion_memoria(){
    sock_mem = crear_conexion(ip_memoria, puerto_memoria);
    log_debug(logger, "Conectado a memoria");
    t_paquete* paquete = recibir_paquete(sock_mem);
    info_memoria = deserializar_info_memoria(paquete->buffer);
    destruir_paquete(paquete);
}