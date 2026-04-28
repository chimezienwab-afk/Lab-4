#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <unistd.h>
#include <signal.h>
#include "list.h" 

#define PORT 9001 
#define ACK "ACK "

// Global variables for signal handler access
list_t *mylist = NULL;
int servSockD = -1;
int clientSocket = -1;

void sigint_handler(int sig) {
    printf("\nGracefully terminating server...\n");
    if (mylist != NULL) {
        list_free(mylist);
    }
    if (clientSocket != -1) close(clientSocket);
    if (servSockD != -1) close(servSockD);
    exit(0);
}

int main(int argc, char const* argv[]) { 
    signal(SIGINT, sigint_handler);

    int n, val, idx;
    
    servSockD = socket(AF_INET, SOCK_STREAM, 0); 
    if (servSockD < 0) {
        perror("Socket creation failed");
        exit(1);
    }
  
    char buf[1024];
    char sbuf[1024];
    char* token;

    struct sockaddr_in servAddr; 
    servAddr.sin_family = AF_INET; 
    servAddr.sin_port = htons(PORT); 
    servAddr.sin_addr.s_addr = INADDR_ANY; 
  
    // Added Error checking on bind per grader notes
    if (bind(servSockD, (struct sockaddr*)&servAddr, sizeof(servAddr)) < 0) {
        perror("Bind failed");
        exit(1);
    }
  
    // Added Error checking on listen
    if (listen(servSockD, 1) < 0) {
        perror("Listen failed");
        exit(1);
    }
  
    // Added Error checking on accept
    clientSocket = accept(servSockD, NULL, NULL); 
    if (clientSocket < 0) {
        perror("Accept failed");
        exit(1);
    }

    mylist = list_alloc();

    while(1){
        n = recv(clientSocket, buf, sizeof(buf), 0);
        
        if (n <= 0) {
            // Added list_free per grader note on recv failing
            list_free(mylist);
            mylist = NULL;
            break; 
        }
        
        buf[n] = '\0';
        buf[strcspn(buf, "\r\n")] = 0; 

        if(strlen(buf) > 0){
            token = strtok(buf, " ");
    
            if(strcmp(token,"exit") == 0){
                  list_free(mylist);
                  close(clientSocket);
                  close(servSockD);
                  exit(1);
            }
            else if(strcmp(token,"get_length") == 0){
                  val = list_length(mylist);
                  sprintf(sbuf,"%s%d", "Length = ", val);
            }
            else if(strcmp(token,"add_front") == 0){
                  token = strtok(NULL, " ");  
                  val = atoi(token);
                  list_add_to_front(mylist, val);
                  sprintf(sbuf,"%s%d", ACK, val);
            }
            else if(strcmp(token,"add_back") == 0){
                  token = strtok(NULL, " ");  
                  val = atoi(token);
                  list_add_to_back(mylist, val);
                  sprintf(sbuf,"%s%d", ACK, val);
            }
            else if(strcmp(token,"add_position") == 0){
                  token = strtok(NULL, " ");
                  idx = atoi(token);
                  token = strtok(NULL, " ");
                  val = atoi(token);
                  list_add_at_index(mylist, idx, val);
                  sprintf(sbuf,"%s%d", ACK, val);
            }
            else if(strcmp(token,"remove_front") == 0){
                  val = list_remove_from_front(mylist);
                  sprintf(sbuf,"%s%d", ACK, val);
            }
            else if(strcmp(token,"remove_back") == 0){
                  val = list_remove_from_back(mylist);
                  sprintf(sbuf,"%s%d", ACK, val);
            }
            else if(strcmp(token,"remove_position") == 0){
                  token = strtok(NULL, " ");
                  idx = atoi(token);
                  val = list_remove_at_index(mylist, idx);
                  sprintf(sbuf,"%s%d", ACK, val);
            }
            else if(strcmp(token,"get") == 0){
                  token = strtok(NULL, " ");
                  idx = atoi(token);
                  val = list_get_elem_at(mylist, idx);
                  sprintf(sbuf,"%d", val);
            }
            else if(strcmp(token,"print") == 0){
                  char *listStr = listToString(mylist);
                  sprintf(sbuf, "%s", listStr);
                  free(listStr); // Prevent memory leak from malloc in listToString
            }
            else {
                  sprintf(sbuf, "Invalid Command");
            }

            send(clientSocket, sbuf, strlen(sbuf), 0);
        }
        
        memset(buf, '\0', sizeof(buf));
        memset(sbuf, '\0', sizeof(sbuf));
    }
  
    close(clientSocket);
    close(servSockD);
    return 0; 
}