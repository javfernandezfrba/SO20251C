#ifndef IO_H_
#define IO_H_

#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <utils/sockets.h>
#include <stdio.h>
#include <stdlib.h> 

typedef struct {
    uint32_t pid;
    uint32_t tiempo;
} t_solicitud_io;

#endif
