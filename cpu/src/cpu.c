#include "cpu.h"

// Implementación de cargar_config
t_config* cargar_config(const char* path) {
    return config_create(path);
}

// Implementación de inicializar_logger
t_log* inicializar_logger(const char* log_path, const char* program_name, const char* nivel_log) {
    int lvl = (nivel_log[0] == 'D') ? LOG_LEVEL_DEBUG : LOG_LEVEL_INFO;
    return log_create(log_path, program_name, true, lvl);
}



//Cpu_run: bucle fetch-decode-execute(check2)
void cpu_run(int sock_disp, int sock_int, int sock_mem, t_log* logger){
    //char buffer[256];
    //FETCH    
    t_paquete* paquete_pcb = recibir_paquete(sock_disp)
    Pcb *pcb = deserializar_pcb(paquete_pcb->buffer);

    t_request_get_instruction* instruccion = malloc(sizeof(t_request_get_instruction));

    instruccion->pid = pcb->pid;
    instruccion->pc = pcb->pc;

    enviar_pedido_instruccion(instruccion, sock_mem);

    t_paquete* paquete_instruccion = recibir_paquete(sock_mem);

    char* op = deserializar_string(paquete_instruccion->buffer)

        
        while (1) {
            // FETCH
            //ssize_t bytes = recv(sock_disp, buffer, sizeof(buffer) - 1, 0);
            

            /*if (bytes <= 0) {
                log_error(logger, "recv DISPATCH falló o cierre (%zd)", bytes);
                break;
            }
            buffer[bytes] = '\0';
            log_info(logger, "FETCH recibido: %s", buffer);
            */

            // Solicitar instrucción a Memoria
            /*send(sock_mem, buffer, strlen(buffer), 0);
            ssize_t inst_bytes = recv(sock_mem, buffer, sizeof(buffer) - 1, 0);
            if (inst_bytes <= 0) {
                log_error(logger, "recv MEMORIA falló o cierre (%zd)", inst_bytes);
                break;
            }
            buffer[inst_bytes] = '\0';
            log_info(logger, "INSTRUCCION: %s", buffer);
            */
            
            // Decode & Execute
            //char* op = strtok(buffer, " \n");
            if      (strcmp(op, "NOOP")  == 0) log_info(logger, "Ejecutando NOOP");
            else if (strcmp(op, "WRITE") == 0) {
                char* addr = strtok(NULL, " ");
                char* dat  = strtok(NULL, "\n");
                log_info(logger, "WRITE addr=%s data=%s", addr, dat);
                // pendiente: send(sock_mem,...)
            }
            else if (strcmp(op, "READ")  == 0) {
                char* addr = strtok(NULL, " ");
                char* sz   = strtok(NULL, "\n");
                log_info(logger, "READ addr=%s size=%s", addr, sz);
                // pendiente: send(sock_mem,...)
            }
            else if (strcmp(op, "GOTO")  == 0) {
                char* tgt = strtok(NULL, "\n");
                log_info(logger, "GOTO %s", tgt);
            }
            else if (strcmp(op, "IO")    == 0) {
                char* tms = strtok(NULL, "\n");
                log_info(logger, "SYSCALL IO %sms", tms);
                // pendiente: send(sock_int,...)
            }
            else if (strcmp(op, "EXIT")  == 0) {
                log_info(logger, "SYSCALL EXIT → finalizando CPU");
                break;
            }
            else {
                log_warning(logger, "Opcode desconocido: %s", op);
            }

        free(op);
        (instruccion->pc)++;
        (pcb->instruccion)++;
        enviar_pedido_instruccion(instruccion, sock_mem);

        t_paquete* paquete_instruccion = recibir_paquete(sock_mem);

        char* op = deserializar_string(paquete_instruccion->buffer)

        }
}


// Punto de entrada principal
int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Uso: %s <cpu_id>\n", argv[0]);
        return EXIT_FAILURE;
    }
    int32_t cpu_id = (int32_t)strtol(argv[1], NULL, 10);

    // 1. Leer configuración
    t_config* cfg = cargar_config("cpu.cfg");
    char* ip_kernel        = config_get_string_value(cfg, "IP_KERNEL");
    char* puerto_dispatch  = config_get_string_value(cfg, "PUERTO_KERNEL_DISPATCH");
    char* puerto_interrupt = config_get_string_value(cfg, "PUERTO_KERNEL_INTERRUPT");
    char* ip_memoria  = config_get_string_value(cfg, "IP_MEMORIA");
    char* puerto_memoria = config_get_string_value(cfg, "PUERTO_MEMORIA");
    char* nivel_log        = config_get_string_value(cfg, "LOG_LEVEL");
    //config_destroy(cfg);

    // 2. Inicializar logger
    t_log* logger = inicializar_logger("cpu.log", "CPU", nivel_log);
    log_info(logger, "Logger creado");

    // 3. Conectarse a DISPATCH y enviar handshake
    int sock_disp = crear_conexion(ip_kernel, puerto_dispatch);
    if(sock_disp < 0){
        log_error(logger, "Error conectando a DISPATCH");
        return EXIT_FAILURE;
    }
    log_info(logger, "Conectado a DISPATCH");
    
    // 4. Conectarse a INTERRUPT y enviar handshake
    int sock_int = crear_conexion(ip_kernel, puerto_interrupt);
    log_info(logger, "Conectado a INTERRUPT");
    
    // 5. Conectarse a memoria y enviar handshake
    int sock_mem=crear_conexion(ip_memoria, puerto_memoria);
    log_info(logger, "Conectado a MEMORIA");

    //6. Enviar Handshake al kernel
    enviarHandshake(sock_disp);
    enviarHandshake(sock_int);
    enviarHandshake(sock_mem);

    // 7. (Check 2): Arrancar ciclo fetch-decode-execute
    cpu_run(sock_disp, sock_int, sock_mem, logger);

    // Checkpoint 1 cumplido

    // Limpieza final
    close(sock_disp);
    close(sock_int);
    close(sock_mem);
    log_destroy(logger);
    return EXIT_SUCCESS;
}

