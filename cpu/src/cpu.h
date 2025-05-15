#ifndef MODULO_CPU_H
#define MODULO_CPU_H

#include <stdint.h>
#include "utils/sockets.h"
#include <commons/config.h>
#include <commons/log.h>
#include <inttypes.h>
#include <commons/error.h>      // error_show
#include <commons/string.h>     // string_from_format
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Formato JSON para el handshake entre CPU y Kernel
#define HANDSHAKE_FMT "{\"type\":\"HANDSHAKE\",\"module\":\"CPU\",\"id\":%" PRId32 "}\n"

// Carga el archivo de configuración desde la ruta indicada
// path debe apuntar a "cpu.cfg"
t_config* cargar_config(const char* path);

// Inicializa el logger de Commons en el archivo log_path
// program_name aparece en el log y nivel_log define DEBUG o INFO
t_log* inicializar_logger(const char* log_path, const char* program_name, const char* nivel_log);

// Conecta un socket TCP al host y puerto indicados, registrando en logger
// Devuelve el descriptor de socket o finaliza en error\int conectar_kernel(const char* host, const char* port, t_log* logger);

// Crea el string JSON de handshake con el identificador cpu_id
// El string debe liberarse con free() tras su uso
//char* crear_handshake(int32_t cpu_id); Esto hay que probarlo(check2)


// 4)Bucle fetch-decode-execute (check 2)
void cpu_run(int sock_disp, int sock_int, int sock_mem, t_log* logger);

#endif // MODULO_CPU_H
