/****************************************************************************************
 ** ISCTE-IUL: Trabalho prático 3 de Sistemas Operativos 2024/2025, Enunciado Versão 1+
 **
 ** Aluno: Nº: 129837      Nome: Rúben Lopes Fonseca
 ** Nome do Módulo: servidor.c
 ** Descrição/Explicação do Módulo:
 **
 **
 ***************************************************************************************/

// #define SO_HIDE_DEBUG                // Uncomment this line to hide all @DEBUG statements
#include "defines.h"

/*** Variáveis Globais ***/
int nrServidoresDedicados = 0;          // Número de servidores dedicados (só faz sentido no processo Servidor)
int shmId = -1;                         // Variável que tem o ID da Shared Memory
int msgId = -1;                         // Variável que tem o ID da Message Queue
int semId = -1;                         // Variável que tem o ID do Grupo de Semáforos
MsgContent clientRequest;               // Pedido enviado do Cliente para o Servidor
Estacionamento *lugaresEstacionamento = NULL;   // Array de Lugares de Estacionamento do parque
int dimensaoMaximaParque;               // Dimensão Máxima do parque (BD), recebida por argumento do programa
int indexClienteBD = -1;                // Índice do cliente que fez o pedido ao servidor/servidor dedicado na BD
long posicaoLogfile = -1;               // Posição no ficheiro Logfile para escrever o log da entrada corrente
LogItem logItem;                        // Informação da entrada corrente a escrever no logfile
int shmIdFACE = -1;                     // Variável que tem o ID da Shared Memory da entidade externa FACE
int semIdFACE = -1;                     // Variável que tem o ID do Grupo de Semáforos da entidade externa FACE
int *tarifaAtual = NULL;                // Inteiro definido pela entidade externa FACE com a tarifa atual do parque

/**
 * @brief  Processamento do processo Servidor e dos processos Servidor Dedicado
 *         OS ALUNOS NÃO DEVERÃO ALTERAR ESTA FUNÇÃO.
 * @param  argc (I) número de Strings do array argv
 * @param  argv (I) array de lugares de estacionamento que irá servir de BD
 * @return Success (0) or not (<> 0)
 */
int main(int argc, char *argv[]) {
    so_debug("<");

    s1_IniciaServidor(argc, argv);
    s2_MainServidor();

    so_error("Servidor", "O programa nunca deveria ter chegado a este ponto!");
    so_debug(">");
    return 0;
}

/**
 * @brief s1_iniciaServidor Ler a descrição da tarefa S1 no enunciado.
 *        OS ALUNOS NÃO DEVERÃO ALTERAR ESTA FUNÇÃO.
 * @param argc (I) número de Strings do array argv
 * @param argv (I) array de lugares de estacionamento que irá servir de BD
 */
void s1_IniciaServidor(int argc, char *argv[]) {
    so_debug("<");

    s1_1_ObtemDimensaoParque(argc, argv, &dimensaoMaximaParque);
    s1_2_ArmaSinaisServidor();
    s1_3_CriaMsgQueue(IPC_KEY, &msgId);
    s1_4_CriaGrupoSemaforos(IPC_KEY, &semId);
    s1_5_CriaBD(IPC_KEY, &shmId, dimensaoMaximaParque, &lugaresEstacionamento);

    so_debug(">");
}

/**
 * @brief s1_1_ObtemDimensaoParque Ler a descrição da tarefa S1.1 no enunciado
 * @param argc (I) número de Strings do array argv
 * @param argv (I) array de lugares de estacionamento que irá servir de BD
 * @param pdimensaoMaximaParque (O) número máximo de lugares do parque, especificado pelo utilizador
 */
void s1_1_ObtemDimensaoParque(int argc, char *argv[], int *pdimensaoMaximaParque) {
    so_debug("< [@param argc:%d, argv:%p]", argc, argv);

    if(argc != 2){
        so_error("S1.1", "Número de argumentos inválido");
        exit(1);
    }
    int i = 0;
    int interptr = 0;
    int count = 0;
    int a = 0;
    while (argv[1][i] != '\0'){
        if(argv[1][i] < '0' || argv[1][i] > '9'){
            interptr = 1;
            break;
        }
        if(argv[1][i] == '0') count++;
        i++;
    }
    a = strlen(argv[1]);
    if(count == a) interptr = 1;
    if(interptr){
        so_error("S1.1", "O Argumento %s não é válido. Tem de ser um número inteiro positivo", argv[1]);
        exit(1);
    }
    char *endptr;
    long valor = strtol(argv[1], &endptr, 10);
    *pdimensaoMaximaParque = (int)valor;
    so_success("S1.1", "Dimensão do Parque: %d\n", *pdimensaoMaximaParque);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *pdimensaoMaximaParque:%d]", *pdimensaoMaximaParque);
}

/**
 * @brief s1_2_ArmaSinaisServidor Ler a descrição da tarefa S1.2 no enunciado
 */
void s1_2_ArmaSinaisServidor() {
    so_debug("<");

    if(signal(SIGINT, s3_TrataCtrlC) == SIG_ERR){
        so_error("S1.2", "Erro no tratamento do sinal SIGINT");
        exit(1);
    }
    if(signal(SIGCHLD, s5_TrataTerminouServidorDedicado) == SIG_ERR){
        so_error("S1.2", "Erro no tratamento do sinal SIGCHLD");
        exit(1);
    }
    so_success("S1.2", "Sinais armados com sucesso");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief s1_3_CriaMsgQueue Ler a descrição da tarefa s1.3 no enunciado
 * @param ipcKey (I) Identificador de IPC a ser usada para o projeto
 * @param pmsgId (O) identificador aberto de IPC
 */
void s1_3_CriaMsgQueue(key_t ipcKey, int *pmsgId) {
    so_debug("< [@param ipcKey:0x0%x]", ipcKey);

    *pmsgId = msgget(ipcKey, NO_FLAGS);
    if(*pmsgId == -1){
        if(errno == ENOENT){
            so_debug("S1.3", "A message queue não existe");
        }
        else{
            so_error("S1.3", "msgget falhou po razões desconhecidas");
            exit(1);
        }
    }
    else{
        if(msgctl(*pmsgId, IPC_RMID, NULL) == -1){
            so_error("S1.3", "Erro ao eliminar a message queue");
            exit(1);
        }
        so_success("S1.3", "A message queue existente foi eliminada");
    }

    *pmsgId = msgget(ipcKey, IPC_CREAT | IPC_EXCL | ACCESS_PERMS);
    if(*pmsgId == -1){
        so_error("S1.3", "Erro ao criar message queue");
        exit(1);
    }
    else{
        so_success("S1.3", "Message queue criada com sucesso");
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *pmsgId:%d]", *pmsgId);
}

/**
 * @brief s1_4_CriaGrupoSemaforos Ler a descrição da tarefa s1.4 no enunciado
 * @param ipcKey (I) Identificador de IPC a ser usada para o projeto
 * @param psemId (O) identificador aberto de IPC
 */
 void s1_4_CriaGrupoSemaforos(key_t ipcKey, int *psemId) {
    so_debug("< [@param ipcKey:0x0%x]", ipcKey);

    *psemId = semget(ipcKey, 0, NO_FLAGS);
    if(*psemId == -1){
        if(errno == ENOENT){
            so_debug("O conjunto de semáforos não existe");
        }
        else{
            so_error("S1.4", "semget falhou por razões desconhecidas");
            exit(1);
        }
    }
    else{
        if(semctl(*psemId, 0, IPC_RMID, NULL) == -1){
            so_error("S1.4", "Erro ao eliminar o conjunto de semáforos");
            exit(1);
        }
        so_success("S1.4", "Conjunto de semáforos eliminado");
    }

    *psemId = semget(ipcKey, 4, IPC_CREAT | IPC_EXCL | ACCESS_PERMS);
    if(*psemId == -1){
        so_error("S1.4", "Erro ao criar conjunto de semáforos");
        exit(1);
    }    
    else{
        so_success("S1.4", "Conjunto de semáforos criado com sucesso");
    }

    union semun{
        int val;
        struct semid_ds *buf;
        unsigned short *array;
    };

    union semun mtx_BD;
    mtx_BD.val = SEM_MUTEX_INITIAL_VALUE;
    if(semctl(*psemId, SEM_MUTEX_BD, SETVAL, mtx_BD) == -1){
        so_error("S1.4", "Erro ao inicializar o valor do SEM_MUTEX_BD a 1");
        exit(1);
    }
    union semun mtx_LF;
    mtx_LF.val = SEM_MUTEX_INITIAL_VALUE;
    if(semctl(*psemId, SEM_MUTEX_LOGFILE, SETVAL, mtx_LF) == -1){
        so_error("S1.4", "Erro ao inicializar o valor do SEM_MUTEX_LOGFILE a 1");
        exit(1);
    }
    union semun srv_ded;
    srv_ded.val = 0;
    if(semctl(*psemId, SEM_SRV_DEDICADOS, SETVAL, srv_ded) == -1){
        so_error("S1.4", "Erro ao inicializar o valor do SEM_SRV_DEDICADOS a 0");
        exit(1);
    }
    union semun srv_lug;
    srv_lug.val = dimensaoMaximaParque;
    if(semctl(*psemId, SEM_LUGARES_PARQUE, SETVAL, srv_lug) == -1){
        so_error("S1.4", "Erro ao inicializar o valor do SEM_LUGARES_PARQUE a %d", dimensaoMaximaParque);
        exit(1);
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *psemId:%d]", *psemId);
}

/**
 * @brief s1_5_CriaBD Ler a descrição da tarefa S1.5 no enunciado
 * @param ipcKey (I) Identificador de IPC a ser usada para o projeto
 * @param pshmId (O) identificador aberto de IPC
 * @param dimensaoMaximaParque (I) número máximo de lugares do parque, especificado pelo utilizador
 * @param plugaresEstacionamento (O) array de lugares de estacionamento que irá servir de BD
 */
void s1_5_CriaBD(key_t ipcKey, int *pshmId, int dimensaoMaximaParque, Estacionamento **plugaresEstacionamento) {
    so_debug("< [@param ipcKey:0x0%x, dimensaoMaximaParque:%d]", ipcKey, dimensaoMaximaParque);

    *pshmId = shmget(ipcKey, dimensaoMaximaParque * sizeof(Estacionamento), NO_FLAGS);
    if(*pshmId != -1){
        *plugaresEstacionamento = shmat(*pshmId, NULL, 0);
        if(*plugaresEstacionamento == (Estacionamento *) -1){
            so_error("S1.5", "Erro ao anexar a Shared Memory");
            exit(1);
        }
        so_success("S1.5", "Base de Dados criada");
    }
    else{
        *pshmId = shmget(ipcKey, dimensaoMaximaParque * sizeof(Estacionamento), ACCESS_PERMS | IPC_CREAT);
        if(*pshmId == -1){
            so_error("S1.5", "Erro ao criar a Shared Memory");
            exit(1);
        }
        *plugaresEstacionamento = shmat(*pshmId, NULL, 0);
        if(*plugaresEstacionamento == (Estacionamento *) -1){
            so_error("S1.5", "Erro ao anexar a Shared Memory");
            exit(1);
        }
        for(int i = 0; i < dimensaoMaximaParque; i++){
            (*plugaresEstacionamento)[i].pidCliente = DISPONIVEL;
        }
        so_success("S1.5", "Base de Dados criada");  
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *pshmId:%d, *plugaresEstacionamento:%p]", *pshmId, *plugaresEstacionamento);
}

/**
 * @brief s2_MainServidor Ler a descrição da tarefa S2 no enunciado.
 *        OS ALUNOS NÃO DEVERÃO ALTERAR ESTA FUNÇÃO
 */
void s2_MainServidor() {
    so_debug("<");

    while (TRUE) {
        s2_1_LePedidoCliente(msgId, &clientRequest);
        s2_2_CriaServidorDedicado(&nrServidoresDedicados);
    }

    so_debug(">");
}

/**
 * @brief s2_1_LePedidoCliente Ler a descrição da tarefa S2.1 no enunciado.
 * @param msgId (I) identificador aberto de IPC
 * @param pclientRequest (O) pedido recebido, enviado por um Cliente
 */
void s2_1_LePedidoCliente(int msgId, MsgContent *pclientRequest) {
    so_debug("< [@param msgId:%d]", msgId);

    if(msgrcv(msgId, &(*pclientRequest), sizeof(pclientRequest->msgData), MSGTYPE_LOGIN, 0) == -1){
        so_error("S2.1", "Erro ao ler a mensagem");
        s4_EncerraServidor();
    }
    so_success("S2.1", "%s %d", pclientRequest->msgData.est.viatura.matricula, pclientRequest->msgData.est.pidCliente);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    //sleep(10);  // TEMPORÁRIO, os alunos deverão comentar este statement apenas
                // depois de terem a certeza que não terão uma espera ativa

    so_debug("> [@return *pclientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", pclientRequest->msgType, pclientRequest->msgData.status, pclientRequest->msgData.est.viatura.matricula, pclientRequest->msgData.est.viatura.pais, pclientRequest->msgData.est.viatura.categoria, pclientRequest->msgData.est.viatura.nomeCondutor, pclientRequest->msgData.est.pidCliente, pclientRequest->msgData.est.pidServidorDedicado, pclientRequest->msgData.infoTarifa);
}

/**
 * @brief s2_2_CriaServidorDedicado Ler a descrição da tarefa S2.2 no enunciado
 * @param pnrServidoresDedicados (O) número de Servidores Dedicados que foram criados até então
 */
void s2_2_CriaServidorDedicado(int *pnrServidoresDedicados) {
    so_debug("<");

    int pid = fork();
    if(pid == -1){
        so_error("S2.2", "Erro ao criar SD");
        s4_EncerraServidor();
    }
    else if(pid == 0){
        so_success("S2.2", "SD: Nasci com PID %d", getpid());
        sd7_MainServidorDedicado();
    }
    else if(pid > 0){
        *pnrServidoresDedicados += 1;
        so_success("S2.2", "Servidor: Iniciei SD %d", pid);
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *pnrServidoresDedicados:%d", *pnrServidoresDedicados);
}

/**
 * @brief s3_TrataCtrlC Ler a descrição da tarefa S3 no enunciado
 * @param sinalRecebido (I) número do sinal que é recebido por esta função (enviado pelo SO)
 */
void s3_TrataCtrlC(int sinalRecebido) {
    so_debug("< [@param sinalRecebido:%d]", sinalRecebido);

    so_success("S3", "Servidor: Start Shutdown");
    s4_EncerraServidor();
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief s4_EncerraServidor Ler a descrição da tarefa S4 no enunciado
 *        OS ALUNOS NÃO DEVERÃO ALTERAR ESTA FUNÇÃO
 */
void s4_EncerraServidor() {
    so_debug("<");

    s4_1_TerminaServidoresDedicados(lugaresEstacionamento, dimensaoMaximaParque);
    s4_2_AguardaFimServidoresDedicados(nrServidoresDedicados);
    s4_3_ApagaElementosIPCeTermina(shmId, semId, msgId);

    so_debug(">");
}

/**
 * @brief s4_1_TerminaServidoresDedicados Ler a descrição da tarefa S4.1 no enunciado
 * @param lugaresEstacionamento (I) array de lugares de estacionamento que irá servir de BD
 * @param dimensaoMaximaParque (I) número máximo de lugares do parque, especificado pelo utilizador
 */
void s4_1_TerminaServidoresDedicados(Estacionamento *lugaresEstacionamento, int dimensaoMaximaParque) {
    so_debug("< [@param lugaresEstacionamento:%p, dimensaoMaximaParque:%d]", lugaresEstacionamento, dimensaoMaximaParque);

    struct sembuf bdDown = {SEM_MUTEX_BD, SEM_DOWN, NO_FLAGS};
    struct sembuf bdUp = {SEM_MUTEX_BD, SEM_UP, NO_FLAGS};
    
    if(semop(semId, &bdDown, 1) == -1){
        so_error("S4.1", "Erro ao decrementar semáforo SEM_MUTEX_BD");
        exit(1);
    }

    if(shmId != -1){
        int pidSD;
        for (int i = 0; i < dimensaoMaximaParque; i++){
            pidSD = lugaresEstacionamento[i].pidServidorDedicado;
            if(kill(pidSD, SIGUSR2) == -1){
                so_error("S4.1", "Erro ao enviar sinal SIGUSR2 para o SD %d", pidSD);
                if(semop(semId, &bdUp, 1) == -1){
                    so_error("S4.1", "Erro ao incrementar semáforo SEM_MUTEX_BD");
                    exit(1);
                }
                exit(1);
            }
        }
        if(semop(semId, &bdUp, 1) == -1){
            so_error("S4.1", "Erro ao incrementar semáforo SEM_MUTEX_BD");
            exit(1);
        }
        so_success("S4.1", "Sinal SIGUSR2 enviado com sucesso para todos os SD's");
    }
    else{
        so_error("S4.1", "A base de dados não existe");
        if(semop(semId, &bdUp, 1) == -1){
            so_error("S4.1", "Erro ao incrementar semáforo SEM_MUTEX_BD");
            exit(1);
        }
        exit(1);
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief s4_2_AguardaFimServidoresDedicados Ler a descrição da tarefa S4.2 no enunciado
 * @param nrServidoresDedicados (I) número de Servidores Dedicados que foram criados até então
 */
void s4_2_AguardaFimServidoresDedicados(int nrServidoresDedicados) {
    so_debug("< [@param nrServidoresDedicados:%d]", nrServidoresDedicados);

    struct sembuf ops = {SEM_SRV_DEDICADOS, -nrServidoresDedicados, NO_FLAGS};

    if(semop(semId, &ops, 1) == -1){
        so_error("S4.2", "Erro ao decrementar semáforo");
    }
    so_success("S4.2", "Todos os SD's terminaram");

    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief s4_3_ApagaElementosIPCeTermina Ler a descrição da tarefa S4.2 no enunciado
 * @param shmId (I) identificador aberto de IPC
 * @param semId (I) identificador aberto de IPC
 * @param msgId (I) identificador aberto de IPC
 */
void s4_3_ApagaElementosIPCeTermina(int shmId, int semId, int msgId) {
    so_debug("< [@param shmId:%d, semId:%d, msgId:%d]", shmId, semId, msgId);

    semctl(semId, 0, IPC_RMID);
    msgctl(msgId, IPC_RMID, NULL);
    shmctl(shmId, IPC_RMID, NULL);
    so_success("S4.3", "Servidor: End Shutdown");
    exit(0);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief s5_TrataTerminouServidorDedicado Ler a descrição da tarefa S5 no enunciado
 * @param sinalRecebido (I) número do sinal que é recebido por esta função (enviado pelo SO)
 */
void s5_TrataTerminouServidorDedicado(int sinalRecebido) {
    so_debug("< [@param sinalRecebido:%d]", sinalRecebido);

    int status;
    pid_t resultado;
    resultado = wait(&status);
    if(resultado > 0){
        nrServidoresDedicados -= 1;
        so_success("S5", "Servidor: Confirmo que terminou o SD %d", resultado);
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return nrServidoresDedicados:%d", nrServidoresDedicados);
}

/**
 * @brief sd7_ServidorDedicado Ler a descrição da tarefa SD7 no enunciado
 *        OS ALUNOS NÃO DEVERÃO ALTERAR ESTA FUNÇÃO.
 */
void sd7_MainServidorDedicado() {
    so_debug("<");

    // sd7_IniciaServidorDedicado:
    sd7_1_ArmaSinaisServidorDedicado();
    sd7_2_ValidaPidCliente(clientRequest);
    sd7_3_GetShmFACE(KEY_FACE, &shmIdFACE);
    sd7_4_GetSemFACE(KEY_FACE, &semIdFACE);
    sd7_5_ProcuraLugarDisponivelBD(semId, clientRequest, lugaresEstacionamento, dimensaoMaximaParque, &indexClienteBD);

    // sd8_ValidaPedidoCliente:
    sd8_1_ValidaMatricula(clientRequest);
    sd8_2_ValidaPais(clientRequest);
    sd8_3_ValidaCategoria(clientRequest);
    sd8_4_ValidaNomeCondutor(clientRequest);

    // sd9_EntradaCliente:
    sd9_1_AdormeceTempoRandom();
    sd9_2_EnviaSucessoAoCliente(msgId, clientRequest);
    sd9_3_EscreveLogEntradaViatura(FILE_LOGFILE, clientRequest, &posicaoLogfile, &logItem);

    // sd10_AcompanhaCliente:
    sd10_1_AguardaCheckout(msgId);
    sd10_2_EscreveLogSaidaViatura(FILE_LOGFILE, posicaoLogfile, logItem);

    sd11_EncerraServidorDedicado();

    so_error("Servidor Dedicado", "O programa nunca deveria ter chegado a este ponto!");
    so_debug(">");
}

/**
 * @brief sd7_1_ArmaSinaisServidorDedicado Ler a descrição da tarefa SD7.1 no enunciado
 */
void sd7_1_ArmaSinaisServidorDedicado() {
    so_debug("<");

    if(signal(SIGUSR2, sd12_TrataSigusr2) == SIG_ERR){
        so_error("SD7.1", "Erro no tratamento do sinal SIGUSR2");
        exit(1);
    }
    if(signal(SIGALRM, sd10_1_1_TrataAlarme) == SIG_ERR){
        so_error("SD7.1", "Erro no tratamento do sinal SIGALRM");
        exit(1);
    }
    if(signal(SIGINT, SIG_IGN) == SIG_ERR){
        so_error("SD7.1", "Erro no tratamento do sinal SIGINT");
        exit(1);
    }
    so_success("SD7.1", "Sinais armados com sucesso");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief sd7_2_ValidaPidCliente Ler a descrição da tarefa SD7.2 no enunciado
 * @param clientRequest (I) pedido recebido, enviado por um Cliente
 */
void sd7_2_ValidaPidCliente(MsgContent clientRequest) {
    so_debug("< [@param clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    if(clientRequest.msgData.est.pidCliente <= 0){
        so_error("SD7.2", "pid do cliente inválido");
        exit(1);
    } else{
        so_success("SD7.2", "pid do cliente válido");
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief sd7_3_GetShmFACE Ler a descrição da tarefa SD7.3 no enunciado
 * @param ipcKeyFace (I) Identificador de IPC a ser definida pela FACE
 * @param pshmIdFACE (O) identificador aberto de IPC da FACE
 */
void sd7_3_GetShmFACE(key_t ipcKeyFace, int *pshmIdFACE) {
    so_debug("< [@param ipcKeyFace:0x0%x]", ipcKeyFace);

    *pshmIdFACE = shmget(ipcKeyFace, 0, 0);
    if(*pshmIdFACE == -1){
        so_error("SD7.3", "Não foi possível obter a shared memory");
        exit(1);
    }
    tarifaAtual = shmat(*pshmIdFACE, NULL, NO_FLAGS);
    if(tarifaAtual == SHMAT_ERROR){
        so_error("SD7.3", "Não foi possível anexar a shared memory");
        exit(1);
    }
    so_success("SD7.3", "Shared Meomry FACE anexada");
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *pshmIdFACE:%d, tarifaAtual:%p]", *pshmIdFACE, tarifaAtual);
}

/**
 * @brief sd7_4_GetSemFACE Ler a descrição da tarefa SD7.4 no enunciado
 * @param ipcKeyFace (I) Identificador de IPC a ser definida pela FACE
 * @param psemIdFACE (O) identificador aberto de IPC da FACE
 */
void sd7_4_GetSemFACE(key_t ipcKeyFace, int *psemIdFACE) {
    so_debug("< [@param ipcKeyFace:0x0%x]", ipcKeyFace);

    *psemIdFACE = semget(ipcKeyFace, 0, 0);
    if(*psemIdFACE != -1){
        so_success("SD7.4", "Conjunto de semáforos FACE anexado");
    }
    else{
        if(errno == EACCES){
            so_error("SD7.4", "Não foi possível obter o conjunto de semáforos, permissões insuficientes");
            exit(1);        }
        else if(errno == ENOENT){
            so_error("SD7.4", "O conjunto de semáforos não existe");
            exit(1);
        }
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [@return *psemIdFACE:%d]", *psemIdFACE);
}

/**
 * @brief sd7_5_ProcuraLugarDisponivelBD Ler a descrição da tarefa SD7.5 no enunciado
 * @param semId (I) identificador aberto de IPC
 * @param clientRequest (I) pedido recebido, enviado por um Cliente
 * @param lugaresEstacionamento (I) array de lugares de estacionamento que irá servir de BD
 * @param dimensaoMaximaParque (I) número máximo de lugares do parque, especificado pelo utilizador
 * @param pindexClienteBD (O) índice do lugar correspondente a este pedido na BD (>= 0), ou -1 se não houve nenhum lugar disponível
 */
void sd7_5_ProcuraLugarDisponivelBD(int semId, MsgContent clientRequest, Estacionamento *lugaresEstacionamento, int dimensaoMaximaParque, int *pindexClienteBD) {
    so_debug("< [@param semId:%d, clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s], lugaresEstacionamento:%p, dimensaoMaximaParque:%d]", semId, clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa, lugaresEstacionamento, dimensaoMaximaParque);

    struct sembuf ops = {SEM_LUGARES_PARQUE, SEM_DOWN, NO_FLAGS};
    struct sembuf ops2 = {SEM_MUTEX_BD, SEM_DOWN, NO_FLAGS};
    struct sembuf ops3 = {SEM_MUTEX_BD, SEM_UP, NO_FLAGS};

    if(semop(semId, &ops, 1) == -1){
        so_error("SD7.5", "Erro ao decrementar semáforo SEM_LUGARES_PARQUE");
        /*if(semop(semId, &ops4, 1) == -1){
            so_error("SD7.5", "Erro ao incrementar semáforo SEM_SRV_DEDICADOS");
            exit(1);
        }*/
        exit(1);
    }

    if(semop(semId, &ops2, 1) == -1){
        so_error("SD7.5", "Erro ao decrementar semáforo SEM_MUTEX_BD");
        /*if(semop(semId, &ops4, 1) == -1){
            so_error("SD7.5", "Erro ao incrementar semáforo SEM_SRV_DEDICADOS");
            exit(1);
        }*/
        exit(1);
    }

    for(int i = 0; i < dimensaoMaximaParque; i++){
        if(lugaresEstacionamento[i].pidCliente == DISPONIVEL){
            *pindexClienteBD = i;
            lugaresEstacionamento[i] = clientRequest.msgData.est;
            /*if(semop(semId, &ops3, 1) == -1){
                so_error("SD7.5", "Erro ao incrementar semáforo SEM_MUTEX_BD");
                if(semop(semId, &ops4, 1) == -1){
                    so_error("SD7.5", "Erro ao incrementar semáforo SEM_SRV_DEDICADOS");
                    exit(1);
                }
                exit(1);
            }
            if(semop(semId, &ops4, 1) == -1){
                so_error("SD7.5", "Erro ao incrementar semáforo SEM_SRV_DEDICADOS");
                exit(1);
            }*/
            so_success("SD7.5", "Reservei Lugar: %d", *pindexClienteBD);
            break;
        }
    }

    if(semop(semId, &ops3, 1) == -1){
        so_error("SD7.5", "Erro ao incrementar semáforo SEM_MUTEX_BD");
        /*if(semop(semId, &ops4, 1) == -1){
            so_error("SD7.5", "Erro ao incrementar semáforo SEM_SRV_DEDICADOS");
            exit(1);
        }*/
        exit(1);
    }

    /*if(semop(semId, &ops4, 1) == -1){
        so_error("SD7.5", "Erro ao incrementar semáforo SEM_SRV_DEDICADOS");
        exit(1);
    }*/
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [*pindexClienteBD:%d]", *pindexClienteBD);
}

/**
 * @brief  sd8_1_ValidaMatricula Ler a descrição da tarefa SD8.1 no enunciado
 * @param  clientRequest (I) pedido recebido, enviado por um Cliente
 */
void sd8_1_ValidaMatricula(MsgContent clientRequest) {
    so_debug("< [@param clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    char *matr = clientRequest.msgData.est.viatura.matricula;
    int matrLen = strlen(matr) - 1;
    for(int i = 0; i < matrLen; i++){
        if((matr[i] >= 'A' && matr[i] <= 'Z') || (matr[i] >= '0' && matr[i] <= '9')){
            so_success("SD8.1", "Matrícula Válida");
        } else {
            so_error("SD8.1", "Matrícula Inválida");
            sd11_EncerraServidorDedicado();
        }
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  sd8_2_ValidaPais Ler a descrição da tarefa SD8.2 no enunciado
 * @param  clientRequest (I) pedido recebido, enviado por um Cliente
 */
void sd8_2_ValidaPais(MsgContent clientRequest) {
    so_debug("< [@param clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    char *pais = clientRequest.msgData.est.viatura.pais;
    int paisLen = strlen(pais);
    if(paisLen != 2){
        so_error("SD8.2", "Código País Inválido");
        sd11_EncerraServidorDedicado();
    } 
    for(int i = 0; i < paisLen; i++){
        if((pais[i] >= 'A') && (pais[i] <= 'Z')){
            so_success("SD8.2", "Código País Válido");
        } else {
            so_error("SD8.2", "Código País Inválido");
            sd11_EncerraServidorDedicado();
        }
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  sd8_3_ValidaCategoria Ler a descrição da tarefa SD8.3 no enunciado
 * @param  clientRequest (I) pedido recebido, enviado por um Cliente
 */
void sd8_3_ValidaCategoria(MsgContent clientRequest) {
    so_debug("< [@param clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    char categ = clientRequest.msgData.est.viatura.categoria;
    if((categ == 'P') || (categ == 'L') || (categ == 'M')){
        so_success("SD8.3", "Categoria da Viatura Válida");
    } else {
        so_error("SD8.3", "Categoria da Viatura Inválida");
        sd11_EncerraServidorDedicado();
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  sd8_4_ValidaNomeCondutor Ler a descrição da tarefa SD8.4 no enunciado
 * @param  clientRequest (I) pedido recebido, enviado por um Cliente
 */
void sd8_4_ValidaNomeCondutor(MsgContent clientRequest) {
    so_debug("< [@param clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    char *nomeCon = clientRequest.msgData.est.viatura.nomeCondutor;
    char *buffer = malloc(sizeof(char) * 151);
    FILE *passwd = fopen(FILE_USERS, "r");
    if(passwd == NULL){
        so_error("SD8.4", "Erro ao abrir o ficheiro _etc_passwd");
        free(buffer);
        sd11_EncerraServidorDedicado();
    }
    int a = 0;
    while(fgets(buffer, 150, passwd) != NULL){
        if(strstr(buffer, nomeCon)){
            so_success("SD8.4", "Utilizador Válido");
            a = 1;
            break;
        }
    }
    if(!a){
        so_error("SD8.4", "Utilizador Inválido");
        free(buffer);
        fclose(passwd);
        sd11_EncerraServidorDedicado();
    }
    free(buffer);
    fclose(passwd);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief sd9_1_AdormeceTempoRandom Ler a descrição da tarefa SD9.1 no enunciado
 */
void sd9_1_AdormeceTempoRandom() {
    so_debug("<");

    int a = so_random_between_values(1, MAX_ESPERA);
    so_success("SD9.1", "%d", a);
    sleep(a);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief sd9_2_EnviaSucessoAoCliente Ler a descrição da tarefa SD9.2 no enunciado
 * @param msgId (I) identificador aberto de IPC
 * @param clientRequest (I) pedido recebido, enviado por um Cliente
 */
void sd9_2_EnviaSucessoAoCliente(int msgId, MsgContent clientRequest) {
    so_debug("< [@param msgId:%d, clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s], indexClienteBD:%d]", msgId, clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa, indexClienteBD);

    clientRequest.msgData.status = CLIENT_ACCEPTED;
    if(msgsnd(msgId, &clientRequest, sizeof(clientRequest.msgData), 0) == -1){
        so_error("SD9.2", "Não foi possível enviar a mensagem ao Cliente");
        sd11_EncerraServidorDedicado();
    }
    so_success("SD9.2", "SD: Confirmei Cliente Lugar %d", indexClienteBD);
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief sd9_3_EscreveLogEntradaViatura Ler a descrição da tarefa SD9.3 no enunciado
 * @param logFilename (I) O nome do ficheiro de Logfile (i.e., FILE_LOGFILE)
 * @param clientRequest (I) pedido recebido, enviado por um Cliente
 * @param pposicaoLogfile (O) posição do ficheiro Logfile mesmo antes de inserir o log desta viatura
 * @param plogItem (O) registo de Log para esta viatura
 */
void sd9_3_EscreveLogEntradaViatura(char *logFilename, MsgContent clientRequest, long *pposicaoLogfile, LogItem *plogItem) {
    so_debug("< [@param logFilename:%s, clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", logFilename, clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    /*struct sembuf lfDown = {SEM_MUTEX_LOGFILE, SEM_DOWN, NO_FLAGS};
    struct sembuf lfUp = {SEM_MUTEX_LOGFILE, SEM_UP, NO_FLAGS};*/
    
    /*if(semop(semId, &lfDown, 1) == -1){
        so_error("SD9.3", "Erro ao decrementar semáforo de LOGFILE");
        sd11_EncerraServidorDedicado();
    }*/
    FILE *estacionamentos = fopen(logFilename, "ab");
    if(estacionamentos == NULL){
        so_error("SD9.3", "Não foi possível abrir o ficheiro");
        /*if(semop(semId, &lfUp, 1) == -1){
            so_error("SD9.3", "Erro ao incrementar semáforo de LOGFILE");
            sd11_EncerraServidorDedicado();
        }*/
        sd11_EncerraServidorDedicado();
    }
    *pposicaoLogfile = ftell(estacionamentos);
    if(*pposicaoLogfile == -1L){
        so_error("SD9.3", "Erro ao obter a posição do arquivo");
        fclose(estacionamentos);
        /*if(semop(semId, &lfUp, 1) == -1){
            so_error("SD9.3", "Erro ao incrementar semáforo de LOGFILE");
            sd11_EncerraServidorDedicado();
        }*/
        sd11_EncerraServidorDedicado();
    }
    plogItem->viatura = clientRequest.msgData.est.viatura;
    time_t time1 = time(NULL);
    struct tm *time2 = localtime(&time1);
    char *timeFormated;
    timeFormated = malloc(sizeof(char) * 17);
    strftime(timeFormated, 17, "%Y-%m-%dT%Hh%M", time2);
    strcpy(plogItem->dataEntrada, timeFormated);
    size_t num = fwrite(plogItem, sizeof(LogItem), 1, estacionamentos);
    if(num != 1){
        free(timeFormated);
        so_error("SD9.3", "Erro ao escrever no ficheiro");
        fclose(estacionamentos);
        /*if(semop(semId, &lfUp, 1) == -1){
            so_error("SD9.3", "Erro ao incrementar semáforo de LOGFILE");
            sd11_EncerraServidorDedicado();
        }*/
        sd11_EncerraServidorDedicado();
    }
    else{
        fclose(estacionamentos);
        so_success("SD9.3", "SD: Guardei log na posição %ld: Entrada Cliente %s em %s", *pposicaoLogfile, clientRequest.msgData.est.viatura.matricula, timeFormated);
        free(timeFormated);
        /*if(semop(semId, &lfUp, 1) == -1){
            so_error("SD9.3", "Erro ao incrementar semáforo de LOGFILE");
            sd11_EncerraServidorDedicado();
        }*/
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug("> [*pposicaoLogfile:%ld, *plogItem:[%s:%s:%c:%s:%s:%s]]", *pposicaoLogfile, plogItem->viatura.matricula, plogItem->viatura.pais, plogItem->viatura.categoria, plogItem->viatura.nomeCondutor, plogItem->dataEntrada, plogItem->dataSaida);
}

/**
 * @brief  sd10_1_AguardaCheckout Ler a descrição da tarefa SD10.1 no enunciado
 * @param msgId (I) identificador aberto de IPC
 */
void sd10_1_AguardaCheckout(int msgId) {
    so_debug("< [@param msgId:%d]", msgId);

    MsgContent msg;
    alarm(60);
    int checkoutverificado = 0;
    while(!checkoutverificado){
        if(msgrcv(msgId, &msg, sizeof(msg.msgData), getpid(), 0) == -1){
            if(errno == EINTR){
                continue;
            }
            so_error("SD10.1", "Não foi possível receber a mensagem do Cliente");
            sd11_EncerraServidorDedicado();
        }
        if(msg.msgData.status == TERMINA_ESTACIONAMENTO){
            clientRequest.msgData = msg.msgData;
            so_success("SD10.1", "SD: A viatura %s deseja sair do parque", clientRequest.msgData.est.viatura.matricula);
            checkoutverificado = 1;
        }
    }
    
    alarm(0);
    
    /*MsgContent msgsec;
    msgsec.msgType = 129837;
    msgsec.msgData.status = 5;
    if(msgsnd(msgId, &msgsec, sizeof(msgsec.msgData), 0) == -1){
        so_error("SD10.1", "Erro ao enviar mensagem");
        sd11_EncerraServidorDedicado();
    }
    alarm(0);
    so_success("SD10.1", "SD: A viatura %s deseja sair do parque", msg.msgData.est.viatura.matricula);*/
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  sd10_1_1_TrataAlarme Ler a descrição da tarefa SD10.1.1 no enunciado
 * @param  sinalRecebido (I) número do sinal que é recebido por esta função (enviado pelo SO)
 */
void sd10_1_1_TrataAlarme(int sinalRecebido) {
    so_debug("< [@param sinalRecebido:%d]", sinalRecebido);

    alarm(60);
    struct sembuf faceDown = {SEM_MUTEX_FACE, SEM_DOWN, NO_FLAGS};
    struct sembuf faceUp = {SEM_MUTEX_FACE, SEM_UP, NO_FLAGS};

    //MsgContent msg;
    MsgContent msgSend;
    /*if(msgrcv(msgId, &msg, sizeof(msg.msgData), 129837, IPC_NOWAIT) == -1){
        so_error("SD10.1.1", "Não foi possível receber a mensagem");
        sd11_EncerraServidorDedicado();
    }*/

    if(semop(semIdFACE, &faceDown, 1) == -1){
        so_error("SD10.1.1", "Não foi possível decrementar o semáforo SEM_MUTEX_FACE");
        sd11_EncerraServidorDedicado();
    }
    msgSend = clientRequest;
    msgSend.msgType = clientRequest.msgData.est.pidCliente;
    msgSend.msgData.status = INFO_TARIFA;
    time_t time1 = time(NULL);
    struct tm *time2 = localtime(&time1);
    char *timeFormated;
    timeFormated = malloc(sizeof(char) * 30);
    strftime(timeFormated, 17, "%Y-%m-%dT%Hh%M", time2);
    char *tarifa = " Tarifa atual:";
    strcat(timeFormated, tarifa);
    sprintf(msgSend.msgData.infoTarifa, "%s%d", timeFormated, *tarifaAtual);
    if(msgsnd(msgId, &msgSend, sizeof(msgSend.msgData), 0) == -1){
        so_error("SD10.1.1", "Não foi possível enviar a mensagem ao cliente");
        free(timeFormated);
        if(semop(semIdFACE, &faceUp, 1) == -1){
            so_error("SD10.1.1", "Não foi possível incrementar o semáforo SEM_MUTEX_FACE");
            sd11_EncerraServidorDedicado();
        }
        sd11_EncerraServidorDedicado();
    }
    so_success("SD10.1.1", "Info Tarifa");
    free(timeFormated);
    if(semop(semIdFACE, &faceUp, 1) == -1){
        so_error("SD10.1.1", "Não foi possível incrementar o semáforo SEM_MUTEX_FACE");
        sd11_EncerraServidorDedicado();
    }
        
    
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  sd10_2_EscreveLogSaidaViatura Ler a descrição da tarefa SD10.2 no enunciado
 * @param  logFilename (I) O nome do ficheiro de Logfile (i.e., FILE_LOGFILE)
 * @param  posicaoLogfile (I) posição do ficheiro Logfile mesmo antes de inserir o log desta viatura
 * @param  logItem (I) registo de Log para esta viatura
 */
void sd10_2_EscreveLogSaidaViatura(char *logFilename, long posicaoLogfile, LogItem logItem) {
    so_debug("< [@param logFilename:%s, posicaoLogfile:%ld, logItem:[%s:%s:%c:%s:%s:%s]]", logFilename, posicaoLogfile, logItem.viatura.matricula, logItem.viatura.pais, logItem.viatura.categoria, logItem.viatura.nomeCondutor, logItem.dataEntrada, logItem.dataSaida);

    /*struct sembuf lfDown = {SEM_MUTEX_LOGFILE, SEM_DOWN, NO_FLAGS};
    struct sembuf lfUp = {SEM_MUTEX_LOGFILE, SEM_UP, NO_FLAGS};

    if(semop(semId, &lfDown, 1) == -1){
        so_error("SD10.2", "Erro ao decrementar semáforo de LOGFILE");
        sd11_EncerraServidorDedicado();
    }*/
    FILE *estacionamentos = fopen(logFilename, "rb+");
    if(estacionamentos == NULL){
        so_error("SD10.2", "Não foi possível abrir o ficheiro");
        sd11_EncerraServidorDedicado();
    }
    if(fseek(estacionamentos, posicaoLogfile, SEEK_SET) != 0) {
        so_error("SD10.2", "Erro ao posicionar cursor");
        fclose(estacionamentos);
        sd11_EncerraServidorDedicado();
    }
    LogItem *plogItem = &logItem;
    time_t time1 = time(NULL);
    struct tm *time2 = localtime(&time1);
    char *timeFormated;
    timeFormated = malloc(sizeof(char) * 17);
    strftime(timeFormated, 17, "%Y-%m-%dT%Hh%M", time2);
    strcpy(plogItem->dataSaida, timeFormated);
    size_t num = fwrite(plogItem, sizeof(LogItem), 1, estacionamentos);
    /*if(semop(semId, &lfUp, 1) == -1){
        so_error("SD10.2", "Erro ao incrementar semáforo de LOGFILE");
        sd11_EncerraServidorDedicado();
    }*/
    if(num != 1){
        free(timeFormated);
        so_error("SD10.2", "Erro ao escrever no ficheiro");
        fclose(estacionamentos);
        sd11_EncerraServidorDedicado();
    }
    else{
        fclose(estacionamentos);
        so_success("SD10.2", "SD: Atualizei log na posição %ld: Saída Cliente %s em %s", posicaoLogfile, logItem.viatura.matricula, timeFormated);
        free(timeFormated);
        sd11_EncerraServidorDedicado();
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  sd11_EncerraServidorDedicado Ler a descrição da tarefa SD11 no enunciado
 *         OS ALUNOS NÃO DEVERÃO ALTERAR ESTA FUNÇÃO.
 */
void sd11_EncerraServidorDedicado() {
    so_debug("<");

    sd11_1_LibertaLugarViatura(semId, lugaresEstacionamento, indexClienteBD);
    sd11_2_EnviaTerminarAoClienteETermina(msgId, clientRequest);

    so_debug(">");
}

/**
 * @brief sd11_1_LibertaLugarViatura Ler a descrição da tarefa SD11.1 no enunciado
 * @param semId (I) identificador aberto de IPC
 * @param lugaresEstacionamento (I) array de lugares de estacionamento que irá servir de BD
 * @param indexClienteBD (I) índice do lugar correspondente a este pedido na BD (>= 0), ou -1 se não houve nenhum lugar disponível
 */
void sd11_1_LibertaLugarViatura(int semId, Estacionamento *lugaresEstacionamento, int indexClienteBD) {
    so_debug("< [@param semId:%d, lugaresEstacionamento:%p, indexClienteBD:%d]", semId, lugaresEstacionamento, indexClienteBD);

    if(indexClienteBD >= 0 && indexClienteBD < dimensaoMaximaParque){
        struct sembuf ops = {SEM_MUTEX_BD, SEM_DOWN, NO_FLAGS};
        struct sembuf ops2 = {SEM_LUGARES_PARQUE, SEM_UP, NO_FLAGS};
        struct sembuf ops4 = {SEM_MUTEX_BD, SEM_UP, NO_FLAGS};

        if(semop(semId, &ops, 1) == -1){
            so_error("SD11.1", "Não foi possível decrementar o semáforo SEM_MUTEX_BD");
            /*if(semop(semId, ops3, 1) == -1){
                so_error("S4.2", "Erro ao incrementar semáforo");
                exit(1);
            }*/
            exit(1);
        }
        
        if(lugaresEstacionamento[indexClienteBD].pidCliente != DISPONIVEL){
            lugaresEstacionamento[indexClienteBD].pidCliente = DISPONIVEL;
        
            if(semop(semId, &ops2, 1) == -1){
                so_error("SD11.1", "Não foi possível incrementar o semáforo SEM_LUGARES_PARQUE");
                /*if(semop(semId, ops3, 1) == -1){
                    so_error("S4.2", "Erro ao incrementar semáforo");
                    exit(1);
                }*/
                exit(1);
            }
        }
        if(semop(semId, &ops4, 1) == -1){
            so_error("SD11.1", "Não foi possível INcrementar o semáforo SEM_MUTEX_BD");
            /*if(semop(semId, ops3, 1) == -1){
                so_error("S4.2", "Erro ao incrementar semáforo");
                exit(1);
            }*/
            exit(1);
        }
        /*if(semop(semId, ops3, 1) == -1){
            so_error("S4.2", "Erro ao incrementar semáforo");
            exit(1);
        }*/
        so_success("SD11.1", "SD: Libertei Lugar: %d", indexClienteBD);
    }
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief sd11_2_EnviaTerminarAoClienteETermina Ler a descrição da tarefa SD11.2 no enunciado
 * @param msgId (I) identificador aberto de IPC
 * @param clientRequest (I) pedido recebido, enviado por um Cliente
 */
void sd11_2_EnviaTerminarAoClienteETermina(int msgId, MsgContent clientRequest) {
    so_debug("< [@param msgId:%d, clientRequest:[%ld:%d:%s:%s:%c:%s:%d:%d:%s]]", msgId, clientRequest.msgType, clientRequest.msgData.status, clientRequest.msgData.est.viatura.matricula, clientRequest.msgData.est.viatura.pais, clientRequest.msgData.est.viatura.categoria, clientRequest.msgData.est.viatura.nomeCondutor, clientRequest.msgData.est.pidCliente, clientRequest.msgData.est.pidServidorDedicado, clientRequest.msgData.infoTarifa);

    clientRequest.msgData.status = ESTACIONAMENTO_TERMINADO;
    if(msgsnd(msgId, &clientRequest, sizeof(clientRequest.msgData), 0) == -1){
        so_error("SD11.2", "Não foi possível enviar a mensagem ao cliente");
        exit(1);
    }
    else{
        so_success("SD11.2", "SD: Shutdown");
        exit(0);
    }
    
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}

/**
 * @brief  sd12_TrataSigusr2    Ler a descrição da tarefa SD12 no enunciado
 * @param  sinalRecebido (I) número do sinal que é recebido por esta função (enviado pelo SO)
 */
void sd12_TrataSigusr2(int sinalRecebido) {
    so_debug("< [@param sinalRecebido:%d]", sinalRecebido);

    struct sembuf sdUP = {SEM_SRV_DEDICADOS, SEM_UP, NO_FLAGS};
    so_success("SD12", "SD: Recebi pedido do Servidor para terminar");
    if(semop(semId, &sdUP, 1) == -1){
        so_error("SD12", "Erro ao incrementar semáforo SEM_SRV_DEDICADOS");
        exit(1);
    }
    sd11_EncerraServidorDedicado(); 
    // Substituir este comentário pelo código da função a ser implementado pelo aluno

    so_debug(">");
}