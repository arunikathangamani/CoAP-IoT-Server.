#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 5683

int main()
{
    int sockfd;
    int choice;

    char client_ip[50];
    char command[20];

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    /* Create UDP socket */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("socket");
        return 1;
    }

    printf("Socket created successfully\n");


    /* Server address */
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;


    /* Bind server */
    if (bind(sockfd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("bind");
        close(sockfd);
        return 1;
    }

    printf("Bind successful\n");


    /* Get client IP */
    printf("Enter client IP address: ");
    scanf("%49s", client_ip);


    /* Client address */
    memset(&client_addr, 0, sizeof(client_addr));

    client_addr.sin_family = AF_INET;
    client_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET,
                  client_ip,
                  &client_addr.sin_addr) <= 0)
    {
        printf("Invalid client IP address\n");
        close(sockfd);
        return 1;
    }


    printf("\nConnected to client: %s\n", client_ip);


    /* Server menu */
    while (1)
    {
        printf("\n========================\n");
        printf("       SERVER MENU\n");
        printf("========================\n");
        printf("1. START\n");
        printf("2. STOP\n");
        printf("3. TERMINATE\n");
        printf("Enter choice: ");

        scanf("%d", &choice);


        memset(command, 0, sizeof(command));


        if (choice == 1)
        {
            strcpy(command, "START");
        }
        else if (choice == 2)
        {
            strcpy(command, "STOP");
        }
        else if (choice == 3)
        {
            strcpy(command, "TERMINATE");
        }
        else
        {
            printf("Invalid choice\n");
            continue;
        }


        /* Send command to client */
        if (sendto(sockfd,
                   command,
                   strlen(command) + 1,
                   0,
                   (struct sockaddr *)&client_addr,
                   sizeof(client_addr)) < 0)
        {
            perror("sendto");
            break;
        }

        printf("Sent: %s\n", command);


        /* Stop server after TERMINATE */
        if (choice == 3)
        {
            printf("Server terminating...\n");
            break;
        }
    }


    close(sockfd);

    return 0;
}
