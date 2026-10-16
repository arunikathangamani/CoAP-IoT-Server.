#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/select.h>
#include <ctype.h>

#define PORT 5683

#define SERVER_STOP      0
#define SERVER_START     1
#define SERVER_SHUTDOWN  2


/* =========================================
   COAP OPTIONS
   ========================================= */

typedef struct
{
    uint8_t options_delta : 4;
    uint8_t options_length : 4;
    char options_value[15];

} CoAP_Options;


/* =========================================
   COAP PAYLOAD
   ========================================= */

typedef struct
{
    uint32_t payload;
    uint16_t payload_length;

} CoAP_Payload;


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

    CoAP_Options option[2];

    uint8_t payload_marker;

    CoAP_Payload payload;

} CoAP_Message;


/* =========================================
   SENSOR DATA
   ========================================= */

float temperature = 23.10f;
int humidity = 20;


/* =========================================
   REQUEST COUNTERS
   ========================================= */

int temperature_requests = 0;
int humidity_requests = 0;
int temperature_humidity_requests = 0;


/* =========================================
   CHECK OPTION VALUE
   ========================================= */

int option_contains(CoAP_Options *option, const char *text)
{
    char value[16];

    memset(value, 0, sizeof(value));

    int len = option->options_length;

    if (len > 15)
        len = 15;

    memcpy(value, option->options_value, len);

    value[len] = '\0';

    for (int i = 0; value[i] != '\0'; i++)
    {
        value[i] = tolower((unsigned char)value[i]);
    }

    if (strcmp(value, text) == 0)
        return 1;

    return 0;
}


/* =========================================
   DISPLAY SERVER MENU
   ========================================= */

void display_server_menu(int server_status)
{
    system("clear");

    printf("============================================\n");
    printf("                 SERVER MENU\n");
    printf("============================================\n");

    if (server_status == SERVER_START)
        printf("Server Status : STARTED\n");
    else
        printf("Server Status : STOPPED\n");

    printf("--------------------------------------------\n");
    printf("             CURRENT SENSOR DATA\n");
    printf("--------------------------------------------\n");

    printf("Temperature    : %.2f\n", temperature);
    printf("Humidity       : %d\n", humidity);

    printf("--------------------------------------------\n");
    printf("             REQUEST METRICS\n");
    printf("--------------------------------------------\n");

    printf("Temperature Requests       : %d\n",
           temperature_requests);

    printf("Humidity Requests          : %d\n",
           humidity_requests);

    printf("Temperature + Humidity     : %d\n",
           temperature_humidity_requests);

    printf("--------------------------------------------\n");

    int total_requests = temperature_requests +humidity_requests +temperature_humidity_requests;

    printf("Total Requests             : %d\n",total_requests);

    printf("============================================\n");

    printf("1. START\n");
    printf("2. STOP\n");
    printf("3. SHUTDOWN\n");

    printf("Enter choice: ");

    fflush(stdout);
}


/* =========================================
   MAIN
   ========================================= */

int main()
{
    int server_fd;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    socklen_t client_len;

    fd_set readfds;

    int server_status = SERVER_STOP;


    /* =====================================
       CREATE UDP SOCKET
       ===================================== */

    server_fd = socket(AF_INET, SOCK_DGRAM, 0);

    if (server_fd < 0)
    {
        perror("socket");
        return 1;
    }


    /* =====================================
       SERVER ADDRESS
       ===================================== */

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);


    /* =====================================
       BIND
       ===================================== */

    if (bind(server_fd,
             (struct sockaddr *)&server_addr,sizeof(server_addr)) < 0)
    {
        perror("bind");

        close(server_fd);

        return 1;
    }


    /* =====================================
       INITIAL MENU
       ===================================== */

    display_server_menu(server_status);


    /* =====================================
       MAIN LOOP
       ===================================== */

    while (server_status != SERVER_SHUTDOWN)
    {
        FD_ZERO(&readfds);

        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(server_fd, &readfds);

        int max_fd = server_fd;

        if (STDIN_FILENO > server_fd)
            max_fd = STDIN_FILENO;


        int activity = select(max_fd + 1,&readfds, NULL,NULL,NULL);

        if (activity < 0)
        {
            perror("select");
            break;
        }


        /* =================================
           SERVER MENU INPUT
           ================================= */

        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            int choice;

            scanf("%d", &choice);


            /* =================================
               START SERVER
               ================================= */

            if (choice == 1)
            {
                server_status = SERVER_START;

                printf("\nServer STARTED\n");

                display_server_menu(server_status);
            }


            /* =================================
               STOP SERVER
               ================================= */

            else if (choice == 2)
            {
                server_status = SERVER_STOP;

                printf("\nServer STOPPED\n");

                display_server_menu(server_status);
            }


            /* =================================
               SHUTDOWN SERVER
               ================================= */

            else if (choice == 3)
            {
                server_status = SERVER_SHUTDOWN;

                break;
            }


            /* =================================
               INVALID MENU OPTION
               ================================= */

            else
            {
                display_server_menu(server_status);
            }
        }


        /* =================================
           CLIENT REQUEST
           ================================= */

        if (FD_ISSET(server_fd, &readfds))
        {
            CoAP_Message request;
            CoAP_Message response;

            memset(&request, 0, sizeof(request));
            memset(&response, 0, sizeof(response));

            client_len = sizeof(client_addr);


            int received = recvfrom(server_fd,&request,sizeof(request),0,(struct sockaddr *)&client_addr,&client_len);


            if (received < 0)
            {
                perror("recvfrom");
                continue;
            }


            printf("\n============================================\n");
            printf("Request received from client\n");
            printf("============================================\n");

            printf("CoAP Version received: %d\n",request.version);

            printf("Token Length received: %d\n",request.token_length);

            printf("Request Code received: %d\n",request.code);


            /* =================================
               CHECK COAP VERSION
               ================================= */

            if (request.version > 1)
            {
                printf("\nInvalid CoAP version: %d\n",request.version);

                printf("Request ignored.\n");

                display_server_menu(server_status);

                continue;
            }


            /* =================================
               CHECK TOKEN LENGTH

               Valid TKL = 0 to 8
               Invalid TKL = 9 to 15

               Response = 4.00 Bad Request
               ================================= */

            if (request.token_length > 8)
            {
                printf("\nInvalid Token Length: %d\n",request.token_length);

                printf("Response: 4.00 Bad Request\n");


                response.version = 1;

                response.type = 2;

                response.token_length = 0;

                /* 4.00 Bad Request */
                response.code = 0x80;

                response.message_id =request.message_id;

                response.token =request.token;


                sendto(server_fd,&response,sizeof(response),0,(struct sockaddr *)&client_addr,client_len);


                display_server_menu(server_status);

                continue;
            }


            /* =================================
               SERVER STOPPED
               ================================= */

            if (server_status == SERVER_STOP)
            {
                printf("\nServer is STOPPED\n");

                printf("Request ignored.\n");


                display_server_menu(server_status);

                continue;
            }


            /* =================================
               PROCESS ONLY WHEN STARTED
               ================================= */

            if (server_status == SERVER_START)
            {
                int is_temperature = 0;
                int is_humidity = 0;


                /* =================================
                   CHECK REQUEST CODE

                   1 = GET
                   2 = POST
                   3 = PUT
                   4 = DELETE

                   Only GET is accepted.
                   ================================= */

                if (request.code != 1)
                {
                    printf("\nRequest is not GET\n");

                    printf("Response: 4.03 Forbidden\n");


                    response.version = 1;

                    response.type = 2;

                    response.token_length =request.token_length;

                    /* 4.03 Forbidden */
                    response.code = 0x83;

                    response.message_id =request.message_id;

                    response.token =request.token;


                    sendto(server_fd,&response, sizeof(response),0,(struct sockaddr *)&client_addr,client_len);

                    display_server_menu(server_status);

                    continue;
                }


                /* =================================
                   OPTION 0 - TEMPERATURE
                   ================================= */

                if (option_contains(&request.option[0], "temp") ||
                    option_contains(&request.option[0], "temperature"))
                {
                    is_temperature = 1;
                }


                /* =================================
                   OPTION 0 - HUMIDITY
                   ================================= */

                if (option_contains(&request.option[0], "hum") ||
                    option_contains(&request.option[0], "humidity"))
                {
                    is_humidity = 1;
                }


                /* =================================
                   OPTION 1 - TEMPERATURE
                   ================================= */

                if (option_contains(&request.option[1], "temp") ||
                    option_contains(&request.option[1], "temperature"))
                {
                    is_temperature = 1;
                }


                /* =================================
                   OPTION 1 - HUMIDITY
                   ================================= */

                if (option_contains(&request.option[1], "hum") ||
                    option_contains(&request.option[1], "humidity"))
                {
                    is_humidity = 1;
                }


                /* =================================
                   INVALID / UNSUPPORTED PARAMETER

                   Example:
                   Parameter = 1

                   Response = 5.03
                   ================================= */

                if (!is_temperature && !is_humidity)
                {
                    printf("\nUnsupported parameter\n");

                    printf("Response: 5.03 Service Unavailable\n");


                    response.version = 1;

                    response.type = 2;

                    response.token_length =request.token_length;

                    /* 5.03 Service Unavailable */
                    response.code = 0xA3;

                    response.message_id =request.message_id;

                    response.token =request.token;

                    response.option[0] =request.option[0];

                    response.payload_marker = 0;

                    response.payload.payload_length = 0;

                    response.payload.payload = 0;


                    sendto(server_fd,&response,sizeof(response),0,(struct sockaddr *)&client_addr,client_len);


                    display_server_menu(server_status);

                    continue;
                }


                /* =================================
                   REQUEST COUNTERS
                   ================================= */

                if (is_temperature && is_humidity)
                {
                    temperature_humidity_requests++;
                }

                else if (is_temperature)
                {
                    temperature_requests++;
                }

                else if (is_humidity)
                {
                    humidity_requests++;
                }


                /* =================================
                   CREATE 2.05 RESPONSE
                   ================================= */

                response.version = 1;

                response.type = 2;

                response.token_length =request.token_length;

                /* 2.05 Content */
                response.code = 69;

                response.message_id =request.message_id;

                response.token =request.token;


                response.option[0] =request.option[0];

                response.payload_marker = 0xFF;

                response.payload.payload_length = 4;

                uint32_t payload = 0;


                /* =================================
                   TEMPERATURE
                   ================================= */

                if (is_temperature && !is_humidity)
                {
                    uint16_t temperature_value = 0x0A17;

                    payload =0xFF000000 |((uint32_t)temperature_value << 8);
                }


                /* =================================
                   HUMIDITY
                   ================================= */

                else if (!is_temperature && is_humidity)
                {
                    uint16_t humidity_value = 0x0014;

                    payload =0xFF000000 |((uint32_t)humidity_value << 8);
                }


                /* =================================
                   TEMPERATURE + HUMIDITY
                   ================================= */

                else if (is_temperature && is_humidity)
                {
                    uint16_t temperature_value = 0x0A17;

                    uint16_t hum = 0x0014;

                    payload =0x00000000 |((uint32_t)temperature_value << 8);

                    payload |= hum << 24;
                }


                /* =================================
                   NETWORK BYTE ORDER
                   ================================= */

                response.payload.payload =htonl(payload);


                /* =================================
                   SEND 205 RESPONSE
                   ================================= */

                printf("\nResponse: 2.05 Content\n");


                sendto(server_fd,&response,sizeof(response),0,(struct sockaddr *)&client_addr,client_len);


                /* =================================
                   REFRESH SERVER MENU
                   ================================= */

                display_server_menu(server_status);
            }
        }
    }


    /* =========================================
       CLOSE SERVER
       ========================================= */

    close(server_fd);

    system("clear");

    printf("Server shutdown.\n");

    return 0;
}
