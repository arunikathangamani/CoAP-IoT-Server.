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


/* =========================================
   CoAP OPTION
   ========================================= */

typedef struct
{
    uint8_t delta : 4;
    uint8_t length : 4;
    char value[15];

} CoAP_Option;


/* =========================================
   CoAP MESSAGE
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

uint32_t payload;

    uint16_t payload_length;

   

} CoAP_Message;


/* =========================================
   CONVERT STRING TO LOWERCASE
   ========================================= */

void make_lowercase(char *str)
{
    int i;

    for (i = 0; str[i] != '\0'; i++)
    {
        str[i] = tolower((unsigned char)str[i]);
    }
}


/* =========================================
   DISPLAY SERVER SCREEN
   ========================================= */

void display_screen(int server_state,
                    int temperature_requests,
                    int humidity_requests,
                    int temperature_humidity_requests,
                    float temperature)
{
    int total_requests;

    total_requests = temperature_requests +
                     humidity_requests +
                     temperature_humidity_requests;

    printf("\033[2J");
    printf("\033[H");

    printf("============================================\n");
    printf("                 SERVER MENU\n");
    printf("============================================\n");

    if (server_state == 1)
    {
        printf("Server Status : STARTED\n");
    }
    else if (server_state == 2)
    {
        printf("Server Status : STOPPED\n");
    }
    else
    {
        printf("Server Status : SHUTDOWN\n");
    }

    printf("--------------------------------------------\n");
    printf("             CURRENT SENSOR DATA\n");
    printf("--------------------------------------------\n");

    /*
     * Only temperature is displayed here.
     */

    printf("Temperature    : %.2f C\n",
           temperature);

    printf("--------------------------------------------\n");
    printf("             REQUEST METRICS\n");
    printf("--------------------------------------------\n");

    /*
     * Original request metrics are unchanged.
     */

    printf("Temperature Requests       : %d\n",
           temperature_requests);

    printf("Humidity Requests          : %d\n",
           humidity_requests);

    printf("Temperature + Humidity     : %d\n",
           temperature_humidity_requests);

    printf("--------------------------------------------\n");

    printf("Total Requests             : %d\n",
           total_requests);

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
    int choice;

    /*
     * 1 = STARTED
     * 2 = STOPPED
     * 3 = SHUTDOWN
     */

    int server_state = 2;


    /* =====================================
       REQUEST COUNTERS
       ===================================== */

    int temperature_requests = 0;
    int humidity_requests = 0;
    int temperature_humidity_requests = 0;


    /* =====================================
       CURRENT SENSOR DATA
       ===================================== */

    /*
     * Initial temperature displayed
     * on the server screen.
     */

    float temperature = 28.50f;


    /* =====================================
       SOCKET STRUCTURES
       ===================================== */

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;

    socklen_t client_len;

    CoAP_Message request;
    CoAP_Message response;

    fd_set readfds;

    int max_fd;


    /* =====================================
       CREATE UDP SOCKET
       ===================================== */

    server_fd = socket(AF_INET,
                       SOCK_DGRAM,
                       0);

    if (server_fd < 0)
    {
        perror("socket");
        return 1;
    }


    /* =====================================
       SERVER ADDRESS
       ===================================== */

    memset(&server_addr,
           0,
           sizeof(server_addr));

    server_addr.sin_family = AF_INET;

    server_addr.sin_port = htons(PORT);

    server_addr.sin_addr.s_addr =
        INADDR_ANY;


    /* =====================================
       BIND SERVER
       ===================================== */

    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        perror("bind");

        close(server_fd);

        return 1;
    }


    /* =====================================
       INITIAL SCREEN
       ===================================== */

    display_screen(
        server_state,
        temperature_requests,
        humidity_requests,
        temperature_humidity_requests,
        temperature);


    /* =====================================
       MAIN LOOP
       ===================================== */

    while (server_state != 3)
	    {
        FD_ZERO(&readfds);

        /*
         * Monitor keyboard
         */

        FD_SET(STDIN_FILENO, &readfds);


        /*
         * Monitor UDP socket
         */

        FD_SET(server_fd, &readfds);


        if (server_fd > STDIN_FILENO)
        {
            max_fd = server_fd;
        }
        else
        {
            max_fd = STDIN_FILENO;
        }


        /* =================================
           WAIT FOR EVENT
           ================================= */

        int activity =
            select(max_fd + 1,
                   &readfds,
                   NULL,
                   NULL,
                   NULL);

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
            scanf("%d", &choice);


            /* =================================
               START
               ================================= */

            if (choice == 1)
            {
                server_state = 1;

                display_screen(
                    server_state,
                    temperature_requests,
                    humidity_requests,
                    temperature_humidity_requests,
                    temperature);
            }


            /* =================================
               STOP
               ================================= */

            else if (choice == 2)
            {
                server_state = 2;

                display_screen(
                    server_state,
                    temperature_requests,
                    humidity_requests,
                    temperature_humidity_requests,
                    temperature);
            }


            /* =================================
               SHUTDOWN
               ================================= */

            else if (choice == 3)
            {
                server_state = 3;

                printf("\nServer terminating...\n");

                break;
            }


            /* =================================
               INVALID CHOICE
               ================================= */

            else
            {
                printf("\nInvalid choice\n");

                display_screen(
                    server_state,
                    temperature_requests,
                    humidity_requests,
                    temperature_humidity_requests,
                    temperature);
            }
        }


        /* =================================
           CLIENT UDP REQUEST
           ================================= */

        if (FD_ISSET(server_fd, &readfds))
        {
            memset(&request,
                   0,
                   sizeof(request));

            client_len =
                sizeof(client_addr);


            /* =================================
               RECEIVE REQUEST
               ================================= */

            int bytes_received =
                recvfrom(server_fd,
                         &request,
                         sizeof(request),
                         0,
                         (struct sockaddr *)&client_addr,
                         &client_len);

            if (bytes_received < 0)
            {
                perror("recvfrom");
                continue;
            }


            /* =================================
               STOPPED SERVER
               ================================= */

            if (server_state == 2)
            {
                /*
                 * Receive and discard request.
                 */

                printf("\nClient request ignored");
                printf(" (SERVER STOPPED)\n");

                continue;
            }


            /* =================================
               SERVER STARTED
               ================================= */

            if (server_state == 1)
            {
                printf("\n--------------------------------------------\n");
                printf("REQUEST RECEIVED FROM CLIENT\n");
                printf("--------------------------------------------\n");

                printf("Bytes Received : %d\n",
                       bytes_received);

                printf("Version        : %d\n",
                       request.version);

                printf("Type           : %d\n",
                       request.type);

                printf("Token Length   : %d\n",
                       request.token_length);

                printf("Code           : %d\n",
                       request.code);

                printf("Message ID     : %u\n",
                       request.message_id);

                printf("Token          : %u\n",
                       request.token);


                /* =================================
                   OPTIONS RECEIVED
                   ================================= */

                printf("\nOptions received:\n");

                printf("Option 0 : [%s]\n",
                       request.option[0].value);

                printf("Option 1 : [%s]\n",
                       request.option[1].value);


                /* =================================
                   COPY OPTIONS
                   ================================= */

                char option0[15];
                char option1[15];

                memset(option0,
                       0,
                       sizeof(option0));

                memset(option1,
                       0,
                       sizeof(option1));


                strncpy(option0,
                        request.option[0].value,
                        sizeof(option0) - 1);

                strncpy(option1,
                        request.option[1].value,
                        sizeof(option1) - 1);


                /* Convert to lowercase */

                make_lowercase(option0);

                make_lowercase(option1);


                printf("Detected Option 0 : [%s]\n",
                       option0);

                printf("Detected Option 1 : [%s]\n",
                       option1);


                /* =================================
                   IDENTIFY REQUEST
                   ================================= */

                int request_type = 0;

                int temperature_found = 0;

                int humidity_found = 0;


                /* =================================
                   CHECK OPTION 0
                   ================================= */

                if (strstr(option0, "temp") != NULL ||
                    strstr(option0, "temperature") != NULL)
                {
                    temperature_found = 1;
                }

                if (strstr(option0, "hum") != NULL ||
                    strstr(option0, "humidity") != NULL)
                {
                    humidity_found = 1;
                }


                /* =================================
                   CHECK OPTION 1
                   ================================= */

                if (strstr(option1, "temp") != NULL ||
                    strstr(option1, "temperature") != NULL)
                {
                    temperature_found = 1;
                }

                if (strstr(option1, "hum") != NULL ||
                    strstr(option1, "humidity") != NULL)
                {
                    humidity_found = 1;
                }


                /* =================================
                   DETERMINE REQUEST TYPE
                   ================================= */

                if (temperature_found &&
                    humidity_found)
                {
                    request_type = 3;
                }

                else if (temperature_found)
                {
                    request_type = 1;
                }

                else if (humidity_found)
                {
                    request_type = 2;
                }


                /* =================================
                   UPDATE REQUEST METRICS
                   ================================= */

                if (request_type == 1)
                {
                    temperature_requests++;

                    printf("\nRequest Type : TEMPERATURE\n");
                }

                else if (request_type == 2)
                {
                    humidity_requests++;

                    printf("\nRequest Type : HUMIDITY\n");
                }

                else if (request_type == 3)
                {
                    temperature_humidity_requests++;

                    printf("\nRequest Type : TEMPERATURE + HUMIDITY\n");
                }

                else
                {
                    printf("\nRequest Type : UNKNOWN\n");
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

                response.code = 2;


                /* Same Message ID */

                response.message_id =
                    request.message_id;


                /* Same token */

                response.token =
                    request.token;


                /* =================================
                   COPY OPTION 0
                   ================================= */

                response.option[0].delta =
                    request.option[0].delta;

                response.option[0].length =
                    request.option[0].length;

                strcpy(response.option[0].value,
                       request.option[0].value);


                /* =================================
                   COPY OPTION 1
                   ================================= */

                response.option[1].delta =
                    request.option[1].delta;

                response.option[1].length =
                    request.option[1].length;

                strcpy(response.option[1].value,
                       request.option[1].value);


                /* =================================
                   32-BIT PAYLOAD
                   ================================= */

                /*
                 * Hardcoded temperature:
                 *
                 * 30.22 C
                 *
                 * 30.22 x 100 = 3022
                 */

                uint32_t temperature_value = 3022;


                /*
                 * Store temperature in
                 * lower 16 bits of payload.
                 *
                 * 3022 << 0
                 */

                response.payload =
                    (temperature_value << 0);


                response.payload_marker = 1;

                response.payload_length = 4;


                /* =================================
                   EXTRACT TEMPERATURE
                   USING BIT SHIFT
                   ================================= */

                uint32_t temperature_raw;

                temperature_raw =
                    (response.payload >> 0) & 0xFFFF;


                /*
                 * Convert 3022 to 30.22
                 */

                temperature =
                    temperature_raw / 100.0f;


                /* =================================
                   PRINT TEMPERATURE
                   ================================= */

                if (request_type == 1 ||
                    request_type == 3)
                {
                    printf("\nTemperature    : %.2f C\n",
                           temperature);
                }


                printf("Payload        : 0x%08X\n",
                       response.payload);

                printf("Payload Size   : 32 bits (4 bytes)\n");


                /* =================================
                   SEND RESPONSE
                   ================================= */

                if (sendto(server_fd,
                           &response,
                           sizeof(response),
                           0,
                           (struct sockaddr *)&client_addr,
                           client_len) < 0)
                {
                    perror("sendto");
                }
                else
                {
                    printf("Response sent to client\n");
                }


                /* =================================
                   UPDATE SERVER SCREEN
                   ================================= */

                display_screen(
                    server_state,
                    temperature_requests,
                    humidity_requests,
                    temperature_humidity_requests,
                    temperature);
            }
        }
    }


    /* =====================================
       CLOSE SERVER
       ===================================== */

    close(server_fd);

    printf("\nServer closed\n");

    return 0;
}
