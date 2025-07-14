#include "cpu.h"

int main(int argc, char** argv){
    identificador = arg[1];

    iniciar_configs();
    iniciar_logger();
    iniciar_estructuras();
    coneccion_kernel();
    coneccion_memoria();
    ciclo_instruccion();
}

void ciclo_instruccion(){
    pthread_create(&hilo_interrupt, NULL, escucha_interrupcion, NULL);

    while (1){
        t_paquete* paquete_pcb = recibir_paquete(sock_disp);
        Pcb *pcb = deserializar_pcb(paquete_pcb->buffer);

        pedido_instruccion = malloc(sizeof(t_request_get_instruction));    
        pedido_instruccion->pid = pcb->pid;
        pedido_instruccion->pc = pcb->pc;

        while(interrupcion){

            enviar_pedido_instruccion(pedido_instruccion, sock_mem);
            t_paquete* paquete_instruccion = recibir_paquete(sock_mem);
            char** instruccion = string_split(deserializar_string(paquete_instruccion->buffer), " ");
            destruir_paquete(paquete_instruccion);
            //log FETCH
            log_info(logger, "FETCH - PID=%d PC=%d", pedido_instruccion->pid, pedido_instruccion->pc);
            
            if      (strcmp(instruccion[0], "NOOP")  == 0) {
                log_info(logger, "## PID: %d - Ejecutando: NOOP -", pedido_instruccion->pid);
                pedido_instruccion->pc ++;
                liberar_instruccion(instruccion);
            }
            else if (strcmp(instruccion[0], "WRITE") == 0) {
                calculo_dir_t* dir_log = calcular_direccion(atoi(string_duplicate(instruccion[1])));
                char* data  = string_duplicate(instruccion[2]);
                ejecutar_write(dir_log, data);
            }
            else if (strcmp(instruccion[0], "READ")  == 0) {
                calculo_dir_t* dir_log = calcular_direccion(atoi(string_duplicate(instruccion[1])));
                int32_t tamanio = atoi(string_duplicate(instruccion[2]));
    
                // pendiente: send(sock_mem,...)
            }
            else if (strcmp(instruccion[0], "GOTO")  == 0) {
                pedido_instruccion->pc = atoi(string_duplicate(instruccion[1]));
                //log
            }
            else if (strcmp(instruccion[0], "IO")    == 0) {
                char* dispositivo = string_duplicate(instruccion[1]);
                long tiempo = atoi(string_duplicate(instruccion[2]));
                pedir_io(dispositivo, tiempo, pedido_instruccion->pc);
                //habria que finalizar ciclo, gu
            }
            else if (strcmp(instruccion[0], "EXIT")  == 0) {
                log_info(logger, "SYSCALL EXIT → finalizando CPU");
                break;
            }
        }
    }
    
}