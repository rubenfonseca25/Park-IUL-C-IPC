/****************************************************************************************
 ** ISCTE-IUL: Trabalho prático 3 de Sistemas Operativos 2024/2025, Enunciado Versão 1+
 **
 ** Aluno: Nº: 129837      Nome: Rúben Lopes Fonseca
 ** Nome do Módulo: cliente.c
 ** Descrição/Explicação do Módulo:
 **
 **
 ***************************************************************************************/

// #define SO_HIDE_DEBUG                // Uncomment this line to hide all @DEBUG statements
#include "defines.h"

/*** Variáveis Globais ***/
int msgId = -1;                         // Variável que tem o ID da Message Queue
MsgContent clientRequest;               // Pedido enviado do Cliente para o Servidor
int recebeuRespostaServidor = FALSE;    // Variável que determina se o Cliente já recebeu uma resposta do Servidor

/**
 * @brief Processamento do processo Cliente.
 *        OS ALUNOS NÃO DEVERÃO ALTERAR ESTA FUNÇÃO.
 */
int main () {
    so_debug("<");

    // c1_IniciaCliente:
    c1_1_GetMsgQueue(IPC_KEY, &msgId);
    c1_2_ArmaSinaisCliente();

    // c2_CheckinCliente:
    c2_1_InputEstacionamento(&clientRequest);
    c2_2_EscrevePedido(msgId, clientRequest);

    c3_ProgramaAlarme(MAX_ESPERA);

    // c4_AguardaRespostaServidor:
    c4_1_EsperaRespostaServidor(msgId, &clientRequest);
    c4_2_DesligaAlarme();

    c5_MainCliente(msgId, &clientRequest);

    so_error("Cliente", "O programa nunca deveria ter chegado a este ponto!");
    so_debug(">");
    return 0;
}

/**
 * @brief c1_1_GetMsgQueue Ler a descrição da tarefa C1.1 no enunciado
 * @param ipcKey (I) Identificador de IPC a ser usada para o projeto
 * @param pmsgId (O) identificador aberto de IPC
 */
void c1_1_GetMsgQueue(key_t ipcKey, int *pmsgId) {
    so_debug("< [@param ipcKey:0x0%x]", ipcKey);

    *pmsgId = msgget(ipcKey, ACCESS_PERMS);
    if(*pmsgId == -1){
        so_error("C1.1", "Erro ao obter a Message Queue");
        exit(1);
    }
    so_success("C1.1", "Message Queue aberta com sucesso");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *pmsgId:%d]", *pmsgId);
}

/**
 * @brief c1_2_ArmaSinaisCliente Ler a descrição da tarefa C1.2 no enunciado
 */
void c1_2_ArmaSinaisCliente() {
    so_debug("<");

    if(signal(SIGINT, c6_TrataCtrlC) == SIG_ERR){
        so_error("C1.2", "Não foi possível armar o sinal SIGINT");
        exit(1);
    }
    if(signal(SIGALRM, c7_TrataAlarme) == SIG_ERR){
        so_error("C1.2", "Não foi possível armar o sinal SIGALRM");
        exit(1);
    }
    so_success("C1.2", "Sinais armados com sucesso");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief c2_1_InputEstacionamento Ler a descrição da tarefa C2.1 no enunciado
 * @param pclientRequest (O) pedido a ser enviado por este Cliente ao Servidor
 */
void c2_1_InputEstacionamento(MsgContent *pclientRequest) {
    so_debug("<");

    printf("Park-IUL: Check-in Viatura\n");
    printf("----------------------------\n");
    printf("Introduza a matrícula da viatura: ");
    char matr[10];
    int matr_len = 10;
    so_gets(matr, matr_len);
    if(matr[0] == '\0'){
        so_error("C2.1", "Campo Matrícula em Branco");
        exit(1);
    }
    int count = 0;
    for(int i = 0; i < matr_len; i++){
        if(matr[i] == ' ' || matr[i] == '\t'){
            count++;
        }
    }
    if(count == matr_len - 1){
        so_error("C2.1", "Campo Matrícula Inválido");
        exit(1);
    } 
    printf("Introduza o país da viatura: ");
    char pais[3];
    int pais_len = 3;
    so_gets(pais, pais_len);
    if(pais[0] == '\0'){
        so_error("C2.1", "Campo País em Branco");
        exit(1);
    }
    count = 0;
    for(int i = 0; i < pais_len; i++){
        if(pais[i] == ' ' || pais[i] == '\t'){
            count++;
        }
    }
    if(count == pais_len - 1){
        so_error("C2.1", "Campo País Inválido");
        exit(1);
    } 
    printf("Introduza a categoria da viatura: ");
    char categ[2];
    int categ_len = 2;
    so_gets(categ, categ_len);
    if(categ[0] == '\0'){
        so_error("C2.1", "Campo Categoria em Branco");
        exit(1);
    }
    else if(categ[0] == ' ' || categ[0] == '\t'){
        so_error("C2.1", "Campo Categoria Inválido");
        exit(1);
    }
    printf("Introduza o nome do condutor: ");
    char nome[80];
    int nome_len = 80;
    so_gets(nome, nome_len);
    if(nome[0] == '\0'){
        so_error("C2.1", "Nome em Branco");
        exit(1);
    }
    count = 0;
    for(int i = 0; i < nome_len; i++){
        if(nome[i] == ' ' || nome[i] == '\t'){
            count++;
        }
    }
    if(count == nome_len - 1){
        so_error("C2.1", "Nome Inválido");
        exit(1);
    }
    
    strcpy(pclientRequest->msgData.est.viatura.matricula, matr);
    strcpy(pclientRequest->msgData.est.viatura.pais, pais);
    pclientRequest->msgData.est.viatura.categoria = categ[0];
    strcpy(pclientRequest->msgData.est.viatura.nomeCondutor, nome);
    int pidC = getpid();
    int pidSD = -1;
    pclientRequest->msgData.est.pidCliente = pidC;
    pclientRequest->msgData.est.pidServidorDedicado = pidSD;
    so_success("C2.1", "%s %s %s %s %d %d", matr, pais, categ, nome, pidC, pidSD);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [*pclientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", pclientRequest->msgType, pclientRequest->msgData.status, pclientRequest->msgData.est.viatura.matricula, pclientRequest->msgData.est.viatura.pais, pclientRequest->msgData.est.viatura.categoria, pclientRequest->msgData.est.viatura.nomeCondutor, pclientRequest->msgData.est.pidCliente, pclientRequest->msgData.est.pidServidorDedicado, pclientRequest->msgData.infoTarifa);
}

/**
 * @brief c2_2_EscrevePedido Ler a descrição da tarefa C2.2 no enunciado
 * @param msgId (I) identificador aberto de IPC
 * @param clientRequest (I) pedido a ser enviado por este Cliente ao Servidor
 */
void c2_2_EscrevePedido(int msgId, MsgContent clientRequest) {
    so_debug("< [@param msgId:%d, clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", msgId, clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    clientRequest.msgType = MSGTYPE_LOGIN;
    if(msgsnd(msgId, &clientRequest, sizeof(clientRequest.msgData), 0) == -1){
        so_error("C2.2", "Erro ao enviar mensagem ao servidor");
        exit(1);
    }
    so_success("C2.2", "Mensagem enviada ao servidor com sucesso");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief c3_ProgramaAlarme Ler a descrição da tarefa C3 no enunciado
 * @param segundos (I) número de segundos a programar no alarme
 */
void c3_ProgramaAlarme(int segundos) {
    so_debug("< [@param segundos:%d]", segundos);

    alarm(segundos);
    so_success("C3", "Espera resposta em %d segundos", segundos);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief c4_1_EsperaRespostaServidor Ler a descrição da tarefa C4.1 no enunciado
 * @param msgId (I) identificador aberto de IPC
 * @param pclientRequest (O) mensagem enviada por um Servidor Dedicado
 */
void c4_1_EsperaRespostaServidor(int msgId, MsgContent *pclientRequest) {
    so_debug("< [@param msgId:%d]", msgId);

    if(msgrcv(msgId, &(*pclientRequest), sizeof(pclientRequest->msgData), getpid(), 0) == -1){
        so_error("C4.1", "Não foi possível receber a mensagem do servidor");
        exit(1);
    }
    if(pclientRequest->msgData.status == CLIENT_ACCEPTED){
        so_success("C4.1", "Check-in realizado com sucesso");
    }
    else if(pclientRequest->msgData.status == ESTACIONAMENTO_TERMINADO){
        so_success("C4.1", "Não é possível estacionar");
        exit(0);
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [*pclientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", pclientRequest->msgType, pclientRequest->msgData.status, pclientRequest->msgData.est.viatura.matricula, pclientRequest->msgData.est.viatura.pais, pclientRequest->msgData.est.viatura.categoria, pclientRequest->msgData.est.viatura.nomeCondutor, pclientRequest->msgData.est.pidCliente, pclientRequest->msgData.est.pidServidorDedicado, pclientRequest->msgData.infoTarifa);
}

/**
 * @brief c4_2_DesligaAlarme Ler a descrição da tarefa C4.2 no enunciado
 */
void c4_2_DesligaAlarme() {
    so_debug("<");

    alarm(0);
    so_success("C4.2", "Desliguei alarme");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief c5_MainCliente Ler a descrição da tarefa C5 no enunciado
 * @param msgId (I) identificador aberto de IPC
 * @param pclientRequest (O) mensagem enviada por um Servidor Dedicado
 */
void c5_MainCliente(int msgId, MsgContent *pclientRequest) {
    so_debug("< [@param msgId:%d]", msgId);

    while(1){
        if(msgrcv(msgId, &(*pclientRequest), sizeof(pclientRequest->msgData), getpid(), 0) == -1){
            so_error("C5", "Erro ao receber a mensagem do servidor");
            exit(1);
        }
        if(pclientRequest->msgData.status == INFO_TARIFA){
            so_success("C5", "%s", pclientRequest->msgData.infoTarifa);
        }
        else if(pclientRequest->msgData.status == ESTACIONAMENTO_TERMINADO){
            so_success("C5", "Estacionamento terminado");
            exit(0);
        }
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [*pclientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", pclientRequest->msgType, pclientRequest->msgData.status, pclientRequest->msgData.est.viatura.matricula, pclientRequest->msgData.est.viatura.pais, pclientRequest->msgData.est.viatura.categoria, pclientRequest->msgData.est.viatura.nomeCondutor, pclientRequest->msgData.est.pidCliente, pclientRequest->msgData.est.pidServidorDedicado, pclientRequest->msgData.infoTarifa);
}

/**
 * @brief  c6_TrataCtrlC Ler a descrição da tarefa C6 no enunciado
 * @param  sinalRecebido (I) número do sinal que é recebido por esta função (enviado pelo SO)
 */
void c6_TrataCtrlC(int sinalRecebido) {
    so_debug("< [@param sinalRecebido:%d, msgId:%d, clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", sinalRecebido, msgId, clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    if(msgsnd(msgId, &clientRequest, sizeof(clientRequest.msgData), 0) == -1){
        so_error("C6", "Erro ao enviar mensagem ao servidor dedicado");
        exit(1);
    }
    so_success("C6", "Cliente: Shutdown");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  c7_TrataAlarme Ler a descrição da tarefa C7 no enunciado
 * @param  sinalRecebido (I) número do sinal que é recebido por esta função (enviado pelo SO)
 */
void c7_TrataAlarme(int sinalRecebido) {
    so_debug("< [@param sinalRecebido:%d]", sinalRecebido);

    so_error("C7", "Cliente: Timeout");
    exit(0);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}