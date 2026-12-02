#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

#define MAX_CONTROL_MESSAGE_SIZE 512

/*
    @brief  Funzione che chiama la recv() dal Client affinche' non ha ricevuto il termine del messaggio

*/
ssize_t recv_all(int sd, char *buf, size_t len){
    ssize_t recvd = 0;
    while(recvd < len){
        ssize_t iterRecv = recv(sd, buf+recvd, len-recvd, 0);

        if(iterRecv == 0){
            return 0;
        }
        if(iterRecv == -1){
            return -1;
        }
        
        // i'm assuming that the messaggi di controllo end with the '\n' character and not anything else
        if(buf[recvd-1] == '\n'){
            return recvd;
        }
    }
}

int main(int argc, char *argv[]){

    // check parameters
    if(argc != 1){
       printf("Incorrect coordinator call.\n");
       exit(-1); 
    }

    // Blocking TCP socket, need to motivate it
    int sd = socket(AF_INET, SOCK_STREAM, 0);

    uint16_t port= atoi(argv[1]);
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if(bind(sd, (struct sockaddr *) &addr, sizeof(addr)) == -1){
        perror("Bind non riuscito: ");
        exit(-1);
    }

    // massimo accodamento di 5 richieste di connessione Client
    if(listen(sd, 5) == -1){
        perror("Errore nella listen: ");
        exit(-1);
    }

    while(true){
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);

        int newSocket = accept(sd, (struct sockaddr *) &clientAddr, &clientLen);

        if(newSocket == -1){
            perror("Errore nella accept: ");
            exit(-1);
        }

        int pid = fork();

        // processo figlio gestisce le richieste 
        if(pid == 0){
                // ricezione messaggio di controllo
                char buf[MAX_CONTROL_MESSAGE_SIZE];
                int ritorno_lettura = recv_all(newSocket, buf, MAX_CONTROL_MESSAGE_SIZE);

                // if we didn't read anything
                if(ritorno_lettura == 0){
                    printf("Lettura di un messaggio di controllo vuoto\n");
                    exit(-1);
                }

                if(ritorno_lettura == -1){
                    perror("Errore nella ricezione del messaggio di controllo: ");
                    exit(-1);
                }

                // now I need to find the '\n' character
                                

                
        }

    }


}