#include "cpu.h"
#include <fcntl.h> //No se recomienda poner el el .h (en este caso podria porque no esta modularizado)

// ====== CHECK3: INICIO variables globales TLB/CACHE/MMU ======
static t_list* tlb = NULL;
static t_list* cache = NULL;
static int cache_pointer = 0;
static int TAM_PAGINA, ENTRADAS_TLB, ENTRADAS_CACHE;
static char REEMPLAZO_TLB[8], REEMPLAZO_CACHE[8];
static uint64_t tlb_tick = 0;

//Interrupcion(Flag atomico para interrupciones recibidas en background)
static volatile bool interrupcion_leida = false;
static pthread_t hilo_interrupt;
// ====== CHECK3: FIN variables globales TLB/CACHE/MMU ======

// ====== CHECK3: INICIO prototipos auxiliares ======
void mmu_init(t_config* cfg, t_log* logger);
int  mmu_translate(int pid, int logical_addr, t_log* logger);
bool hay_interrupcion(int sock_int);
// ====== CHECK3: FIN prototipos auxiliares ======

// ----------------------------------------------------------------
// HILO: escucha interrupciones en background por sock_int
// ----------------------------------------------------------------
void* escucha_interrupcion(void* arg){    
    int sock_int = *(int*)arg;
    char buf;
    while(1){
         int r = recv(sock_int, &buf, 1, MSG_DONTWAIT);
        if (r > 0) {
            interrupcion_leida = true;
            break;
        }
        usleep(5000);
    }
    return NULL;
}

// Implementación de cargar_config
t_config* cargar_config(const char* path) {
    return config_create(path);
}

// Implementación de inicializar_logger
t_log* inicializar_logger(const char* log_path, const char* program_name, const char* nivel_log) {
    int lvl = (nivel_log[0] == 'D') ? LOG_LEVEL_DEBUG : LOG_LEVEL_INFO;
    return log_create(log_path, program_name, true, lvl);
}

// ====== CHECK3: INICIO MMU, TLB y Cache helpers ======
void mmu_init(t_config* cfg, t_log* logger) {
    TAM_PAGINA = config_get_int_value(cfg, "TAM_PAGINA");
    ENTRADAS_TLB = config_get_int_value(cfg, "ENTRADAS_TLB");
    ENTRADAS_CACHE = config_get_int_value(cfg, "ENTRADAS_CACHE");
    strcpy(REEMPLAZO_TLB, config_get_string_value(cfg, "REEMPLAZO_TLB"));
    strcpy(REEMPLAZO_CACHE, config_get_string_value(cfg, "REEMPLAZO_CACHE"));

    tlb = list_create();
    cache = list_create();
    cache_pointer = 0;
    tlb_tick = 0;

    log_info(logger, "MMU INIT: PAG=%d, TLB=%d/%s, CACHE=%d/%s", TAM_PAGINA, ENTRADAS_TLB, REEMPLAZO_TLB, ENTRADAS_CACHE, REEMPLAZO_CACHE);
}

//Traduce addr logica -> fisica usando cache y TLB con logs
int mmu_translate(int pid, int logical_addr, t_log* logger) {
    int page = logical_addr / TAM_PAGINA;
    int offset = logical_addr % TAM_PAGINA;

    // 1. Buscar en Cache (CLOCK)
    for(int i=0; i<list_size(cache); i++) {
        cache_entry_t* c = list_get(cache, i);
        if(c->pid == pid && c->page == page) {
            c->used = true;
            log_info(logger, "PID: %d - Cache Hit - Pagina: %d", pid, page);
            return (c->page * TAM_PAGINA) + offset;
        }
    }
    log_info(logger, "PID: %d - Cache Miss - Pagina: %d", pid, page);

    // Reemplazo CLOCK
    if(list_size(cache) < ENTRADAS_CACHE) {
        cache_entry_t* nuevo = malloc(sizeof(cache_entry_t));
        nuevo->pid = pid; nuevo->page = page; nuevo->used=true; nuevo->dirty=false;
        list_add(cache, nuevo);
        log_info(logger, "PID: %d - Cache Add - Pagina: %d", pid, page);
    } else {
        int tries = 0;
        while(tries < ENTRADAS_CACHE) {
            cache_entry_t* c = list_get(cache, cache_pointer);
            if(!c->used) {
                if(c->dirty) log_info(logger, "Memory Update - Pagina: %d", c->page);
                c->pid = pid; c->page = page; c->used=true; c->dirty=false;
                log_info(logger, "Cache Replace - Nueva Pagina: %d", page);
                break;
            } else c->used = false;
            cache_pointer = (cache_pointer+1)%ENTRADAS_CACHE;
            tries++;
        }
    }

    // 2. Buscar en TLB (FIFO/LRU)
    tlb_tick++;
    for(int i=0; i<list_size(tlb); i++) {
        tlb_entry_t* t = list_get(tlb, i);
        if(t->pid == pid && t->page == page) {
            t->last_use = tlb_tick;
            log_info(logger, "PID: %d - TLB HIT - Pagina: %d", pid, page);
            return (t->frame * TAM_PAGINA) + offset;
        }
    }
    log_info(logger, "PID: %d - TLB MISS - Pagina: %d", pid, page);

    int frame = page; // Simulación

    if(list_size(tlb) < ENTRADAS_TLB) {
        tlb_entry_t* nuevo = malloc(sizeof(tlb_entry_t));
        nuevo->pid=pid; nuevo->page=page; nuevo->frame=frame; nuevo->last_use=tlb_tick;
        list_add(tlb, nuevo);
        log_info(logger, "TLB Add - Pagina: %d -> Frame: %d", page, frame);
    } else {
        int idx = 0;
        if(strcmp(REEMPLAZO_TLB, "FIFO") == 0) idx=0;
        else if(strcmp(REEMPLAZO_TLB, "LRU") == 0) {
            uint64_t min = ((tlb_entry_t*)list_get(tlb,0))->last_use;
            for(int i=1; i<ENTRADAS_TLB; i++) {
                tlb_entry_t* t = list_get(tlb, i);
                if(t->last_use < min) { min=t->last_use; idx=i; }
            }
        }
        tlb_entry_t* victima = list_remove(tlb, idx);
        log_info(logger, "TLB Remove - Pagina: %d", victima->page);
        free(victima);
        tlb_entry_t* nuevo = malloc(sizeof(tlb_entry_t));
        nuevo->pid=pid; nuevo->page=page; nuevo->frame=frame; nuevo->last_use=tlb_tick;
        list_add(tlb, nuevo);
        log_info(logger, "TLB Add - Pagina: %d -> Frame: %d", page, frame);
    }

    return (frame * TAM_PAGINA) + offset;
}

// helper non-blocking
bool hay_interrupcion(int sock_int) {
    int flags = fcntl(sock_int, F_GETFL, 0);
    fcntl(sock_int, F_SETFL, flags | O_NONBLOCK);
    char b;
    int r = recv(sock_int, &b, 1, 0);
    fcntl(sock_int, F_SETFL, flags);
    return (r > 0);
}

//==== cpu_run: FETCH-DECODE-EXECUTE con syscalls e interrupciones ====
void cpu_run(int sock_disp, int sock_int, int sock_mem, t_log* logger){
    // INICIO INIT MMU/TLB/CACHE
    t_config* cfg = cargar_config("cpu.cfg");
    mmu_init(cfg, logger);
    
    // Arrancar hilo de interrupciones
    pthread_create(&hilo_interrupt, NULL, escucha_interrupcion, &sock_int);

    while(true){
        //FETCH PCB desde kernel (DISPATCH) 
        t_paquete* paquete_pcb = recibir_paquete(sock_disp)
        Pcb *pcb = deserializar_pcb(paquete_pcb->buffer);

        t_request_get_instruction* instruccion = malloc(sizeof(t_request_get_instruction));    
        instruccion->pid = pcb->pid;
        instruccion->pc = pcb->pc;
        
        while (true) {
            //1)Pedir Instruccion
            enviar_pedido_instruccion(instruccion, sock_mem);
            t_paquete* paquete_instruccion = recibir_paquete(sock_mem);
            char* op = deserializar_string(paquete_instruccion->buffer);

            //log FETCH
            log_info(logger, "FETCH - PID=%d PC=%d", pcb->pid, instruccion->pc);
            log_info(logger, "INSTRUCCION: %s", op);

            // DECODE & EXECUTE
            if      (strcmp(op, "NOOP")  == 0) log_info(logger, "Ejecutando NOOP");
            else if (strcmp(op, "WRITE") == 0) {
                char* addr = strtok(NULL, " ");
                char* dat  = strtok(NULL, "\n");
                int dir_fis = mmu_translate(pcb->pid, atoi(addr), logger);
                log_info(logger, "WRITE addr_log=%s addr_fis=%d data=%s",addr,dir_fis,dat);
                // pendiente: send(sock_mem,...)
            }
            else if (strcmp(op, "READ")  == 0) {
                char* addr = strtok(NULL, " ");
                char* sz   = strtok(NULL, "\n");
                int dir_fis = mmu_translate(pcb->pid, atoi(addr), logger);
                log_info(logger, "READ addr_log=%s addr_fis=%d size=%s", addr, dir_fis, sz);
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
           
        
            // CHECK3: FIN MMU, TLB, CACHE y logs

            (instruccion->pc)++;
            (pcb->instruccion)++;
            enviar_pedido_instruccion(instruccion, sock_mem);

            // ===== LIBERACIÓN OBLIGATORIA =====
            free(op);
            destruir_paquete(paquete_instruccion);

        

         // Chequear interrupciones al final de cada ciclo
            if(hay_interrupcion) {
            log_info(logger, "Llega interrupción al puerto Interrupt");
            hay_interrupcion=0;
            enviar_pcb_desalojo(sock_disp, pcb);
            break;
            //Falta la implementacion de la iterrupcion
            }

        }
        free(instruccion);
        free(pcb);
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

    pthread_create(&hilo_interrupt,NULL, (void*)escucha_interrupcion, NULL);
    
    // 5. Conectarse a memoria y enviar handshake
    int sock_mem=crear_conexion(ip_memoria, puerto_memoria);
    log_info(logger, "Conectado a MEMORIA");

    //6. Enviar Handshake al kernel
    enviarHandshake(sock_disp);
    enviarHandshake(sock_int);
    enviarHandshake(sock_mem);

    // 7. (Check 3): Arrancar ciclo fetch-decode-execute con TLB, Cache y MMU
    cpu_run(sock_disp, sock_int, sock_mem, logger);

    // Checkpoint 3 cumplido

    // Limpieza final
    close(sock_disp);
    close(sock_int);
    close(sock_mem);
    log_destroy(logger);
    return EXIT_SUCCESS;
}