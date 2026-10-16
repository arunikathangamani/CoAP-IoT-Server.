#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/select.h>
#include <ctype.h>

#define PORT 5683

/* =========================================
   COAP OPTION
   ========================================= */

typedef struct
{
    uint8_t delta : 4;
    uint8_t length : 4;
    char value[15];

} CoAP_Option;


/* =========================================
   COAP MESSAGE
   ========================================= */

typedef struct
{
    uint8_t version : 2;
    uint8_t type : 2;
    uint8_t token_length : 4;

    uint8_t code;

    uint16_t message_id;

    uint8_t token;

    CoAP_Option option[2];

    uint8_t payload_marker;

    uint16_t payload_length;

    uint32_t payload;

} CoAP_Message;


/* =========================================
   DISPLAY
   ========================================= */

void display_screen(int state,
                    int temp_count,
                    int humidity_count,
                    float temperature)
{
    printf("\033[2J");
    printf("\033[H");

    printf("========================================\n");
    printf("          CoAP SERVER - UDP 5683        \n");
    printf("========================================\n");

    if (state == 1)
        printf("SERVER STATUS : STARTED\n");
    else if (state == 0)
        printf("SERVER STATUS : STOPPED\n");
    else
        printf("SERVER STATUS : READY\n");

    printf("----------------------------------------\n");

    printf("Temperature          : %.2f C\n",
           temperature);

    printf("Temperature Requests : %d\n",
           temp_count);

    printf("Humidity Requests    : %d\n",
           humidity_count);

    printf("----------------------------------------\n");

    printf("1. START\n");
    printf("2. STOP\n");
    printf("3. SHUTDOWN\n");

    printf("========================================\n");
    printf("Enter choice: ");

    fflush(stdout);
}


/* =========================================
   MAIN
   ========================================= */

int main(void)
{
    int sockfd;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    socklen_t client_len;

    CoAP_Message request;
    CoAP_Message response;

    int server_state = 2;

    int temp_count = 0;
    int humidity_count = 0;

    float temperature = 30.00f;

    fd_set readfds;

    char input[20];


    /* =========================================
       CREATE UDP SOCKET
       ========================================= */

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    if (sockfd < 0)
    {
        perror("socket");
        return 1;
    }


    /* =========================================
       SERVER ADDRESS
       ========================================= */

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);


    /* =========================================
       BIND
       ========================================= */

    if (bind(sockfd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("bind");
        close(sockfd);
        return 1;
    }


    printf("\n========================================\n");
    printf("       CoAP SERVER STARTED              \n");
    printf("========================================\n");

    printf("Listening on UDP port %d\n", PORT);


    display_screen(server_state,
                   temp_count,
                   humidity_count,
                   temperature);


    /* =========================================
       MAIN LOOP
       ========================================= */

    while (1)
    {
        FD_ZERO(&readfds);

        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(sockfd, &readfds);


        int maxfd;

        if (sockfd > STDIN_FILENO)
            maxfd = sockfd;
        else
            maxfd = STDIN_FILENO;


        if (select(maxfd + 1,
                   &readfds,
                   NULL,
                   NULL,
                   NULL) < 0)
        {
            perror("select");
            break;
        }


        /* =====================================
           SERVER MENU
           ===================================== */

        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            fgets(input, sizeof(input), stdin);

            int choice = atoi(input);


            /* START */

            if (choice == 1)
            {
                server_state = 1;

                display_screen(server_state,
                               temp_count,
                               humidity_count,
                               temperature);
            }


            /* STOP */

            else if (choice == 2)
            {
                server_state = 0;

                display_screen(server_state,
                               temp_count,
                               humidity_count,
                               temperature);
            }


            /* SHUTDOWN */

            else if (choice == 3)
            {
                printf("\nServer shutting down...\n");
                break;
            }


            else
            {
                printf("\nInvalid choice!\n");

                display_screen(server_state,
                               temp_count,
                               humidity_count,
                               temperature);
            }
        }


        /* =====================================
           CLIENT REQUEST
           ===================================== */

        if (FD_ISSET(sockfd, &readfds))
        {
            memset(&request, 0, sizeof(request));

            client_len = sizeof(client_addr);


            ssize_t received = recvfrom(
                sockfd,
                &request,
                sizeof(request),
                0,
                (struct sockaddr *)&client_addr,
                &client_len
            );


            if (received < 0)
            {
                perror("recvfrom");
                continue;
            }


            /* =================================
               STOPPED
               ================================= */

            if (server_state != 1)
            {
                printf("\nClient request ignored.\n");

                continue;
            }


            /* =================================
               DISPLAY REQUEST
               ================================= */

            printf("\n========================================\n");
            printf("CLIENT REQUEST RECEIVED\n");
            printf("========================================\n");

            printf("Version      : %u\n",
                   request.version);

            printf("Type         : %u\n",
                   request.type);

            printf("Token Length : %u\n",
                   request.token_length);

            printf("Code         : %u\n",
                   request.code);

            printf("Message ID   : %u\n",
                   request.message_id);

            printf("Token        : %u\n",
                   request.token);

            printf("Payload      : 0x%08X\n",
                   request.payload);


            /* =================================
               CHECK OPTIONS
               ================================= */

            int is_temperature = 0;
            int is_humidity = 0;


            for (int i = 0; i < 2; i++)
            {
                char option[16];

                memset(option, 0, sizeof(option));

                memcpy(option,
                       request.option[i].value,
                       15);


                for (int j = 0; option[j] != '\0'; j++)
                {
                    option[j] =
                        tolower((unsigned char)option[j]);
                }


                printf("Option %d      : %s\n",
                       i,
                       option);


                if (strstr(option, "temp") != NULL)
                {
                    is_temperature = 1;
                }


                if (strstr(option, "humid") != NULL)
                {
                    is_humidity = 1;
                }
            }


            /* =================================
               UPDATE COUNTERS
               ================================= */

            if (is_temperature)
            {
                temp_count++;
            }


            if (is_humidity)
            {
                humidity_count++;
            }


            /* =================================
               GET TEMPERATURE FROM PAYLOAD
               ================================= */

            uint32_t raw_temperature;

            raw_temperature =
                request.payload & 0x0000FFFF;


            /*
             * Example:
             *
             * 0x0BCE = 3022
             *
             * 3022 / 100 = 30.22
             */

            if (is_temperature)
            {
                temperature =
                    raw_temperature / 100.0f;
            }


            /* =================================
               CREATE RESPONSE
               ================================= */

            memset(&response,
                   0,
                   sizeof(response));


            response.version = 1;

            response.type = 2;

            response.token_length = 0;


            /*
             * REQUIRED CODE
             */

            response.code = 205;


            response.message_id =
                request.message_id;

            response.token =
                request.token;


            /* =================================
               COPY OPTION
               ================================= */

            response.option[0] =
                request.option[0];

            response.option[1] =
                request.option[1];


            /* =================================
               RESPONSE PAYLOAD
               ================================= */

            /*
             * Payload marker = FF
             */

            response.payload_marker = 0xFF;


            /*
             * Payload length
             */

            response.payload_length = 4;


            /*
             * Send actual temperature payload.
             *
             * Do NOT add FF to this value.
             */

            response.payload =
                request.payload;


            /* =================================
               RESPONSE DISPLAY
               ================================= */

            printf("\n========================================\n");
            printf("RESPONSE\n");
            printf("========================================\n");

            printf("Code        : %u\n",
                   response.code);

            printf("Message ID  : %u\n",
                   response.message_id);

            printf("Temperature : %.2f C\n",
                   temperature);

            printf("Payload     : 0x%08X\n",
                   response.payload);

            printf("========================================\n");


            /* =================================
               SEND RESPONSE
               ================================= */

            ssize_t sent = sendto(
                sockfd,
                &response,
                sizeof(response),
                0,
                (struct sockaddr *)&client_addr,
                client_len
            );


            if (sent < 0)
            {
                perror("sendto");
            }
            else
            {
                printf("Response sent successfully.\n");
            }


            /* =================================
               DISPLAY UPDATED SCREEN
               ================================= */

            display_screen(server_state,
                           temp_count,
                           humidity_count,
                           temperature);
        }
    }


    close(sockfd);

    printf("\nServer terminated.\n");

    return 0;
}
