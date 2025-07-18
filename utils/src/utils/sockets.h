#ifndef UTILS_SOCKETS_H_
#define UTILS_SOCKETS_H_


#include<stdlib.h>
#include<stdio.h>
#include<sys/types.h>
#include<sys/socket.h>
#include<netdb.h>
#include<unistd.h>
#include<pthread.h>
#include<string.h>

//CREAR CONEXION
int crear_conexion(char *ip, char* puerto);
//INICIAR SERVIDOR
int iniciar_servidor(char* puerto);
//ESPERA CLIENTE
int esperar_cliente(int socket_servidor);
//LIBERAR SOCKETs
void liberar_conexion(int socket_cliente);
//ENVIAR HANDSHAKE (1)
void enviarHandshake(int conexion);
//RECIBIR HANDSHAKE
int recibir_handshake(int socket);


/**
* @brief Imprime un saludo por consola
* @param quien Módulo desde donde se llama a la función
* @return No devuelve nada
*/
void saludar(char* quien);

#endif
