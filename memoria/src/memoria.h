#ifndef MEMORIA_H_
#define MEMORIA_H_
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <commons/log.h>
#include <commons/config.h>
#include "utils/sockets.h"


    void    iniciar_logger(void);
    void    iniciar_config(void);
    void    iniciar_servidor_memoria(void);
    void    recepcion_conexiones(); 
    void*   memoria_handshake(void* arg);
    void    cerrar_estructuras(void);
    void*   handshake(void*);

#endif 