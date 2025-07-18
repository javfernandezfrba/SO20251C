#include "serialization.h"
#include "sockets.h"

t_paquete* recibir_paquete(int unSocket){
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer));

    // Primero recibimos el codigo de operacion
    recv(unSocket, &(paquete->codigo_operacion), sizeof(uint8_t), 0);

    // Después ya podemos recibir el buffer. Primero su tamaño seguido del contenido
    recv(unSocket, &(paquete->buffer->size), sizeof(uint32_t), 0);
    paquete->buffer->stream = malloc(paquete->buffer->size);
    recv(unSocket, paquete->buffer->stream, paquete->buffer->size, 0);
    
    
    return paquete;
}

void enviar_paquete(t_paquete* paquete, int un_socket){

    // Armamos el stream a enviar
    void* a_enviar = malloc(paquete->buffer->size + sizeof(uint8_t) + sizeof(uint32_t));
    int offset = 0;

    memcpy(a_enviar + offset, &(paquete->codigo_operacion), sizeof(uint8_t));

    offset += sizeof(uint8_t);
    memcpy(a_enviar + offset, &(paquete->buffer->size), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(a_enviar + offset, paquete->buffer->stream, paquete->buffer->size);

    send(un_socket, a_enviar, paquete->buffer->size + sizeof(uint8_t) + sizeof(uint32_t), 0);

    // No nos olvidamos de liberar la memoria que ya no usaremos
    free(a_enviar);
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
    }

t_buffer* serializar_string(char* texto) {
    t_buffer* buffer = malloc(sizeof(t_buffer));

    uint32_t texto_length = strlen(texto) + 1; // +1 para incluir el '\0'

    buffer->size = sizeof(uint32_t) + texto_length; // tamaño del entero + string
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    void* stream = buffer->stream;

    // Primero copiamos la longitud del string
    memcpy(stream + buffer->offset, &texto_length, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    // Luego copiamos el string completo
    memcpy(stream + buffer->offset, texto, texto_length);
    buffer->offset += texto_length;

    return buffer;
}

char* deserializar_string(t_buffer* buffer) {
    void* stream = buffer->stream;
    uint32_t texto_length;

    // Leemos la longitud del string
    memcpy(&texto_length, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    // Reservamos espacio para el string (ya incluye el '\0')
    char* texto = malloc(texto_length);

    // Copiamos el string desde el buffer
    memcpy(texto, stream, texto_length);

    return texto;
}

void enviar_string_con_codigo(int socket, char* texto) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = ENVIAR_STRING;
    paquete->buffer = serializar_string(texto);

    enviar_paquete(paquete, socket);

    // Liberar memoria
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

t_buffer* serializar_instruccion(t_request_get_instruction* instruccion) {
    t_buffer* buffer = malloc(sizeof(t_buffer));

    buffer->size = sizeof(uint32_t) * 2; // pid + pc
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    void* stream = buffer->stream;

    memcpy(stream + buffer->offset, &(instruccion->pid), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(stream + buffer->offset, &(instruccion->pc), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    return buffer;
}

t_request_get_instruction* deserializar_instruccion(t_buffer* buffer) {
    t_request_get_instruction* instruccion = malloc(sizeof(t_request_get_instruction));
    
    void* stream = buffer->stream;

    memcpy(&(instruccion->pid), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    memcpy(&(instruccion->pc), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    return instruccion;
}

void enviar_pcb_exec(int unSocket, t_pcb_init* unPcb) {
    // Serializamos el PCB
    t_buffer* buffer = serializar_pcb_init(unPcb);

    // Creamos el paquete
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = CODIGO_PCB_EXEC; // Asegurate de usar el valor correcto
    paquete->buffer = buffer;

    // Enviamos el paquete
    enviar_paquete(paquete, unSocket);

    // Liberamos recursos
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

void enviar_pcb_desalojo(int unSocket, t_pcb_init* unPcb) {
    // Serializamos el PCB
    t_buffer* buffer = serializar_pcb_init(unPcb);

    // Creamos el paquete
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = CODIGO_DESALOJO; // Asegurate de usar el valor correcto
    paquete->buffer = buffer;

    // Enviamos el paquete
    enviar_paquete(paquete, unSocket);

    // Liberamos recursos
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

void enviar_pedido_instruccion(t_request_get_instruction* instruccion, int unSocket) {
    // Crear buffer
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(uint32_t) * 2; // pid y pc
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    // Serializar instrucción
    void* stream = buffer->stream;
    memcpy(stream + buffer->offset, &(instruccion->pid), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(stream + buffer->offset, &(instruccion->pc), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    // Crear paquete
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = GET_INSTRUCTION; // Asegurate de tener este enum definido
    paquete->buffer = buffer;

    // Enviar paquete
    enviar_paquete(paquete, unSocket);

    // Liberar memoria
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

t_buffer* serializar_pcb_init(t_pcb_init* pcb_init) {
    t_buffer* buffer = malloc(sizeof(t_buffer));

    uint32_t path_length = strlen(pcb_init->path) + 1;

    buffer->size = sizeof(int)               // pid
                 + sizeof(uint32_t)          // longitud del path
                 + path_length               // contenido del path
                 + sizeof(long);             // tamanio
                 + sizeof(int);              // pc

    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    void* stream = buffer->stream;

    memcpy(stream + buffer->offset, &(pcb_init->pid), sizeof(int));
    buffer->offset += sizeof(int);

    memcpy(stream + buffer->offset, &path_length, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(stream + buffer->offset, pcb_init->path, path_length);
    buffer->offset += path_length;

    memcpy(stream + buffer->offset, &(pcb_init->tamanio), sizeof(long));
    buffer->offset += sizeof(long);

    memcpy(stream + buffer->offset, &(pcb_init->pc), sizeof(int));
    buffer->offset += sizeof(int);

    return buffer;
}

t_pcb_init* deserializar_pcb_init(t_buffer* buffer) {
    t_pcb_init* pcb_init = malloc(sizeof(t_pcb_init));
    void* stream = buffer->stream;

    memcpy(&(pcb_init->pid), stream, sizeof(int));
    stream += sizeof(int);

    uint32_t path_length;
    memcpy(&path_length, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    pcb_init->path = malloc(path_length);
    memcpy(pcb_init->path, stream, path_length);
    stream += path_length;

    memcpy(&(pcb_init->tamanio), stream, sizeof(long));
    stream += sizeof(long);

    memcpy(&(pcb_init->pid), stream, sizeof(int));

    return pcb_init;
}

void enviar_pcb_init(int socket, t_pcb_init* pcb_init) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = GET_FREE_SPACE; // Usá el valor correspondiente

    paquete->buffer = serializar_pcb_init(pcb_init);

    enviar_paquete(paquete, socket);

    // Liberamos todo
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

void destruir_paquete(t_paquete* paquete) {
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

t_buffer* serializar_pedido_suspension(int32_t pid) {
    t_buffer* buffer = malloc(sizeof(t_buffer));

    buffer->size = sizeof(int32_t);
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &pid, sizeof(int32_t));

    return buffer;
}

void enviar_pedido_suspension(int socket, int32_t pid) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = CODIGO_PEDIDO_SUSPENSION;  // Definilo en tu enum
    paquete->buffer = serializar_pedido_suspension(pid);

    enviar_paquete(paquete, socket);

    // Liberar memoria
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

int32_t deserializar_pedido_suspension(t_buffer* buffer) {
    int32_t pid;
    memcpy(&pid, buffer->stream, sizeof(int32_t));
    return pid;
}

t_buffer* serializar_info_memoria(info_memoria_t* info) {
    t_buffer* buffer = malloc(sizeof(t_buffer));

    buffer->size = sizeof(int32_t) * 3;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    void* stream = buffer->stream;

    memcpy(stream + buffer->offset, &(info->tamanio_pag), sizeof(int32_t));
    buffer->offset += sizeof(int32_t);

    memcpy(stream + buffer->offset, &(info->cant_entradas_pag), sizeof(int32_t));
    buffer->offset += sizeof(int32_t);

    memcpy(stream + buffer->offset, &(info->cant_niveles), sizeof(int32_t));
    buffer->offset += sizeof(int32_t);

    return buffer;
}

void enviar_info_memoria(int32_t socket, info_memoria_t* info) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = INFO_MEMORIA; // ⚠️ Asegurate de definir este valor en tu enum
    paquete->buffer = serializar_info_memoria(info);

    enviar_paquete(paquete, socket);

    // Liberar memoria
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

info_memoria_t* deserializar_info_memoria(t_buffer* buffer) {
    info_memoria_t* info = malloc(sizeof(info_memoria_t));
    void* stream = buffer->stream;

    memcpy(&(info->tamanio_pag), stream, sizeof(int32_t));
    stream += sizeof(int32_t);

    memcpy(&(info->cant_entradas_pag), stream, sizeof(int32_t));
    stream += sizeof(int32_t);

    memcpy(&(info->cant_niveles), stream, sizeof(int32_t));

    return info;
}


t_buffer* serializar_pedido_io(T_pedido_io* pedido) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    uint32_t nombre_length = strlen(pedido->nombre_io) + 1;

    buffer->size = sizeof(uint32_t)          // longitud del string
                 + nombre_length             // contenido del string
                 + sizeof(long);  
                 + sizeof(int32_t);          
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    void* stream = buffer->stream;

    // Serializamos longitud y contenido del nombre_io
    memcpy(stream + buffer->offset, &nombre_length, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(stream + buffer->offset, pedido->nombre_io, nombre_length);
    buffer->offset += nombre_length;

    // Serializamos tiempo_io
    memcpy(stream + buffer->offset, &(pedido->tiempo_io), sizeof(long));
    buffer->offset += sizeof(long);

    memcpy(stream + buffer->offset, &(pedido->pc), sizeof(int32_t));
    buffer->offset += sizeof(int32_t);

    return buffer;
}

void enviar_pedido_io(int socket, T_pedido_io* pedido) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = IO;  // ⚠️ Asegurate de definir este código en tu enum
    paquete->buffer = serializar_pedido_io(pedido);

    enviar_paquete(paquete, socket);

    // Liberar memoria
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

T_pedido_io* deserializar_pedido_io(t_buffer* buffer) {
    T_pedido_io* pedido = malloc(sizeof(T_pedido_io));
    void* stream = buffer->stream;

    uint32_t nombre_length = 0;
    memcpy(&nombre_length, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    pedido->nombre_io = malloc(nombre_length);
    memcpy(pedido->nombre_io, stream, nombre_length);
    stream += nombre_length;

    memcpy(&(pedido->tiempo_io), stream, sizeof(long));
    stream+= sizeof(long);

    memcpy(&(pedido->pc), stream, sizeof(int32_t));

    return pedido;
}

t_buffer* serializar_request_get_frame(t_request_get_frame* req) {
    t_buffer* buffer = malloc(sizeof(t_buffer));

    buffer->size = sizeof(uint32_t)       // pid
                 + sizeof(uint32_t)       // cantidad_entradas
                 + sizeof(int32_t) * req->cantidad_entradas; // entradas

    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream + buffer->offset, &(req->pid), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(buffer->stream + buffer->offset, &(req->cantidad_entradas), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(buffer->stream + buffer->offset, req->entrada_tabla, sizeof(int32_t) * req->cantidad_entradas);
    buffer->offset = 0; // Reset por seguridad

    return buffer;
}

t_request_get_frame* deserializar_request_get_frame(t_buffer* buffer) {
    t_request_get_frame* req = malloc(sizeof(t_request_get_frame));
    buffer->offset = 0;

    memcpy(&(req->pid), buffer->stream + buffer->offset, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(&(req->cantidad_entradas), buffer->stream + buffer->offset, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    req->entrada_tabla = malloc(sizeof(int32_t) * req->cantidad_entradas);
    memcpy(req->entrada_tabla, buffer->stream + buffer->offset, sizeof(int32_t) * req->cantidad_entradas);
    buffer->offset = 0;

    return req;
}


void enviar_request_get_frame(int socket, t_request_get_frame* req) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = REQUEST_GET_FRAME;
    paquete->buffer = serializar_request_get_frame(req);
    enviar_paquete(paquete, socket);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

void enviar_response_get_frame(int socket, t_response_get_frame* res) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = RESPONSE_GET_FRAME;
    paquete->buffer = serializar_response_get_frame(res);
    enviar_paquete(paquete, socket);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

t_buffer* serializar_response_get_frame(t_response_get_frame* res) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(uint32_t);
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &(res->nro_marco), sizeof(uint32_t));
    return buffer;
}

t_response_get_frame* deserializar_response_get_frame(t_buffer* buffer) {
    t_response_get_frame* res = malloc(sizeof(t_response_get_frame));
    memcpy(&(res->nro_marco), buffer->stream, sizeof(uint32_t));
    return res;
}

t_buffer* serializar_request_read(t_request_read* req) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(uint32_t) * 3; // pid + dir_fisica
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &(req->pid), sizeof(uint32_t));
    memcpy(buffer->stream + sizeof(uint32_t), &(req->dir_fisica), sizeof(uint32_t));
    memcpy(buffer->stream + sizeof(uint32_t), &(req->tamanio), sizeof(uint32_t));

    return buffer;
}

t_request_read* deserializar_request_read(t_buffer* buffer) {
    t_request_read* req = malloc(sizeof(t_request_read));
    void* stream = buffer->stream;

    memcpy(&(req->pid), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    memcpy(&(req->dir_fisica), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    memcpy(&(req->tamanio), stream, sizeof(uint32_t));

    return req;
}

void enviar_request_read(int socket, t_request_read* req) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = REQUEST_READ;
    paquete->buffer = serializar_request_read(req);
    enviar_paquete(paquete, socket);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

t_buffer* serializar_request_page(t_request_read* req) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(uint32_t) * 2; // pid + dir_fisica
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &(req->pid), sizeof(uint32_t));
    memcpy(buffer->stream + sizeof(uint32_t), &(req->dir_fisica), sizeof(uint32_t));

    return buffer;
}

t_request_read* deserializar_request_page(t_buffer* buffer) {
    t_request_read* req = malloc(sizeof(t_request_read));
    void* stream = buffer->stream;

    memcpy(&(req->pid), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    memcpy(&(req->dir_fisica), stream, sizeof(uint32_t));

    return req;
}

void enviar_request_page(int socket, t_request_read* req) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = REQUEST_PAGE;
    paquete->buffer = serializar_request_read(req);
    enviar_paquete(paquete, socket);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}


t_buffer* serializar_response_write(t_response_write* res) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(bool);
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &(res->exito), sizeof(bool));
    return buffer;
}

t_response_write* deserializar_response_write(t_buffer* buffer) {
    t_response_write* res = malloc(sizeof(t_response_write));
    memcpy(&(res->exito), buffer->stream, sizeof(bool));
    return res;
}

void enviar_response_write(int socket, t_response_write* res) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = RESPONSE_WRITE;
    paquete->buffer = serializar_response_write(res);
    enviar_paquete(paquete, socket);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

t_buffer* serializar_request_write(t_request_write* req) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    uint32_t tamanio_valor = strlen(req->valor) + 1; // +1 para incluir el '\0'

    buffer->size = sizeof(uint32_t) * 2 + tamanio_valor;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream + buffer->offset, &(req->pid), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(buffer->stream + buffer->offset, &(req->dir_fisica), sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);

    memcpy(buffer->stream + buffer->offset, req->valor, tamanio_valor);
    buffer->offset += tamanio_valor;

    return buffer;
}

t_request_write* deserializar_request_write(t_buffer* buffer) {
    t_request_write* req = malloc(sizeof(t_request_write));
    uint32_t offset = 0;

    memcpy(&(req->pid), buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(&(req->dir_fisica), buffer->stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // Copiamos string con '\0' incluido
    char* valor_con_corte = strdup((char*) (buffer->stream + offset));
    req->valor = valor_con_corte;

    return req;
}

void enviar_request_write(int socket, t_request_write* req) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = 0;  // Podés reemplazar con el código correspondiente si lo tenés definido
    paquete->buffer = serializar_request_write(req);

    enviar_paquete(paquete, socket);
}


t_buffer* serializar_response_read(t_response_read* res) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    uint32_t tamanio_valor = strlen(res->valor) + 1; // +1 para incluir el '\0'

    buffer->size = tamanio_valor;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, res->valor, tamanio_valor);

    return buffer;
}

t_response_read* deserializar_response_read(t_buffer* buffer) {
    t_response_read* res = malloc(sizeof(t_response_read));

    // Copiamos string incluyendo el '\0'
    res->valor = strdup((char*) buffer->stream);

    return res;
}

void enviar_response_read(int socket, t_response_read* res) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = 0;  // Podés cambiarlo por el enum correspondiente
    paquete->buffer = serializar_response_read(res);

    enviar_paquete(paquete, socket);
}

t_buffer* serializar_dump_memory(t_request_dump_memory* req) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(int32_t) * 2; // pid + pc
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &(req->pid), sizeof(int32_t));
    memcpy(buffer->stream + sizeof(int32_t), &(req->pc), sizeof(int32_t));

    return buffer;
}

t_request_dump_memory* deserializar_dump_memory(t_buffer* buffer) {
    t_request_dump_memory* req = malloc(sizeof(t_request_dump_memory));
    void* stream = buffer->stream;

    memcpy(&(req->pid), stream, sizeof(int32_t));
    stream += sizeof(int32_t);
    memcpy(&(req->pc), stream, sizeof(int32_t));

    return req;
}

void enviar_pedido_memory_dump(int32_t socket, int32_t pid, int32_t pc) {
    t_request_dump_memory* req = malloc(sizeof(t_request_dump_memory));
    req->pid = pid;
    req->pc = pc;

    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = DUMP_MEMORY;
    paquete->buffer = serializar_dump_memory(req);

    enviar_paquete(paquete, socket);

    free(req);
}

t_buffer* serializar_request_actualizar(t_request_actualizar* req) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    uint32_t largo_valor = strlen(req->valor) + 1; // +1 para el '\0'

    buffer->size = sizeof(uint32_t) * 2 + largo_valor;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    void* stream = buffer->stream;
    memcpy(stream, &(req->pid), sizeof(uint32_t));
    stream += sizeof(uint32_t);

    memcpy(stream, &(req->dir_fisica), sizeof(uint32_t));
    stream += sizeof(uint32_t);

    memcpy(stream, req->valor, largo_valor); // Incluye el '\0'

    return buffer;
}

t_request_actualizar* deserializar_request_actualizar(t_buffer* buffer) {
    t_request_actualizar* req = malloc(sizeof(t_request_actualizar));
    void* stream = buffer->stream;

    memcpy(&(req->pid), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    memcpy(&(req->dir_fisica), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    req->valor = strdup((char*)stream); // Copiamos hasta '\0'

    return req;
}

void enviar_request_actualizar(int32_t sock, t_request_actualizar* req) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = REQUEST_ACTUALIZAR;
    paquete->buffer = serializar_request_actualizar(req);

    enviar_paquete(paquete, sock);
}

t_buffer* serializar_response_actualizar(t_response_actualizar* res) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(bool);
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &(res->exito), sizeof(bool));

    return buffer;
}

t_response_actualizar* deserializar_response_actualizar(t_buffer* buffer) {
    t_response_actualizar* res = malloc(sizeof(t_response_actualizar));
    memcpy(&(res->exito), buffer->stream, sizeof(bool));
    return res;
}

void enviar_response_actualizar(int32_t sock, t_response_actualizar* res) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = RESPONSE_ACTUALIZAR;
    paquete->buffer = serializar_response_actualizar(res);

    enviar_paquete(paquete, sock);
}

t_buffer* serializar_pedido_desuspension(t_desuspension* desusp) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(int32_t) * 2;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream + buffer->offset, &(desusp->pid), sizeof(int32_t));
    buffer->offset += sizeof(int32_t);

    memcpy(buffer->stream + buffer->offset, &(desusp->tamanio), sizeof(int32_t));
    buffer->offset += sizeof(int32_t);

    return buffer;
}

t_desuspension* deserializar_pedido_desuspension(t_buffer* buffer) {
    t_desuspension* desusp = malloc(sizeof(t_desuspension));
    void* stream = buffer->stream;

    memcpy(&(desusp->pid), stream, sizeof(int32_t));
    stream += sizeof(int32_t);

    memcpy(&(desusp->tamanio), stream, sizeof(int32_t));

    return desusp;
}

void enviar_pedido_desuspension(int32_t socket, t_desuspension* req) {
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = DESUSPENDER_PROCESO;
    paquete->buffer = serializar_pedido_desuspension(req);

    enviar_paquete(paquete, socket);
}

t_buffer* serializar_request_exit(t_request_exit* req) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(int32_t);
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &(req->pid), sizeof(int32_t));
    return buffer;
}

t_request_exit* deserializar_request_exit(t_buffer* buffer) {
    t_request_exit* req = malloc(sizeof(t_request_exit));
    memcpy(&(req->pid), buffer->stream, sizeof(int32_t));
    return req;
}

void enviar_pedido_exit(int32_t socket, int32_t pid, int32_t pc) {
    t_request_exit* req = malloc(sizeof(t_request_exit));
    req->pid = pid;

    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = EXIT_OP;
    paquete->buffer = serializar_request_exit(req);

    enviar_paquete(paquete, socket);
}

void enviar_confirmacion(int32_t socket) {
    int32_t confirmacion = 1;
    send(socket, &confirmacion, sizeof(int32_t), 0);
}

void enviar_response_free_space(int32_t sock, bool valor) {
    send(sock, &valor, sizeof(bool), 0);
}

void enviar_request_free_space(int32_t sock, long tamanio) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(long);
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream, &tamanio, sizeof(long));

    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->codigo_operacion = GET_FREE_SPACE;
    paquete->buffer = buffer;

    enviar_paquete(paquete, sock);
}

long deserializar_free_space(t_buffer* buffer) {
    long tamanio;
    memcpy(&tamanio, buffer->stream, sizeof(long));
    return tamanio;
}
