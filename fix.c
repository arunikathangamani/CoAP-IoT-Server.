#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 5683

int main()
{
    int sockfd;
    char buffer[100];

    struct sockaddr_in client_addr;
    struct sockaddr_in server_addr;

    socklen_t server_len = sizeof(server_addr);

    /* Create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("socket");
        return 1;
    }

    printf("Client socket created successfully\n");

    /* Client address */
    memset(&client_addr, 0, sizeof(client_addr));

    client_addr.sin_family = AF_INET;
    client_addr.sin_port = htons(PORT);
    client_addr.sin_addr.s_addr = INADDR_ANY;

    /* Bind client */
    if (bind(sockfd,
             (struct sockaddr *)&client_addr,
             sizeof(client_addr)) < 0)
    {
        perror("bind");
        close(sockfd);
        return 1;
    }

    printf("Client listening on UDP port %d\n", PORT);

    /* Receive commands */
    while (1)
    {
        memset(buffer, 0, sizeof(buffer));

        int n = recvfrom(sockfd,
                         buffer,
                         sizeof(buffer) - 1,
                         0,
                         (struct sockaddr *)&server_addr,
                         &server_len);

        if (n < 0)
        {
            perror("recvfrom");
            break;
        }

        buffer[n] = '\0';

        printf("\nReceived from server: %s\n", buffer);

        if (strcmp(buffer, "START") == 0)
        {
            printf("START command received\n");

            /*
             * Your actual client functionality
             * can run here.
             */
        }
        else if (strcmp(buffer, "STOP") == 0)
        {
            printf("STOP command received\n");

            /*
             * Stop client operation here.
             */
        }
        else if (strcmp(buffer, "TERMINATE") == 0)
        {
            printf("TERMINATE command received\n");

            break;
        }
        else
        {
            printf("Unknown command\n");
        }
    }

    close(sockfd);

    printf("Client terminated\n");

    return 0;
}
