NetBoX - Aplicacao User | Redes de Computadores 2026/2027 | Grupo 35
André Sá (109904), João Varanda (114010)

COMPILACAO E EXECUCAO
    make                          compila o executavel user no diretorio atual
    ./user -m peerport [-n DSIP] [-p DSport]
    make run PEERPORT=58000 DSIP=193.136.138.142
    make test                     testes unitarios (pasta tests/)
    make clean

Sem -n, o DS usado e 192.168.1.1 (endereco dentro do LT5). Fora do LT5
usar -n 193.136.138.142.

FICHEIROS
- client_main.c  arranque, sinais e abertura dos sockets
- parser.c       argumentos e ciclo select() entre o terminal e o socket de peers
- commands.c     comandos do utilizador e mensagens apresentadas
- ds_client.c    pedidos ao DS (UDP e TCP) e cliente GET
- peer_server.c  resposta a pedidos GET de outros peers
- net.c          funcoes de sockets UDP/TCP
- validation.c   validacao dos parametros
- protocol.h, messages.h  mensagens do protocolo e textos apresentados

DECISOES DE IMPLEMENTACAO
- Pedidos UDP: timeout de 5 s, reenviados ate 3 vezes; respostas atrasadas
  de pedidos anteriores sao descartadas.
- Ligacoes TCP (DS e peers) com timeout de 5 s em connect, leitura e escrita.
- get: percorre os peers disponiveis devolvidos pelo versions (ignorando o
  proprio utilizador) e, se um falhar, tenta o seguinte. O ficheiro e escrito
  em filename.part e so e renomeado quando chega completo.
- Servidor de peers: cada transferencia e servida por um processo filho
  (fork), para o terminal continuar a responder. SIGCHLD e ignorado (sem
  processos zombie) e SIGPIPE tambem (um peer que fecha a ligacao nao termina
  a aplicacao).
