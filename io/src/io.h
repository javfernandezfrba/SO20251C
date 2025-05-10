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
    uint32_t tamanio = strlen(nombre_io) + 1; // +1 para el '\0'
    send(socket, &tamanio, sizeof(uint32_t), 0);     // Enviar tamaño
    send(socket, nombre_io, tamanio, 0);             // Enviar nombre
}
#endif
