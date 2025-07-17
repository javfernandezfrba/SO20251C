#include "kernel.h"
#include "manejar_cpu.h"
#include "manejar_io.h"
#include "plani_largo.h"
#include "plani_corto.h"
#include "pmp.h"
#include "manejar_memoria.h"
#include "manejar_syscall.h"

int main(int argc, char* argv[]) {
    iniciar_logger();
    iniciar_config();
    iniciar_estructuras();
    iniciar_servidores();
    iniciar_hilos_de_escucha();

    log_info(logger, "Presione Enter para iniciar el Planificador de Largo Plazo...");
    getchar();

    conectar_memoria();

    pthread_t hilo_plp, hilo_plc;
    pthread_create(&hilo_plp, NULL, planificador_largo_plazo, NULL);
    pthread_create(&hilo_plc, NULL, planificador_corto_plazo, NULL);
    if(planificador_corto_plazo==SRT){
        pthread_create(&hilo_preready, NULL, planificador_preready, NULL);
    }

    pthread_join(hilo_escucha_cpu, NULL);
    pthread_join(hilo_escucha_io, NULL);
    pthread_join(hilo_plp, NULL);
    pthread_join(hilo_plc, NULL);

    return 0;
}

void iniciar_logger() {
    logger = log_create("kernel.log", "KERNEL", true, LOG_LEVEL_TRACE);
    log_info(logger, "logger creado");
}

void iniciar_config() {
    config = config_create("kernel.config");
    ip_memoria = config_get_string_value(config, "IP_MEMORIA");
    puerto_memoria = config_get_string_value(config, "PUERTO_MEMORIA");
    puerto_escucha_dispatch = config_get_string_value(config, "PUERTO_ESCUCHA_DISPATCH");
    puerto_escucha_interrupt = config_get_string_value(config, "PUERTO_ESCUCHA_INTERRUPT");
    puerto_escucha_io = config_get_string_value(config, "PUERTO_ESCUCHA_IO");
    char* algoritmo_plani = config_get_string_value(config, "ALGORITMO_PLANIFICACION");
    tipo_plani_corto = convertir_algoritmo_a_enum(algoritmo_plani);
    alfa = config_get_double_value(config, "ALFA");
    char* algoritmo_cola_new = config_get_string_value(config, "ALGORITMO_COLA_NEW");

    log_info(logger, "configs inicializadas");
}

e_plani_corto convertir_algoritmo_a_enum(const char* algoritmo) {
    if (strcmp(algoritmo, "FIFO") == 0) return FIFO;
    if (strcmp(algoritmo, "SJF") == 0) return SJF;
    if (strcmp(algoritmo, "SRT") == 0) return SRT;
}

void iniciar_servidores() {
    server_cpu_dispatch = iniciar_servidor(puerto_escucha_dispatch);
    server_cpu_interrupt = iniciar_servidor(puerto_escucha_interrupt);
    server_io = iniciar_servidor(puerto_escucha_io);
    log_info(logger, "abriendo servers");
}

void iniciar_hilos_de_escucha() {
    pthread_create(&hilo_escucha_cpu, NULL, recepcion_cpu, NULL);
    pthread_create(&hilo_escucha_io, NULL, recepcion_io, NULL);
}

void iniciar_estructuras() {
    cpu_list = list_create();
    lista_exec = list_create();
    diccionario_io = dictionary_create();
    diccionario_cpu_exec = dictionary_create;
    cola_ready = list_create();
    cola_susp_ready; = list_create();

    if(planificador_corto_plazo == SRT){
        cola_preready = list_create();
    }

    if (strcmp(algoritmo_cola_new, "FIFO") == 0)
        cola_new = list_create();
    else if (strcmp(algoritmo_cola_new, "PMCP") == 0)
        cola_new = list_sorted_create(comparar_tamanio_procesos);

    pthread_mutex_init(&mutex_cola_new, NULL);
    pthread_mutex_init(&mutex_cola_ready, NULL);
    pthread_mutex_init(&mutex_cola_preready, NULL);
    pthread_mutex_init(&mutex_lista_cpu, NULL);
    pthread_mutex_init(&mutex_lista_io, NULL);
    pthread_mutex_init(&mutex_lista_exec, NULL);
    pthread_mutex_init(&mutex_diccionario_cpu, NULL);
    pthread_mutex_init(&mutex_diccionario_io, NULL);
    pthread_mutex_init(&mutex_cola_susp_ready, NULL);

    sem_init(&hay_procesos_new, 0, 0);
    sem_init(&hay_espacio_memoria, 0, 1);
    sem_init(&hay_procesos_preready, 0, 0);
    sem_init(&hay_procesos_ready, 0, 0);
    sem_init(&hay_ios, 0, 0);
    sem_init(&hay_cpus_disponibles, 0, 0);
}

void cerrar_estructuras() {
    list_destroy(cpu_list);
    list_destroy(cola_new);
    list_destroy(cola_ready);
    pthread_mutex_destroy(&mutex_cola_new);
    pthread_mutex_destroy(&mutex_cola_ready);
    sem_destroy(&hay_procesos_new);
    sem_destroy(&hay_procesos_ready);
    list_destroy(cola_suspended_ready);
    pthread_mutex_destroy(&mutex_cola_suspended_ready);
}

void conectar_memoria() {
    int conexion = crear_conexion(ip_memoria, puerto_memoria);
    enviarHandshake(conexion);
    log_info(logger, "Handshake enviado a memoria");
}

bool comparar_tamanio_procesos(void* p1, void* p2) {
    return ((Pcb*)p1)->tamanio < ((Pcb*)p2)->tamanio;
}