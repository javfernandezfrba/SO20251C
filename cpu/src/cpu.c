#include "cpu.h"

int main(int argc, char** argv){
    identificador = argv[1];

    iniciar_configs();
    iniciar_logger();
    iniciar_estructuras();
    coneccion_kernel();
    coneccion_memoria();
    ciclo_instruccion();
}

void ciclo_instruccion(){
    pthread_t* hilo_interrupt;
    pthread_create(&hilo_interrupt, NULL, escucha_interrupcion, NULL);

    while (1){
        t_paquete* paquete_pcb = recibir_paquete(sock_disp);
        t_pcb_init *pcb = deserializar_pcb(paquete_pcb->buffer);

        pedido_instruccion = malloc(sizeof(t_request_get_instruction));    
        pedido_instruccion->pid = pcb->pid;
        pedido_instruccion->pc = pcb->pc;
        interrupcion = 0;
        detener = 0;

        while(interrupcion || detener){

            enviar_pedido_instruccion(pedido_instruccion, sock_mem);
            t_paquete* paquete_instruccion = recibir_paquete(sock_mem);
            char** instruccion = string_split(deserializar_string(paquete_instruccion->buffer), " ");
            destruir_paquete(paquete_instruccion);
            //log FETCH
            log_info(logger, "FETCH - PID=%d PC=%d", pedido_instruccion->pid, pedido_instruccion->pc);
            
            if  (strcmp(instruccion[0], "NOOP")  == 0) {
                log_info(logger, "## PID: %d - Ejecutando: NOOP -", pedido_instruccion->pid);
                pedido_instruccion->pc ++;
                free(instruccion[0]);
                free(instruccion);
            }
            else if (strcmp(instruccion[0], "WRITE") == 0) {
                calculo_dir_t* dir_log = calcular_direccion(atoi(instruccion[1]));
                char* data  = string_duplicate(instruccion[2]);
                log_info(logger, "## PID: %d - Ejecutando: %s - %s - %s", pedido_instruccion->pid, instruccion[0], instruccion[1], instruccion[2]);
                ejecutar_write(dir_log, data);
                free(dir_log->entrada_tabla);
                free(dir_log);
                free(data);
                free(instruccion[0]);
                free(instruccion[1]);
                free(instruccion[2]);
                free(instruccion);
                pedido_instruccion->pc ++;
            }
            else if (strcmp(instruccion[0], "READ")  == 0) {
                calculo_dir_t* dir_log = calcular_direccion(atoi(string_duplicate(instruccion[1])));
                int32_t tamanio = atoi(instruccion[2]);
                log_info(logger, "## PID: %d - Ejecutando: %s - %s - %s", pedido_instruccion->pid, instruccion[0], instruccion[1], instruccion[2]);
                ejecutar_read(dir_log, tamanio);
                free(dir_log->entrada_tabla);
                free(dir_log);
                free(instruccion[0]);
                free(instruccion[1]);
                free(instruccion[2]);
                free(instruccion);
                pedido_instruccion->pc ++;
            }
            else if (strcmp(instruccion[0], "GOTO")  == 0) {
                pedido_instruccion->pc = atoi(instruccion[1]);
                log_info(logger, "## PID: %d - Ejecutando: %s - %s", pedido_instruccion->pid, instruccion[0], instruccion[1]);
                free(instruccion[0]);
                free(instruccion[1]);
            }
            else if (strcmp(instruccion[0], "IO")    == 0) {
                char* dispositivo = string_duplicate(instruccion[1]);
                long tiempo = atoi(instruccion[2]);
                log_info(logger, "## PID: %d - Ejecutando: %s - %s - %s", pedido_instruccion->pid, instruccion[0], instruccion[1], instruccion[2]);
                pedido_instruccion->pc++;
                pedir_io(dispositivo, tiempo, pedido_instruccion->pc);
                free(dispositivo);
                free(instruccion[0]);
                free(instruccion[1]);
                free(instruccion[2]);
                free(instruccion);
                detener = 1;
                //habria que finalizar ciclo, gu
            }
            else if (strcmp(instruccion[0], "EXIT")  == 0) {
                log_info(logger, "## PID: %d - Ejecutando: EXIT -", pedido_instruccion->pid);
                enviar_pedido_exit(sock_disp, paquete_instruccion->pid, pedido_instruccion->pc);
                detener = 1;
                free(instruccion[0]);
                free(instruccion);
            } else if (strcmp(instruccion[0], "INIT_PROC ")  == 0){
                char* path = string_duplicate(instruccion[1]);
                int32_t tamanio = atoi(instruccion[2]);
                log_info(logger, "## PID: %d - Ejecutando: %s - %s - %s", pedido_instruccion->pid, instruccion[0], instruccion[1], instruccion[2]);
                pedir_inicio_proceso(sock_disp,path, tamanio);
                free(instruccion[0]);
                free(instruccion[1]);
                free(instruccion[2]);
                free(instruccion);
                free(path);
                pedido_instruccion->pc ++;
                detener = 1;

            } else if (strcmp(instruccion[0], "DUMP_MEMORY")  == 0){
                log_info(logger, "## PID: %d - Ejecutando: DUMP_MEMORY -", pedido_instruccion->pid);
                pedido_instruccion->pc ++;
                enviar_pedido_dump(sock_disp,pedido_instruccion->pid, pedido_instruccion->pc);
            }
            
        }
        if(interrupcion==1){
            enviar_pc(sock_disp,paquete_instruccion->pid, pedido_instruccion->pc);
            interrupcion = 0;
        }

        desalojar_estructuras();

    }
    
}

void* escucha_interrupcion(void*){
    while (1)
    {
        t_paquete* paquete = recibir_paquete(sock_int);
        log_info(logger, "## Llega interrupción al puerto Interrupt");
        interrupcion = deserializar_interrupcion(paquete->buffer);

        destruir_paquete(paquete);
    }
    
}