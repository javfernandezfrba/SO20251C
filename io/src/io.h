#ifndef IO_H_
#define IO_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <utils/sockets.h>
#include <stdio.h>
#include <stdlib.h> 
#include <string.h>


typedef struct {
    uint32_t pid;
    uint32_t tiempo;
} t_solicitud_io;

void enviarNombre(int socket, char* nombre_io) {
    t_paquete *paquete_nuevo = malloc(sizeof(t_paquete));
    paquete_nuevo->codigo_operacion = SEND_NOMBRE;
    paquete_nuevo->buffer = crear_buffer_string(nombre_io);
    enviar_paquete(paquete_nuevo, socket);
    free(instruccion);
}
#endif
